/*********************************************************************************
 * Wi-Fi bridge firmware: Zander ZS1, FLARM and Becker AR6201 to OpenSoar
 * https://github.com/MomoRC-tech/Becker-AR6201-to-OpenSoar (firmware/bridge)
 *
 * ESP32 only. Forwards three UARTs to TCP over Wi-Fi (no UDP): Zander on UART0, FLARM on
 * UART1, the Becker radio (RS-422 through a MAX490) on UART2. Settings are in
 * config.h (with the public default logins), the status page in
 * status_page.h.
 *
 * Based on ESP-Serial-Bridge by yuri-rage, itself forked from AlphaLima's
 * ESP32-Serial-Bridge (MIT license, see LICENSE). Lines marked "Project:"
 * are this project's changes.
 *
 * Disclaimer: Don't use for life support systems or any other situation
 * where system failure may affect user or environmental safety.
 *********************************************************************************/

#include <Arduino.h>

#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <atomic>

#include "config.h"
#include "weblog.h"  // Project: web log (step 3c)
#include "app_session.h"  // Project (ADR-10): app sessions
#include "planned_restart.h"  // Project (ADR-11): planned-restart handshake between the tasks
#include "app_ports.h"  // Project (ADR-12): app ports, their queues, the loop task's app session, dial status
#include "radio_port.h"  // Project (ADR-12): Becker radio port
#include "settings.h"  // Project: stored settings (step 3a)
#include "nav_scan.h"  // Project (ADR-12): navigation scan
#include "status_page.h"  // Project: status page and counters (step 3)
#include "settings_page.h"  // Project: settings page (step 3a); the planned-restart handshake object
#include "monitor.h"  // Project: data monitor (step 3b)
#include "chiptemp.h"  // Project: ESP32 chip temperature (step 3e)
#include "flight_log.h"  // Project: flight log (ADR-13)

#ifdef BENCH_OPEN  // Project: bench build (bench.h)
#include <esp_ota_ops.h>
static bool otaStarted = false;
#endif
#include "bench.h"  // Project: bench build without OTA password (BENCH_OPEN only)

#include <ArduinoOTA.h>
static_assert(sizeof(OTA_PASSWORD) - 1 >= 8, "OTA_PASSWORD needs at least 8 characters.");  // Project
static_assert(sizeof(HOTSPOT_PASSWORD) - 1 >= 8, "HOTSPOT_PASSWORD needs at least 8 characters (WPA2).");  // Project

// Project (0.5.21): the loop task's forwarding index into ioBuf (app_ports.cpp), one per port.
static uint16_t i1[NUM_COM] = {0, 0, 0};

// Project (0.5.21): at most 16 Wi-Fi receive and 16 transmit buffers instead of the core's
// 32 each (about 1.6 kB per buffer). Bursts of network traffic took the free heap to 0
// (S199); with the cap the radio drops packets instead, which TCP resends.
// The core only sets its counts when it starts Wi-Fi, and esp_wifi_init() does nothing
// when Wi-Fi is already initialized (ESP-IDF 5.5.5), so starting it here first wins.
// Called once, before the first WiFi.mode(); the switch to the hotspot keeps Wi-Fi initialized.
#define WIFI_BUFFERS 16
static void wifiInitCapped() {
    if (!Network.begin()) return;  // the core retries and logs
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.static_tx_buf_num = 0;  // as the core: dynamic buffers only
    cfg.dynamic_tx_buf_num = WIFI_BUFFERS;
    cfg.tx_buf_type = 1;
    cfg.cache_tx_buf_num = 4;
    cfg.static_rx_buf_num = 4;
    cfg.dynamic_rx_buf_num = WIFI_BUFFERS;
    const esp_err_t err = esp_wifi_init(&cfg);
    if (err != ESP_OK) LOGW(LOG_WIFI, "Wi-Fi buffer limit not set (%s); core defaults apply", esp_err_to_name(err));
}

    void setup() {
        chipTempCaptureBoot();
        logStart();  // Project: web log (step 3c), before anything logs
        delay(500);

        WiFi.onEvent(radioStationDisconnected, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);

        settingsLoad();  // Project: defaults from config.h, overridden by valid stored values (step 3a)
        lastPhoneLoad();  // increment 3: the phone to dial in network mode
        for (int num = 0; num < NUM_COM; num++) {  // Project: before begin()
            // 10 bits per byte: baud / 10 is one second of data. Settings changes restart the bridge.
            const size_t rx = constrain(settings.port[num].baud / 10, UART_RX_BUFFER_MIN, UART_RX_BUFFER_MAX);
            COM[num]->setRxBufferSize(rx), statusAttachUart(num);
            STAT_BUFFER(num, rx);
        }
        COM[0]->begin(settings.port[0].baud, settingsFrameCode(0), SERIAL0_RXPIN, SERIAL0_TXPIN);  // Project: stored settings
        COM[1]->begin(settings.port[1].baud, settingsFrameCode(1), SERIAL1_RXPIN, SERIAL1_TXPIN);
        COM[2]->begin(settings.port[2].baud, settingsFrameCode(2), SERIAL2_RXPIN, SERIAL2_TXPIN);

        debug.print("\n\nWiFi serial bridge ");
        debug.println(VERSION);

        // Project: join the network for settings.joinSeconds, else open the hotspot (ADR-05, R12)
        WiFi.persistent(false);  // Project: the core keeps no second copy of the network password (step 3a)
        WiFi.setHostname(HOSTNAME);
        wifiInitCapped();  // 0.5.21
        WiFi.mode(WIFI_STA);
        if (settings.netSsid[0]) {  // Project: no network set (the default): hotspot at once
            WiFi.begin(settings.netSsid, settings.netPass);  // Project: stored settings (step 3a)
            LOGI(LOG_WIFI, "Joining network %s for up to %u s", settings.netSsid, settings.joinSeconds);
            const unsigned long start = millis();
            while (WiFi.status() != WL_CONNECTED && millis() - start < settings.joinSeconds * 1000UL) {
                delay(250);
            }
        }
        if (WiFi.status() != WL_CONNECTED) {  // connected: logWifiEvent logs the address; reconnects on its own after a drop
            if (settings.netSsid[0]) LOGW(LOG_WIFI, "Network %s not reached, opening the hotspot", settings.netSsid);
            else LOGI(LOG_WIFI, "No network set, opening the hotspot");
            WiFi.disconnect();  // 0.5.21: Wi-Fi stays initialized, so the buffer limit of wifiInitCapped()
                                // holds; disconnect(true) shut it down, and a second init failed
                                // (wifi_init_default: netstack cb reg failed with 12308)
            WiFi.mode(WIFI_AP);
            if (!WiFi.softAP(settings.hotspotSsid, settings.hotspotPass, HOTSPOT_CHANNEL)) {
                LOGE(LOG_WIFI, "Hotspot failed, restarting in 5 s");
                delay(5000);
                ESP.restart();
            }
            delay(2000);  // let the access point finish starting before softAPConfig (upstream delay, kept)
            const IPAddress hotspotIp(settings.hotspotIp);
            WiFi.softAPConfig(hotspotIp, hotspotIp, NETMASK);
            {  // 0.5.21: the DHCP answers carry no router (default gateway). The hotspot has no
               // internet, so a phone must not send its internet traffic here, whatever its user
               // answers to "no internet, stay connected?"; data reaches the app by the dial (S208).
                esp_netif_t* ap = WiFi.AP.netif();
                uint8_t offerRouter = 0;
                const bool ok = ap && esp_netif_dhcps_stop(ap) != ESP_FAIL &&
                                esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_ROUTER_SOLICITATION_ADDRESS,
                                                       &offerRouter, sizeof(offerRouter)) == ESP_OK &&
                                esp_netif_dhcps_start(ap) == ESP_OK;
                if (!ok) LOGW(LOG_WIFI, "Hotspot: could not turn off the gateway in DHCP answers");
            }
            // 0.5.21: a phone that joined before softAPConfig got an address from the core's default
            // range (192.168.4.x) and cannot reach the bridge (S209); send it off once to rejoin.
            if (const int early = WiFi.softAPgetStationNum()) {
                esp_wifi_deauth_sta(0);
                LOGI(LOG_WIFI, "Hotspot: %d early device(s) asked to rejoin for a 10.10.10.x address", early);
            }
            LOGI(LOG_WIFI, "Hotspot %s open at %s", settings.hotspotSsid, WiFi.softAPIP().toString().c_str());
        }
        // 0.5.30: mDNS again (owner decision), in network and hotspot mode: HOSTNAME.local,
        // the web page and the OTA port (Arduino IDE network port). ArduinoOTA does not start
        // its own responder (setMdnsEnabled(false) below), so mDNS starts once, here.
        if (MDNS.begin(HOSTNAME)) {
            MDNS.addService("http", "tcp", 80);
#ifdef BENCH_OPEN
            MDNS.enableArduino(3232, false);
#else
            MDNS.enableArduino(3232, true);
#endif
            LOGI(LOG_WIFI, "mDNS: reachable as %s.local", HOSTNAME);
        } else {
            LOGW(LOG_WIFI, "mDNS did not start; reach the bridge by its address");
        }

        // Project: password and hostname (R13); messages go to the web log (step 3c)
        ArduinoOTA.setHostname(HOSTNAME);
        ArduinoOTA.setMdnsEnabled(false);  // 0.5.30: mDNS runs once, started above
#if !defined(BENCH_OPEN) && !defined(OTA_OPEN_DEV)  // bench build (bench.h) and development phase (config.h): no password
        ArduinoOTA.setPassword(OTA_PASSWORD);
#endif
        ArduinoOTA.onStart([]() {
#ifdef BENCH_OPEN
            otaStarted = true;
#endif
            String type;
            if (ArduinoOTA.getCommand() == U_FLASH)
                type = "sketch";
            else  // U_SPIFFS
                type = "filesystem";
            LOGI(LOG_SYSTEM, "Firmware update started (%s)", type.c_str());
        });
        ArduinoOTA.onEnd([]() {
            LOGI(LOG_SYSTEM, "Firmware update received, restarting");
            plannedRestart.prepare((int)RestartTask::Loop);  // ArduinoOTA reboots; apps reconnect to the new firmware by themselves
        });
        ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
            static unsigned int reported = 0;  // quarters reported
            const unsigned int quarter = total ? (unsigned int)(4ULL * progress / total) : 0;
            if (quarter == 0) reported = 0;
            else if (quarter > reported) LOGD(LOG_SYSTEM, "Firmware update %u %%", 25 * (reported = quarter));
        });
        ArduinoOTA.onError([](ota_error_t error) {
            LOGE(LOG_SYSTEM, "Firmware update failed: %s (%u)",
                 error == OTA_AUTH_ERROR      ? "wrong password"
                 : error == OTA_BEGIN_ERROR   ? "could not begin"
                 : error == OTA_CONNECT_ERROR ? "could not connect"
                 : error == OTA_RECEIVE_ERROR ? "receive failed"
                 : error == OTA_END_ERROR     ? "could not finish"
                                              : "unknown",
                 (unsigned)error);
        });
        ArduinoOTA.begin();

        for (int num = 0; num < NUM_COM; num++) {
            debug.print("Starting TCP Server ");
            debug.println(num + 1);
            server[num]->begin(settings.port[num].tcpPort);  // Project: stored settings (step 3a)
            server[num]->setNoDelay(true);
        }

        statusBegin();  // Project: status page task (step 3)
#ifdef BENCH_OPEN
        benchBegin();
#else
        benchForget();  // Project: a later bench build may revert to this image
#endif
    }

    // 0.5.21: loop-task watch on the status task (self-healing rule). A stuck status task also
    // stops the network self-check, so this check lives here. Normal build: planned restart.
    // Bench build: deliberate abort, so /api/coredump shows where the status task hung.
#define STATUS_STALL_MS 60000
    static void statusWatchTick() {
        static uint32_t checkedAt = 0;
        if (millis() - checkedAt < 1000) return;
        checkedAt = millis();
        const uint32_t beat = statusBeat.load(std::memory_order_relaxed);
        if (beat == 0 || (int32_t)(millis() - beat) < (int32_t)STATUS_STALL_MS) return;  // signed: beat may be 1 ms ahead
        LOGE(LOG_SYSTEM, "Status task stuck for %lu s: restarting the bridge", (unsigned long)((millis() - beat) / 1000));
#ifdef BENCH_OPEN
        delay(200);
        abort();  // core dump with every task's stack
#else
        plannedRestart.restart((int)RestartTask::Loop);
#endif
    }

    void loop() {
        if (plannedRestart.tick((int)RestartTask::Loop)) {  // a planned restart from the status task: no more accepts or forwarding
            delay(10);
            return;
        }
#ifdef BENCH_OPEN
        benchLoop(otaStarted);
#endif
        statusWatchTick();
        ArduinoOTA.handle();

        for (int num = 0; num < NUM_COM; num++) {
            if (num == RADIO_COM) continue;
            if (server[num]->hasClient() && !loopSession.budgetFree()) {
                WiFiClient surplus = server[num]->accept();
                loopSession.refused(num, (uint32_t)surplus.remoteIP(), millis());
                surplus.stop();
            } else
            if (server[num]->hasClient()) {
                for (byte i = 0; i < MAX_NMEA_CLIENTS; i++) {
                    // find free/disconnected spot
                    if (!TCPClient[num][i] || !TCPClient[num][i].connected()) {
                        if (TCPClient[num][i]) TCPClient[num][i].stop();
                        TCPClient[num][i] = server[num]->available();
                        loopSession.slotTaken(num, i, millis());
                        if (TCPClient[num][i]) appKeepalive(TCPClient[num][i]);  // 0.5.17: dead apps closed on quiet ports too
                        if (TCPClient[num][i]) {
                            if (openAppQueue(num, i)) {
                                loopSession.rememberPhone((uint32_t)TCPClient[num][i].remoteIP());
                            } else {
                                LOGW(LOG_PORTS, "%s: app refused, no memory for its queue", kPortName[num]);
                                TCPClient[num][i].stop();
                            }
                        }
                        debug.print("New client for COM");
                        debug.print(num);
                        debug.print(" #");
                        debug.println(i);
                        continue;
                    }
                }
                // no free/disconnected spot so reject
                WiFiClient TmpserverClient = server[num]->available();
                TmpserverClient.stop();
            }
        }
        const uint32_t sessionNow = millis();
        loopSession.netTargetTick(sessionNow);  // increment 3: the phone to dial in network mode
        loopSession.tick(sessionNow);           // Project (step 4a): the bridge also dials the app
        publishDialStatus(loopSession, 0, NUM_COM);

        for (int num = 0; num < NUM_COM; num++) {
#ifdef NAV_DETECTION
            if (navPort.load() == num) {
                navScanTick(num);
                continue;
            }
#endif
            if (num == RADIO_COM) {
                serviceRadioPort();
                continue;
            }
            if (COM[num] != NULL) {
                uint32_t clients = 0;  // Project: count for the status page
                for (byte cln = 0; cln < MAX_NMEA_CLIENTS; cln++) {
                    if (TCPClient[num][cln]) {
                        clients++;  // Project
                        while (TCPClient[num][cln].available()) {
                            ioBuf[i1[num]] =
                                TCPClient[num][cln]
                                    .read();  // read char from client
                            i1[num]++;
                            if (i1[num] == BUFFERSIZE - 1) break;
                        }

                        COM[num]->write(ioBuf,
                                        i1[num]);  // now send to UART(num):
                        STAT(num, toDevice, i1[num]);  // Project: count
                        MON(num, 1, ioBuf, i1[num]);  // Project: data monitor (step 3b)
                        i1[num] = 0;
                    }
                }
                STAT_CLIENTS(num, clients);  // Project
                serviceNavApps(num);  // Project (step 5): send queued data, close dead apps

                if (const int pending = COM[num]->available()) {
                    STAT_PEAK(num, pending);  // Project: fullest the receive buffer has been
                    int readCount = COM[num]->read(ioBuf, BUFFERSIZE); // Read up to BUFFERSIZE bytes from the serial device.
                    if (readCount == 0)
                        continue;
                    STAT(num, fromDevice, readCount);  // Project: count
                    STAT_RX(num);
                    MON(num, 0, ioBuf, readCount);  // Project: data monitor (step 3b)
                    flightLogNav(num, ioBuf, readCount);  // Project: GPS time and position for the flight log
                    for (byte cln = 0; cln < MAX_NMEA_CLIENTS; cln++) {
                        if (TCPClient[num][cln])
                            if (queueNavForApp(num, cln, ioBuf, readCount) > 0) STAT(num, shortWrites, 1);  // Project (step 5): skipped
                    }
                }
            }
        }
    }
