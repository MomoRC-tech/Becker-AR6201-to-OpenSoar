/*
 * BLE Stage 1a: random-address reconnect test (issue #6, roadmap 3.1).
 *
 * Runs on the assembled bridge in place of the bridge firmware, uploaded over the air.
 * One Nordic UART endpoint sends a numbered sentence every second. Checks whether
 * stock OpenSoar reconnects by itself to a random static address after a phone
 * reboot, unbonded and bonded, with a public-address control.
 *
 * Start-up:
 *   1. Wi-Fi as the bridge: join the network stored on the settings page, otherwise
 *      open the bridge hotspot. Settings are read only, never written.
 *   2. ArduinoOTA with the bridge hostname and OTA password for OTA_WINDOW_MS. An
 *      upload that has started runs to its end. A power cycle reopens the window.
 *   3. Wi-Fi off, BLE on, advertising starts: power-on is the "start advertising" step.
 *
 * Variant (build time, ble_variant.h written per build, ignored by Git):
 *   BLE_MODE 'r' random static, unbonded   name BLE-Test-R
 *   BLE_MODE 'b' random static, bonded     name BLE-Test-B
 *   BLE_MODE 'p' public address (control)  name BLE-Test-P
 * The random address is created once and kept in NVS namespace "bleaddr", shared
 * by both random variants. Bonds: NimBLE namespace "nimble_bond".
 *
 * Optional commands: text written to the receive characteristic (nRF Connect) or on
 * USB serial (GPIO1/3, 115200), one per write or line; replies as notifications:
 *   STATUS        variant, address, advertising, links, bonds, counter
 *   LOG           event log (connects, security, subscriptions, advertising) with times
 *   PAUSE <s>     drop links, stop advertising for s seconds (10..900)
 *   CLEAR         delete all bonds
 *
 * NimBLE-Arduino 2.5.2 (Apache-2.0). ESP32 Dev Module, Minimal SPIFFS, 160 MHz.
 */
#include <ArduinoOTA.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <nvs.h>

#include "bridge_record.h"

#if __has_include("ble_variant.h")
#include "ble_variant.h"
#endif
#ifndef BLE_MODE
#error "Build with ble_variant.h defining BLE_MODE 'r', 'b' or 'p'."
#endif
static_assert(BLE_MODE == 'r' || BLE_MODE == 'b' || BLE_MODE == 'p', "BLE_MODE is 'r', 'b' or 'p'");

#define TEST_VERSION "ble-addr-test 1a.3"
#define OTA_WINDOW_MS 120000UL
// As the bridge (firmware/bridge/config.h)
#define HOSTNAME "wifi-bridgetom"
#define OTA_PASSWORD "BridgeTom-ota"
#define HOTSPOT_CHANNEL 11

static const char* NUS_SERVICE = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

// ---- Event log: RAM ring, lost on reset ----

static char events[48][72];
static uint32_t eventCount = 0;
static void event(const char* fmt, ...) {
    char* e = events[eventCount % 48];
    const int n = snprintf(e, sizeof events[0], "%lu ", (unsigned long)(millis() / 1000));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(e + n, sizeof events[0] - n, fmt, ap);
    va_end(ap);
    eventCount++;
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
    static BridgeState st;  // 568 bytes, off the stack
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

// ---- OTA window ----

static volatile bool otaRunning = false;

static void otaWindow() {
    const WifiSettings w = readBridgeWifi();
    WiFi.persistent(false);
    WiFi.setHostname(HOSTNAME);
    WiFi.mode(WIFI_STA);
    if (w.netSsid[0]) {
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
            // As the bridge: restart DHCP so leases come from the hotspot's range, not 192.168.4.x
            // (1a.2 skipped this, and the PC could no longer reach 10.10.10.10 for an upload).
            esp_netif_t* ap = WiFi.AP.netif();
            if (!ap || esp_netif_dhcps_stop(ap) == ESP_FAIL || esp_netif_dhcps_start(ap) != ESP_OK)
                event("wifi: DHCP restart failed");
            if (WiFi.softAPgetStationNum()) esp_wifi_deauth_sta(0);  // early joiners rejoin for a new lease
            event("wifi: hotspot open");
            Serial.printf("OTA address %s\n", WiFi.softAPIP().toString().c_str());
        } else {
            event("wifi: hotspot failed, no OTA this start");
        }
    }

    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.setMdnsEnabled(false);
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.onStart([]() {
        otaRunning = true;
        Serial.println("OTA upload started");
    });
    ArduinoOTA.onEnd([]() { Serial.println("OTA upload received, restarting"); });
    ArduinoOTA.onError([](ota_error_t e) {
        otaRunning = false;
        Serial.printf("OTA upload failed (%u)\n", (unsigned)e);
    });
    ArduinoOTA.begin();
    event("ota: window open for %lu s", OTA_WINDOW_MS / 1000);
    while (millis() < OTA_WINDOW_MS || otaRunning) {  // handle() runs a whole upload, then restarts
        ArduinoOTA.handle();
        delay(10);
    }
    ArduinoOTA.end();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    event("ota: window closed, wifi off");
}

// ---- BLE endpoint ----

static Preferences addrPrefs;
static uint8_t randomAddr[6];
static NimBLEServer* server = nullptr;
static NimBLECharacteristic* tx = nullptr;
static uint32_t counter = 0, pauseUntil = 0;
static uint16_t subscribed[3] = {BLE_HS_CONN_HANDLE_NONE, BLE_HS_CONN_HANDLE_NONE, BLE_HS_CONN_HANDLE_NONE};

// Commands arrive in the NimBLE task; loop() runs them.
static portMUX_TYPE cmdLock = portMUX_INITIALIZER_UNLOCKED;
static char pendingCmd[33];
static volatile bool cmdPending = false;

static void reply(const char* text) {
    Serial.println(text);
    if (!tx) return;
    char line[80];
    const int n = snprintf(line, sizeof line, "%s\r\n", text);
    for (auto h : subscribed)
        if (h != BLE_HS_CONN_HANDLE_NONE) tx->notify((const uint8_t*)line, n, h);
}

static void loadRandomAddress() {
    addrPrefs.begin("bleaddr", false);
    if (addrPrefs.getBytes("raddr", randomAddr, sizeof randomAddr) != sizeof randomAddr) {
        esp_fill_random(randomAddr, sizeof randomAddr);
        randomAddr[5] |= 0xC0;  // random static: two top bits set (little-endian, MSB last)
        addrPrefs.putBytes("raddr", randomAddr, sizeof randomAddr);
        event("random address created");
    }
    addrPrefs.end();
}

static const char* modeName() { return BLE_MODE == 'p' ? "public" : BLE_MODE == 'b' ? "random-bonded" : "random"; }
static const char* deviceName() { return BLE_MODE == 'p' ? "BLE-Test-P" : BLE_MODE == 'b' ? "BLE-Test-B" : "BLE-Test-R"; }

static void startAdvertising() {
    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    if (server->getConnectedCount() >= 3) return;
    if (adv->start()) event("advertising %s", modeName());  // the reconnect clock starts here
}

static void status() {
    char addr[18], line[160];
    if (BLE_MODE == 'p')
        snprintf(addr, sizeof addr, "%s", NimBLEDevice::getAddress().toString().c_str());
    else
        snprintf(addr, sizeof addr, "%02x:%02x:%02x:%02x:%02x:%02x", randomAddr[5], randomAddr[4], randomAddr[3],
                 randomAddr[2], randomAddr[1], randomAddr[0]);
    snprintf(line, sizeof line, "STATUS %s mode=%s addr=%s adv=%s links=%u bonds=%d n=%lu", TEST_VERSION, modeName(),
             addr, NimBLEDevice::getAdvertising()->isAdvertising() ? "on" : "off", (unsigned)server->getConnectedCount(),
             NimBLEDevice::getNumBonds(), (unsigned long)counter);
    reply(line);
}

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer*, NimBLEConnInfo& info) override {
        event("connect h=%u peer=%s", info.getConnHandle(), info.getAddress().toString().c_str());
        if (BLE_MODE == 'b') NimBLEDevice::startSecurity(info.getConnHandle());
    }
    void onDisconnect(NimBLEServer*, NimBLEConnInfo& info, int reason) override {
        event("disconnect h=%u reason=0x%x", info.getConnHandle(), reason);
        for (auto& h : subscribed)
            if (h == info.getConnHandle()) h = BLE_HS_CONN_HANDLE_NONE;
    }
    void onMTUChange(uint16_t mtu, NimBLEConnInfo& info) override { event("mtu h=%u %u", info.getConnHandle(), mtu); }
    void onAuthenticationComplete(NimBLEConnInfo& info) override {
        event("security h=%u enc=%d bond=%d id=%s", info.getConnHandle(), info.isEncrypted(), info.isBonded(),
              info.getIdAddress().toString().c_str());
    }
};

class TxCallbacks : public NimBLECharacteristicCallbacks {
    void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo& info, uint16_t subValue) override {
        event("subscribe h=%u value=%u", info.getConnHandle(), subValue);
        for (auto& h : subscribed)
            if (h == info.getConnHandle()) h = BLE_HS_CONN_HANDLE_NONE;
        if (subValue & 1)
            for (auto& h : subscribed)
                if (h == BLE_HS_CONN_HANDLE_NONE) {
                    h = info.getConnHandle();
                    break;
                }
    }
};

class RxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
        const NimBLEAttValue v = c->getValue();
        portENTER_CRITICAL(&cmdLock);
        const size_t n = v.size() < sizeof pendingCmd - 1 ? v.size() : sizeof pendingCmd - 1;
        memcpy(pendingCmd, v.data(), n);
        pendingCmd[n] = 0;
        cmdPending = true;
        portEXIT_CRITICAL(&cmdLock);
    }
};

static ServerCallbacks serverCallbacks;
static TxCallbacks txCallbacks;
static RxCallbacks rxCallbacks;

static void command(String line) {
    line.trim();
    line.toUpperCase();
    if (!line.length()) return;
    if (line == "STATUS") {
        status();
    } else if (line == "LOG") {
        const uint32_t first = eventCount > 48 ? eventCount - 48 : 0;
        for (uint32_t i = first; i < eventCount; i++) {
            reply(events[i % 48]);
            delay(20);  // let the notifications go out
        }
        reply("LOG end");
    } else if (line.startsWith("PAUSE ")) {
        const long s = line.substring(6).toInt();
        if (s < 10 || s > 900) {
            reply("PAUSE needs 10..900 s");
            return;
        }
        reply("PAUSE ok");
        delay(200);
        NimBLEDevice::getAdvertising()->stop();
        for (uint16_t h : server->getPeerDevices()) server->disconnect(h);
        pauseUntil = millis() + s * 1000UL;
        if (!pauseUntil) pauseUntil = 1;
        event("pause %ld s", s);
    } else if (line == "CLEAR") {
        reply(NimBLEDevice::deleteAllBonds() ? "CLEAR ok" : "CLEAR failed");
    } else {
        reply("Commands: STATUS LOG PAUSE <s> CLEAR");
    }
}

static void startBle() {
    loadRandomAddress();
    NimBLEDevice::init(deviceName());
    NimBLEDevice::setMTU(247);
    if (BLE_MODE == 'p') {
        NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC);
    } else {
        NimBLEDevice::setOwnAddr(randomAddr);
        NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM);
    }
    NimBLEDevice::setSecurityAuth(BLE_MODE == 'b', false, BLE_MODE == 'b');  // bonded: Just Works, LE Secure Connections
    server = NimBLEDevice::createServer();
    server->setCallbacks(&serverCallbacks, false);
    server->advertiseOnDisconnect(false);  // loop() restarts advertising and logs it
    NimBLEService* nus = server->createService(NUS_SERVICE);
    nus->createCharacteristic(NUS_RX, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR)->setCallbacks(&rxCallbacks);
    tx = nus->createCharacteristic(NUS_TX, NIMBLE_PROPERTY::NOTIFY);  // CCCD added by NimBLE
    tx->setCallbacks(&txCallbacks);
    server->start();

    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    NimBLEAdvertisementData data, scan;
    data.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
    data.addServiceUUID(NimBLEUUID(NUS_SERVICE));
    scan.setName(deviceName());
    adv->setAdvertisementData(data);
    adv->setScanResponseData(scan);
    event("ble on, bonds=%d", NimBLEDevice::getNumBonds());
    status();
    startAdvertising();
}

void setup() {
    Serial.begin(115200);
    Serial.printf("\n%s, variant %s\n", TEST_VERSION, modeName());
    otaWindow();
    startBle();
    enableLoopWDT();  // after the OTA window: an upload in handle() would trip it
}

void loop() {
    static String serialLine;
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            command(serialLine);
            serialLine = "";
        } else if (serialLine.length() < 32) {
            serialLine += c;
        }
    }
    if (cmdPending) {
        char cmd[sizeof pendingCmd];
        portENTER_CRITICAL(&cmdLock);
        memcpy(cmd, pendingCmd, sizeof cmd);
        cmdPending = false;
        portEXIT_CRITICAL(&cmdLock);
        command(String(cmd));
    }

    static uint32_t advTry = 0;
    if (pauseUntil && (int32_t)(millis() - pauseUntil) >= 0) {
        pauseUntil = 0;
        startAdvertising();
    } else if (!pauseUntil && millis() - advTry >= 1000 && !NimBLEDevice::getAdvertising()->isAdvertising() &&
               server->getConnectedCount() < 3) {
        advTry = millis();
        startAdvertising();  // after a disconnect, or for a second central
    }

    static uint32_t last = 0;
    if (millis() - last >= 1000) {
        last = millis();
        counter++;
        char body[40], out[48];
        snprintf(body, sizeof body, "PBLET,%c,%lu", BLE_MODE, (unsigned long)counter);
        uint8_t cs = 0;
        for (const char* p = body; *p; p++) cs ^= (uint8_t)*p;
        const int n = snprintf(out, sizeof out, "$%s*%02X\r\n", body, cs);
        for (auto h : subscribed)
            if (h != BLE_HS_CONN_HANDLE_NONE) tx->notify((const uint8_t*)out, n, h);
    }
    delay(5);
}
