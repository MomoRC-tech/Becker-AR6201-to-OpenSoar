// Project (ADR-12): the Becker radio port. One app owns it at a time (ADR-01), with the UART
// handover between owners, the tracking of the owner's Wi-Fi station and the forwarding of the
// radio's bytes. Interface in radio_port.h.

#include "radio_port.h"

#include <Arduino.h>
#include <WiFi.h>
#include <driver/uart.h>
#include <esp_wifi.h>
#include <esp_wifi_ap_get_sta_list.h>
#include <lwip/sockets.h>
#include <cerrno>

#include "app_ports.h"
#include "config.h"
#include "flight_log.h"
#include "monitor.h"
#include "settings.h"
#include "status_page.h"
#include "weblog.h"

// The Wi-Fi event task only marks a departed owner. The bridge loop owns sockets.
static portMUX_TYPE radioStationLock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t radioStationMac[6];
static bool radioStationTracked = false;
static bool radioStationLeft = false;

void radioStationDisconnected(WiFiEvent_t, WiFiEventInfo_t info) {
    portENTER_CRITICAL(&radioStationLock);
    if (radioStationTracked && memcmp(radioStationMac, info.wifi_ap_stadisconnected.mac, sizeof(radioStationMac)) == 0)
        radioStationLeft = true;
    portEXIT_CRITICAL(&radioStationLock);
}
static void trackRadioStation(const WiFiClient& owner) {
    wifi_sta_list_t stations;
    wifi_sta_mac_ip_list_t addresses;
    if (!(WiFi.getMode() & WIFI_AP) || owner.localIP() != WiFi.softAPIP() ||
        esp_wifi_ap_get_sta_list(&stations) != ESP_OK ||
        esp_wifi_ap_get_sta_list_with_ip(&stations, &addresses) != ESP_OK)
        return;

    const IPAddress peer = owner.remoteIP();
    for (int i = 0; i < addresses.num; ++i) {
        if (IPAddress(addresses.sta[i].ip.addr) != peer) continue;
        portENTER_CRITICAL(&radioStationLock);
        memcpy(radioStationMac, addresses.sta[i].mac, sizeof(radioStationMac));
        radioStationTracked = true;
        portEXIT_CRITICAL(&radioStationLock);
        break;
    }
}

void closeRadioOwner(WiFiClient& owner) {
    owner.stop();
    freeAppQueue(RADIO_COM, 0);
    portENTER_CRITICAL(&radioStationLock);
    radioStationTracked = false;
    radioStationLeft = false;
    portEXIT_CRITICAL(&radioStationLock);
}

enum class RadioHandover { Ready, Draining, Settling };
static RadioHandover radioHandover = RadioHandover::Ready;
static uint32_t radioTxIdleAt = 0;

bool radioOwnerReady() {
    return TCPClient[RADIO_COM][0].fd() < 0 && radioHandover == RadioHandover::Ready;
}

static void serviceRadioHandover() {
    if (TCPClient[RADIO_COM][0].fd() >= 0 || radioHandover == RadioHandover::Ready) return;
    if (radioHandover == RadioHandover::Draining) {
        if (uart_wait_tx_done(UART_NUM_2, 0) == ESP_OK) {
            radioTxIdleAt = micros();
            radioHandover = RadioHandover::Settling;
        }
        return;
    }
    // Allow one maximum UART character after TX idle for a trailing loop echo
    // to finish on RX. Real radio reply timing is a separate acceptance check.
    const uint32_t baud = settings.port[RADIO_COM].baud;
    const uint32_t frameUs = (12000000u + baud - 1) / baud;  // start + 8 data + parity + 2 stop
    if (micros() - radioTxIdleAt >= frameUs) radioHandover = RadioHandover::Ready;
}

bool adoptRadioOwner(WiFiClient& candidate) {
    if (!radioOwnerReady()) return false;
    WiFiClient& owner = TCPClient[RADIO_COM][0];
    closeRadioOwner(owner);  // Also clear tracking if the core closed the old socket.
    if (!openAppQueue(RADIO_COM, 0)) return false;
    uart_flush_input(UART_NUM_2);
    owner = candidate;
    trackRadioStation(owner);
    return true;
}

// Why the owner is gone (for the web log), or nullptr while it is still there.
static const char* radioOwnerGone(WiFiClient& owner) {
    portENTER_CRITICAL(&radioStationLock);
    const bool left = radioStationLeft;
    portEXIT_CRITICAL(&radioStationLock);
    if (left) return "the phone left the hotspot";
    if (owner.available() > 0) return nullptr;
    if (owner.fd() < 0) return "connection closed";

    // Core 3.3.12 connected() treats a zero-length recv (TCP FIN) as connected.
    uint8_t byte;
    const int result = recv(owner.fd(), &byte, sizeof(byte), MSG_DONTWAIT | MSG_PEEK);
    if (result == 0) return "closed by the app";
    if (result < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) return "connection lost";
    return nullptr;
}

void serviceRadioPort() {
    WiFiClient& owner = TCPClient[RADIO_COM][0];
    HardwareSerial& radio = *COM[RADIO_COM];
    // 0.5.10: a receive error on the radio line (buffer full, FIFO overflow, framing) means
    // bytes from the radio were lost or damaged; close the session rather than pass a gap on.
    static uint32_t radioErrorsSeen = 0;
    const uint32_t radioErrors = portStats[RADIO_COM].uartErrors.load(std::memory_order_relaxed);
    if (radioErrors != radioErrorsSeen) {
        radioErrorsSeen = radioErrors;
        if (owner.fd() >= 0) {
            LOGW(LOG_RADIO, "Radio receive error, session closed so no damaged reply reaches the app");
            closeRadioOwner(owner);
        }
    }
    if (owner.fd() >= 0) {
        if (const char* why = radioOwnerGone(owner)) {
            LOGI(LOG_RADIO, "App released the radio port: %s", why);
            closeRadioOwner(owner);
        }
    }
    serviceRadioHandover();

    if (server[RADIO_COM]->hasClient()) {
        WiFiClient candidate = server[RADIO_COM]->accept();
        const bool ready = radioOwnerReady();
        if (candidate.fd() >= 0 && ready && !loopSession.budgetFree()) {
            loopSession.refused(RADIO_COM, (uint32_t)candidate.remoteIP(), millis());
            candidate.stop();
        } else if (candidate.fd() >= 0 && ready && appKeepalive(candidate)) {
            if (!adoptRadioOwner(candidate)) {
                LOGW(LOG_RADIO, "App %s refused: no memory for its queue", candidate.remoteIP().toString().c_str());
                candidate.stop();
            } else {
                loopSession.slotTaken(RADIO_COM, 0, millis());
                loopSession.rememberPhone((uint32_t)owner.remoteIP());
                LOGI(LOG_RADIO, "App %s took the radio port", owner.remoteIP().toString().c_str());
            }
        } else {
            // One line per 30 s at most: an app may retry every second.
            static uint32_t refusedAt = 0, refusedMore = 0;
            if (refusedAt == 0 || (int32_t)(millis() - refusedAt) >= 30000) {  // signed, as above
                LOGW(LOG_RADIO, "App %s refused: %s (%lu more since the last line)", candidate.remoteIP().toString().c_str(),
                     candidate.fd() < 0 ? "connection failed" : owner.fd() >= 0 ? "another app owns the radio port"
                                          : !ready ? "waiting for UART handover" : "socket setup failed",
                     (unsigned long)refusedMore);
                refusedAt = millis() | 1u;
                refusedMore = 0;
            } else {
                refusedMore++;
            }
            candidate.stop();
        }
    }

    if (owner.available() > 0) {
        const int readCount = owner.read(ioBuf, BUFFERSIZE);
        if (readCount > 0) {
            const size_t sent = radio.write(ioBuf, readCount);
            radioHandover = RadioHandover::Draining;
            STAT(RADIO_COM, toDevice, sent);
            MON(RADIO_COM, 1, ioBuf, sent);
            if (sent != (size_t)readCount) {
                LOGW(LOG_RADIO, "Radio took %u of %d bytes, session closed", (unsigned)sent, readCount);
                closeRadioOwner(owner);
            }
        }
    }

    if (const int pending = radio.available()) {
        STAT_PEAK(RADIO_COM, pending);
        const size_t readCount = radio.read(ioBuf, BUFFERSIZE);
        if (readCount > 0) {
            STAT(RADIO_COM, fromDevice, readCount);
            STAT_RX(RADIO_COM);
            MON(RADIO_COM, 0, ioBuf, readCount);
            flightLogRadio(ioBuf, readCount);  // channel changes for the flight log
            // Project (step 5): queued, never waited for; the session closes rather than lose bytes.
            if (owner.fd() >= 0 && queueForApp(RADIO_COM, 0, ioBuf, readCount) > 0) {
                STAT(RADIO_COM, shortWrites, 1);
                LOGW(LOG_RADIO, "App did not take %u radio bytes, session closed", (unsigned)readCount);
                closeRadioOwner(owner);
            }
        }
    }
    int error = 0;
    if (owner.fd() >= 0 && !flushAppQueue(owner, RADIO_COM, 0, error)) {
        LOGI(LOG_RADIO, "App released the radio port: connection lost (error %d)", error);
        closeRadioOwner(owner);
    }
    STAT_CLIENTS(RADIO_COM, owner.fd() >= 0 ? 1 : 0);
}

