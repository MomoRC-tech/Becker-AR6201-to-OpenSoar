/*
 * Bluetooth option B test: NAV over BLE, RADIO over Classic Bluetooth (SPP), one Bluedroid
 * host on the original ESP32 (docs/research/bluetooth-board.md, option B; S271).
 *
 * Runs on the assembled bridge in place of the bridge firmware. Update it over the air after
 * OTAMODE (B.6 and later); OTA uploads fail while Bluetooth runs (S272). From an older image, flash
 * over USB with the BOOT button held (the board has no auto-download circuit).
 *   NAV    BLE, public address, Nordic UART service, name BridgeTom-NAV, no security;
 *          sends $PBLEN,<s>*CS once a second
 *   RADIO  Classic Bluetooth serial port (SPP), same public address, name BridgeTom-RADIO,
 *          Secure Simple Pairing Just Works (bonded by the phone); sends $PBLER,<s>*CS
 *          once a second
 * <s> is the uptime in seconds, so a gap in one stream shows how long that link was down.
 * OpenSoar keeps a BLE and a Classic device entry with the same address (S271).
 *
 * Start-up (B.7, one radio per boot, ADR-08):
 *   Power-on (reset reason POWERON, also the EN button): Wi-Fi window without Bluetooth.
 *     The bridge hotspot opens (stored hotspot settings, never a network join; settings are
 *     read only), ArduinoOTA with the bridge hostname and NO password (bench test image, like
 *     the bench-open build) for OTA_WINDOW_MS. An upload that has started runs to its end.
 *     Then an RTC flag is set and the board restarts into a Bluetooth boot.
 *   Any other reset (software, panic, watchdog, brown-out): Bluetooth boot, Wi-Fi never
 *     started. Classic SPP and BLE on.
 *   Times in the log are seconds since power-on, carried across restarts in RTC memory
 *   (the restart itself, about 0.3 s, is not counted).
 *
 * Diagnostics on both data links:
 *   $PBLEL,<event>   each event log line
 *   $PBLES,...       every 10 s: links, lowest free heap, largest free block
 *
 * Commands: text written to the NAV receive characteristic, sent over the RADIO serial port,
 * or on USB serial (GPIO1/3, 115200); replies go back the same way:
 *   STATUS                      links, sentences sent, heap
 *   LOG                         event log with times
 *   DROP NAV|RADIO|ALL <s>      close the link(s) and refuse them for s seconds (5..900)
 *   OTAMODE                     restart into a 300 s OTA window without Bluetooth (joins the
 *                               stored network, else hotspot), then restart into Bluetooth
 *                               (OTA uploads fail while Bluetooth runs)
 *   RESTART                     software restart: straight into a Bluetooth boot
 *
 * NAV check: a NAV link that is not subscribed 15 s after connecting is closed, so the
 * phone connects again from scratch (after a restart OpenSoar stayed without data, S272).
 *
 * Original ESP32: ESP32 Dev Module, Minimal SPIFFS, 160 MHz; arduino-esp32 3.3.13 built-in
 * BLE (Bluedroid) and BluetoothSerial libraries.
 */
#include <ArduinoOTA.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BluetoothSerial.h>
#include <WiFi.h>
#include <esp_bt.h>
#include <esp_bt_device.h>
#include <esp_gap_bt_api.h>
#include <esp_wifi.h>
#include <nvs.h>

#include "bridge_record.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Classic Bluetooth: original ESP32 only"
#endif

#define TEST_VERSION "ble-classic-test B.7"
#ifndef WITH_BLE
#define WITH_BLE 1  // build with -DWITH_BLE=0 for a Classic-only comparison image
#endif
#define OTA_WINDOW_MS 30000UL        // start window after power-on (ADR-08)
#define OTA_ONLY_WINDOW_MS 300000UL  // OTAMODE: update window without Bluetooth
#define NAV_SUBSCRIBE_MS 15000UL     // NAV connected but not subscribed: close it so the phone starts over
// As the bridge (firmware/bridge/config.h)
#define HOSTNAME "wifi-bridgetom"
#define HOTSPOT_CHANNEL 11

static const char* NUS_SERVICE = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

// ---- Boot record in RTC memory: kept across software restarts, reset at power-on ----

RTC_NOINIT_ATTR static uint32_t rtcValid;    // RTC_VALID once set up after a power-on
RTC_NOINIT_ATTR static uint32_t rtcBaseMs;   // ms since power-on before this boot
RTC_NOINIT_ATTR static uint32_t rtcBoots;    // boots since power-on, this one included
RTC_NOINIT_ATTR static uint32_t rtcCrashes;  // panic, watchdog and brown-out resets since power-on
RTC_NOINIT_ATTR static uint32_t btBootFlag;  // set by the window just before its restart
RTC_NOINIT_ATTR static uint32_t rtcLastMs;   // ms since power-on, updated every second by loop()
#define RTC_VALID 0x0B7B0071UL
#define BT_BOOT_FLAG 0xB7B007UL

static uint32_t sincePowerOnMs() { return rtcBaseMs + millis(); }

// ---- Event log: RAM ring, lost on reset ----

static portMUX_TYPE logLock = portMUX_INITIALIZER_UNLOCKED;
static char events[64][80];
static uint32_t eventCount = 0;
static void event(const char* fmt, ...) {
    char e[sizeof events[0]];
    const int n = snprintf(e, sizeof e, "%lu ", (unsigned long)(sincePowerOnMs() / 1000));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(e + n, sizeof e - n, fmt, ap);
    va_end(ap);
    portENTER_CRITICAL(&logLock);  // written from loop() and the Bluetooth tasks
    memcpy(events[eventCount % 64], e, sizeof e);
    eventCount++;
    portEXIT_CRITICAL(&logLock);
    Serial.println(e);
}

// ---- Bridge Wi-Fi settings, read only (record layout in bridge_record.h) ----

static void takeText(char* dst, size_t cap, const char* src, size_t srcCap) {
    if (memchr(src, 0, srcCap)) strlcpy(dst, src, cap);
}

static WifiSettings readBridgeWifi() {
    WifiSettings w;
    nvs_handle_t h;
    if (nvs_open("bridge-state", NVS_READONLY, &h) != ESP_OK) {
        event("bridge settings: none stored, defaults");
        return w;
    }
    static BridgeState st;  // off the stack
    size_t size = sizeof st;
    const esp_err_t r = nvs_get_blob(h, "state", &st, &size);
    nvs_close(h);
    if (r != ESP_OK || size != sizeof st || st.version != 3) {
        event("bridge settings: no format 3 record (0x%x), defaults", (unsigned)r);
        return w;
    }
    const BridgeSnapshot& s = st.trial ? st.previous : st.active;  // trial: last kept values
    const BridgeValues& v = s.values;
    auto has = [&](int bit) { return (s.overrides >> bit) & 1; };
    if (has(BIT_NS)) takeText(w.netSsid, sizeof w.netSsid, v.netSsid, sizeof v.netSsid);
    if (has(BIT_NP)) takeText(w.netPass, sizeof w.netPass, v.netPass, sizeof v.netPass);
    if (has(BIT_NJ) && v.joinSeconds >= 5 && v.joinSeconds <= 120) w.joinSeconds = v.joinSeconds;
    if (has(BIT_HS) && v.hotspotSsid[0]) takeText(w.hotspotSsid, sizeof w.hotspotSsid, v.hotspotSsid, sizeof v.hotspotSsid);
    if (has(BIT_HP) && strnlen(v.hotspotPass, sizeof v.hotspotPass) >= 8)
        takeText(w.hotspotPass, sizeof w.hotspotPass, v.hotspotPass, sizeof v.hotspotPass);
    if (has(BIT_HA) && v.hotspotIp) w.hotspotIp = v.hotspotIp;
    event("bridge settings: record read%s", st.trial ? " (trial: kept values used)" : "");
    return w;
}

// ---- OTA window (as the two-identity test, without password) ----

static volatile bool otaRunning = false;
static void navSubscribeCheck();
RTC_NOINIT_ATTR static uint32_t otaOnlyMagic;  // survives esp_restart()
#define OTA_ONLY_MAGIC 0x07A0B1E5UL

static void otaWindow(uint32_t windowMs, bool hotspotOnly) {
    const WifiSettings w = readBridgeWifi();
    WiFi.persistent(false);
    WiFi.setHostname(HOSTNAME);
    WiFi.mode(WIFI_STA);
    if (w.netSsid[0] && !hotspotOnly) {
        WiFi.begin(w.netSsid, w.netPass);
        Serial.printf("Joining the stored network for up to %u s\n", w.joinSeconds);
        const uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < w.joinSeconds * 1000UL) delay(250);
    }
    if (WiFi.status() == WL_CONNECTED) {
        event("wifi: network joined");  // address on USB serial only (public repo, S-entries)
        Serial.printf("OTA address %s\n", WiFi.localIP().toString().c_str());
    } else {
        WiFi.disconnect();
        WiFi.mode(WIFI_AP);
        if (WiFi.softAP(w.hotspotSsid, w.hotspotPass, HOTSPOT_CHANNEL)) {
            delay(2000);  // as the bridge, before softAPConfig
            const IPAddress ip(w.hotspotIp);
            WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0));
            esp_netif_t* ap = WiFi.AP.netif();
            if (!ap || esp_netif_dhcps_stop(ap) == ESP_FAIL || esp_netif_dhcps_start(ap) != ESP_OK)
                event("wifi: DHCP restart failed");
            if (WiFi.softAPgetStationNum()) esp_wifi_deauth_sta(0);
            event("wifi: hotspot open");
            Serial.printf("OTA address %s\n", WiFi.softAPIP().toString().c_str());
        } else {
            event("wifi: hotspot failed, no OTA this start");
        }
    }

    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.setMdnsEnabled(false);
    ArduinoOTA.onStart([]() {
        otaRunning = true;
        Serial.println("OTA upload started");
    });
    ArduinoOTA.onEnd([]() {
        rtcBaseMs = sincePowerOnMs();  // ArduinoOTA restarts next: a software restart, Bluetooth boot
        Serial.println("OTA upload received, restarting");
    });
    ArduinoOTA.onError([](ota_error_t e) {
        otaRunning = false;
        Serial.printf("OTA upload failed (%u)\n", (unsigned)e);
    });
    ArduinoOTA.begin();
    event("ota: window open for %lu s", windowMs / 1000);
    const uint32_t opened = millis();
    while (millis() - opened < windowMs || otaRunning) {
        ArduinoOTA.handle();
        navSubscribeCheck();
        delay(10);
    }
    ArduinoOTA.end();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    const esp_err_t wd = esp_wifi_deinit();  // release Wi-Fi from the radio coexistence
    event("ota: window closed, wifi off (deinit 0x%x)", (unsigned)wd);
}

// ---- Links ----

enum { NAV = 0, RADIO = 1 };
struct Link {
    const char* tag;
    char letter;
    volatile bool up = false;
    volatile uint32_t lostAt = 0;
    volatile uint32_t pauseUntil = 0;
    uint32_t sent = 0, ups = 0;
};
static Link links[2] = {{"NAV", 'N'}, {"RADIO", 'R'}};

static BluetoothSerial spp;
static BLEServer* server = nullptr;
static BLECharacteristic* tx = nullptr;
static volatile uint16_t navConnId = 0xFFFF;
static volatile bool navSubscribed = false;
static volatile bool navAdvRestart = false;
static volatile uint32_t navConnectAt = 0;

static portMUX_TYPE cmdLock = portMUX_INITIALIZER_UNLOCKED;
static char pendingCmd[33];
static volatile int pendingFrom = -1;  // NAV, RADIO or -1 (USB)
static volatile bool cmdPending = false;
static int replyTo = -1;

static void linkUp(int i) {
    Link& l = links[i];
    l.up = true;
    l.ups++;
    if (l.lostAt)
        event("%s connect after %lu s down", l.tag, (unsigned long)((millis() - l.lostAt) / 1000));
    else
        event("%s connect", l.tag);
    l.lostAt = 0;
}

static void linkDown(int i, int reason) {
    Link& l = links[i];
    l.up = false;
    l.lostAt = millis() ? millis() : 1;
    event("%s disconnect reason=0x%x", l.tag, reason);
}

static void sendTo(int i, const char* data, size_t n) {
    if (i == NAV) {
        if (!links[NAV].up || !navSubscribed || !tx) return;
        tx->setValue((uint8_t*)data, n);
        tx->notify();
    } else if (i == RADIO) {
        if (links[RADIO].up && spp.hasClient()) spp.write((const uint8_t*)data, n);
    }
}

static void reply(const char* text) {
    Serial.println(text);
    if (replyTo < 0) return;
    char line[100];
    const int n = snprintf(line, sizeof line, "%s\r\n", text);
    sendTo(replyTo, line, n);
}

// NAV: BLE
class NavServer : public BLEServerCallbacks {
    void onConnect(BLEServer*, esp_ble_gatts_cb_param_t* p) override {
        navConnId = p->connect.conn_id;
        navSubscribed = false;
        navConnectAt = millis() ? millis() : 1;
        linkUp(NAV);
    }
    void onDisconnect(BLEServer*, esp_ble_gatts_cb_param_t* p) override {
        navConnId = 0xFFFF;
        navSubscribed = false;
        linkDown(NAV, p->disconnect.reason);
        navAdvRestart = true;  // loop() restarts advertising unless NAV is paused
    }
};
class NavCccd : public BLEDescriptorCallbacks {
    void onWrite(BLEDescriptor* d) override {
        navSubscribed = d->getValue()[0] & 1;
        event("NAV subscribe %u", (unsigned)navSubscribed);
    }
};
class NavRx : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* c) override {
        const String v = c->getValue();
        portENTER_CRITICAL(&cmdLock);
        strlcpy(pendingCmd, v.c_str(), sizeof pendingCmd);
        pendingFrom = NAV;
        cmdPending = true;
        portEXIT_CRITICAL(&cmdLock);
    }
};

// RADIO: Classic SPP
static void sppEvent(esp_spp_cb_event_t e, esp_spp_cb_param_t* p) {
    if (e == ESP_SPP_SRV_OPEN_EVT) {
        if (links[RADIO].pauseUntil) {  // dropped: refuse until the pause ends
            event("RADIO connect refused (paused)");
            esp_spp_disconnect(p->srv_open.handle);
            return;
        }
        linkUp(RADIO);
    } else if (e == ESP_SPP_CLOSE_EVT) {
        if (links[RADIO].up) linkDown(RADIO, p->close.status);
    }
}

static void radioScan(bool on) {
    esp_bt_gap_set_scan_mode(on ? ESP_BT_CONNECTABLE : ESP_BT_NON_CONNECTABLE,
                             on ? ESP_BT_GENERAL_DISCOVERABLE : ESP_BT_NON_DISCOVERABLE);
}

void navSubscribeCheck() {
    if (!server || !links[NAV].up || navSubscribed || !navConnectAt) return;
    if (millis() - navConnectAt < NAV_SUBSCRIBE_MS) return;
    navConnectAt = 0;  // once per connection
    event("NAV not subscribed after %lu s, closing", NAV_SUBSCRIBE_MS / 1000);
    if (navConnId != 0xFFFF) server->disconnect(navConnId);
}

static void navAdvertise() {
    if (links[NAV].pauseUntil || links[NAV].up) return;
    BLEDevice::startAdvertising();
    event("advertising NAV");
}

static void status() {
    char line[120];
    snprintf(line, sizeof line, "STATUS %s up=%lus pon=%lus boots=%lu crashes=%lu heap=%u/%u/%u", TEST_VERSION,
             (unsigned long)(millis() / 1000), (unsigned long)(sincePowerOnMs() / 1000), (unsigned long)rtcBoots,
             (unsigned long)rtcCrashes, (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024),
             (unsigned)(ESP.getMaxAllocHeap() / 1024));
    reply(line);
    for (int i = 0; i < 2; i++) {
        const Link& l = links[i];
        snprintf(line, sizeof line, "%s link=%s%s sent=%lu ups=%lu paused=%d", l.tag, l.up ? "up" : "none",
                 i == NAV ? (navSubscribed ? " sub=1" : " sub=0") : "", (unsigned long)l.sent, (unsigned long)l.ups,
                 l.pauseUntil != 0);
        reply(line);
    }
}

static void command(String line) {
    line.trim();
    line.toUpperCase();
    if (!line.length()) return;
    if (line == "STATUS") {
        status();
    } else if (line == "LOG") {
        const uint32_t first = eventCount > 64 ? eventCount - 64 : 0;
        for (uint32_t i = first; i < eventCount; i++) {
            char e[sizeof events[0]];
            portENTER_CRITICAL(&logLock);
            memcpy(e, events[i % 64], sizeof e);
            portEXIT_CRITICAL(&logLock);
            reply(e);
            delay(20);
        }
        reply("LOG end");
    } else if (line.startsWith("DROP ")) {
        const int sp = line.indexOf(' ', 5);
        const String who = sp > 0 ? line.substring(5, sp) : "";
        const long s = sp > 0 ? line.substring(sp + 1).toInt() : 0;
        const bool nav = who == "NAV" || who == "ALL", radio = who == "RADIO" || who == "ALL";
        if ((!nav && !radio) || s < 5 || s > 900) {
            reply("DROP NAV|RADIO|ALL <5..900 s>");
            return;
        }
        reply("DROP ok");
        delay(200);
        if (nav) {
            links[NAV].pauseUntil = millis() + s * 1000UL;
            BLEDevice::stopAdvertising();
            if (links[NAV].up && navConnId != 0xFFFF) server->disconnect(navConnId);
            event("NAV dropped for %ld s", s);
        }
        if (radio) {
            links[RADIO].pauseUntil = millis() + s * 1000UL;
            radioScan(false);
            if (links[RADIO].up) spp.disconnect();
            event("RADIO dropped for %ld s", s);
        }
    } else if (line == "OTAMODE") {
        reply("OTAMODE: restarting into the update window");
        delay(300);
        otaOnlyMagic = OTA_ONLY_MAGIC;
        rtcBaseMs = sincePowerOnMs();
        esp_restart();
    } else if (line == "RESTART") {
        reply("RESTART: software restart into Bluetooth");
        delay(300);
        rtcBaseMs = sincePowerOnMs();
        esp_restart();
    } else {
        reply("Commands: STATUS LOG DROP NAV|RADIO|ALL <s> OTAMODE RESTART");
    }
}

static void startBluetooth() {
    const uint32_t before = ESP.getFreeHeap();
    spp.enableSSP(false, false);  // no input, no output: Just Works
    spp.onConfirmRequest([](uint32_t) { spp.confirmReply(true); });
    spp.onAuthComplete([](boolean ok) { event("RADIO pairing %s", ok ? "ok" : "failed"); });
    spp.register_callback(sppEvent);
    if (!spp.begin("BridgeTom-RADIO", false, false)) event("RADIO: SPP start failed");
    const uint32_t afterSpp = ESP.getFreeHeap();
    event("bt modem sleep off: 0x%x", (unsigned)esp_bt_sleep_disable());  // Classic page scan needs the radio awake
    const uint8_t* bd = esp_bt_dev_get_address();
    if (bd) Serial.printf("Classic address %02X:%02X:%02X:%02X:%02X:%02X\n", bd[0], bd[1], bd[2], bd[3], bd[4], bd[5]);
#if WITH_BLE

    BLEDevice::init("BridgeTom-NAV");
    BLEDevice::setMTU(247);
    server = BLEDevice::createServer();
    server->setCallbacks(new NavServer());
    BLEService* nus = server->createService(NUS_SERVICE);
    nus->createCharacteristic(NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR)
        ->setCallbacks(new NavRx());
    tx = nus->createCharacteristic(NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
    BLE2902* cccd = new BLE2902();
    cccd->setCallbacks(new NavCccd());
    tx->addDescriptor(cccd);
    nus->start();
    BLEAdvertising* adv = BLEDevice::getAdvertising();
    BLEAdvertisementData data;
    data.setFlags(ESP_BLE_ADV_FLAG_GEN_DISC);  // LE only flag left out: the device is dual mode
    data.setCompleteServices(BLEUUID(NUS_SERVICE));
    adv->setAdvertisementData(data);
    BLEAdvertisementData scan;
    scan.setName("BridgeTom-NAV");
    adv->setScanResponseData(scan);
    navAdvertise();
#endif
    event("bt on: heap %u kB before, spp -%u kB, ble -%u kB, free %u kB, block %u kB", (unsigned)(before / 1024),
          (unsigned)((before - afterSpp) / 1024), (unsigned)((afterSpp - ESP.getFreeHeap()) / 1024),
          (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
    status();
}

void setup() {
    Serial.begin(115200);
    Serial.printf("\n%s\n", TEST_VERSION);
    const esp_reset_reason_t why = esp_reset_reason();
    const bool powerOn = why == ESP_RST_POWERON || rtcValid != RTC_VALID;
    if (powerOn) {
        rtcValid = RTC_VALID;
        rtcBaseMs = 0;
        rtcLastMs = 0;
        rtcBoots = 0;
        rtcCrashes = 0;
        btBootFlag = 0;
        otaOnlyMagic = 0;
    }
    rtcBoots++;
    const bool crash = why == ESP_RST_PANIC || why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT ||
                       why == ESP_RST_WDT || why == ESP_RST_BROWNOUT;
    if (crash) rtcCrashes++;
    const bool fromWindow = btBootFlag == BT_BOOT_FLAG;
    btBootFlag = 0;
    if (crash) rtcBaseMs = rtcLastMs;  // no clean hand-over: last time loop() saw, up to 1 s short
    event("boot %lu reason %d%s%s", (unsigned long)rtcBoots, (int)why, powerOn ? " power-on" : "",
          crash ? " crash" : fromWindow ? " after window" : "");

    if (otaOnlyMagic == OTA_ONLY_MAGIC) {
        otaOnlyMagic = 0;
        event("OTAMODE: update window without Bluetooth");
        otaWindow(OTA_ONLY_WINDOW_MS, false);
        rtcBaseMs = sincePowerOnMs();
        esp_restart();  // software restart: Bluetooth boot
    }
    if (powerOn) {
        event("start window: Wi-Fi only, %lu s", OTA_WINDOW_MS / 1000);
        otaWindow(OTA_WINDOW_MS, true);
        btBootFlag = BT_BOOT_FLAG;
        rtcBaseMs = sincePowerOnMs();
        Serial.flush();
        esp_restart();
    }
    event("bluetooth boot, wifi never started");
    startBluetooth();
    enableLoopWDT();
}

void loop() {
    static String serialLine, sppLine;
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            replyTo = -1;
            command(serialLine);
            serialLine = "";
        } else if (serialLine.length() < 32) {
            serialLine += c;
        }
    }
    while (spp.available()) {
        const char c = spp.read();
        if (c == '\n' || c == '\r') {
            replyTo = RADIO;
            command(sppLine);
            sppLine = "";
            replyTo = -1;
        } else if (sppLine.length() < 32) {
            sppLine += c;
        }
    }
    if (cmdPending) {
        char cmd[sizeof pendingCmd];
        portENTER_CRITICAL(&cmdLock);
        memcpy(cmd, pendingCmd, sizeof cmd);
        replyTo = pendingFrom;
        cmdPending = false;
        portEXIT_CRITICAL(&cmdLock);
        command(String(cmd));
        replyTo = -1;
    }

    // Pauses end; NAV advertising restarts after a disconnect
    for (int i = 0; i < 2; i++) {
        Link& l = links[i];
        if (l.pauseUntil && (int32_t)(millis() - l.pauseUntil) >= 0) {
            l.pauseUntil = 0;
            event("%s pause over", l.tag);
            if (i == NAV) navAdvRestart = true;
            else radioScan(true);
        }
    }
    navSubscribeCheck();
    if (navAdvRestart) {
        navAdvRestart = false;
        delay(50);
        navAdvertise();
    }

    // Diagnostics to both links
    static uint32_t mirrored = 0;
    while (mirrored < eventCount) {
        if (eventCount - mirrored > 64) mirrored = eventCount - 64;
        char e[sizeof events[0]];
        portENTER_CRITICAL(&logLock);
        memcpy(e, events[mirrored % 64], sizeof e);
        portEXIT_CRITICAL(&logLock);
        mirrored++;
        char out[100];
        const int n = snprintf(out, sizeof out, "$PBLEL,%s\r\n", e);
        sendTo(NAV, out, n);
        sendTo(RADIO, out, n);
    }
    static uint32_t lastBeat = 0;
    if (millis() - lastBeat >= 10000) {
        lastBeat = millis();
        char out[100];
        const int n = snprintf(out, sizeof out, "$PBLES,up=%lu,nav=%d,radio=%d,heapmin=%u,block=%u\r\n",
                               (unsigned long)(millis() / 1000), (int)links[NAV].up, (int)links[RADIO].up,
                               (unsigned)(ESP.getMinFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
        sendTo(NAV, out, n);
        sendTo(RADIO, out, n);
    }

    static uint32_t last = 0;
    if (millis() - last >= 1000) {
        last = millis();
        rtcLastMs = sincePowerOnMs();
        for (int i = 0; i < 2; i++) {
            if (!links[i].up || (i == NAV && !navSubscribed)) continue;
            char body[32], out[40];
            snprintf(body, sizeof body, "PBLE%c,%lu", links[i].letter, (unsigned long)(millis() / 1000));
            uint8_t cs = 0;
            for (const char* p = body; *p; p++) cs ^= (uint8_t)*p;
            const int n = snprintf(out, sizeof out, "$%s*%02X\r\n", body, cs);
            sendTo(i, out, n);
            links[i].sent++;
        }
    }
    delay(5);
}
