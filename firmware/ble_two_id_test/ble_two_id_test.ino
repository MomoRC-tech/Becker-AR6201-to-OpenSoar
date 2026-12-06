/*
 * BLE stage S: two identities on one controller (issue #6, roadmap 3.1).
 *
 * Runs on the assembled bridge in place of the bridge firmware, uploaded over the air.
 * Two Bluetooth identities share one GATT server with a Nordic UART service:
 *   NAV    public address        name BridgeTom-NAV    sends $PBLEN,<s>*CS once a second
 *   RADIO  random static address name BridgeTom-RADIO  sends $PBLER,<s>*CS once a second,
 *          bonded (Just Works, LE Secure Connections), writes counted as accepted only
 *          over its encrypted, bonded link
 * <s> is the uptime in seconds, so a gap in one stream shows how long that link was down.
 * The identity of a link is the address type it was made on, so each sentence goes only to
 * the link of its identity.
 *
 * Advertising: each identity is advertised while it has no link; with both connected, none.
 * A second link to an identity that already has one is closed.
 *   One advertising set (original ESP32): while neither identity is connected, NAV and
 *   RADIO take turns every ADV_SLOT_MS.
 *   Two advertising sets (extended advertising, ESP32-C6 and other Bluetooth 5 chips):
 *   NAV on set 0 and RADIO on set 1, both on air at the same time, with legacy
 *   advertising packets so every phone sees them.
 *
 * Start-up:
 *   1. Wi-Fi as the bridge: join the network stored on the settings page, otherwise
 *      open the bridge hotspot. Settings are read only, never written.
 *   2. ArduinoOTA with the bridge hostname and OTA password for OTA_WINDOW_MS. An
 *      upload that has started runs to its end. A power cycle reopens the window.
 *   3. Wi-Fi off, BLE on, advertising starts.
 * The random address is kept in NVS namespace "bleaddr" (shared with the stage 1a sketch).
 * Bonds: NimBLE namespace "nimble_bond".
 *
 * Diagnostics on the data links (no GATT client needed; the OpenSoar port monitor shows them):
 *   $PBLEL,<event>   each event log line, sent to every subscribed link
 *   $PBLES,...       every 10 s: advertising starts and failures, links, lowest free heap
 *
 * Commands: text written to the receive characteristic of either identity (nRF Connect,
 * OpenSoar has no way to send it) or on USB serial (GPIO1/3, 115200); replies go to the
 * link that sent the command:
 *   STATUS                      identities, links, security, advertising, writes, heap
 *   LOG                         event log with times
 *   DROP NAV|RADIO|ALL <s>      close the link(s) and do not advertise them for s seconds
 *                               (5..900); the other identity keeps streaming
 *   CLEAR                       delete all bonds
 *
 * NimBLE-Arduino 2.5.2 (Apache-2.0).
 * Original ESP32: ESP32 Dev Module, Minimal SPIFFS, 160 MHz.
 * ESP32-C6: FQBN esp32:esp32:esp32c6:FlashSize=8M,PartitionScheme=default_8MB,CPUFreq=160
 * and the build properties
 *   compiler.c.extra_flags=-DCONFIG_BT_NIMBLE_EXT_ADV=1 -DCONFIG_BT_NIMBLE_MAX_EXT_ADV_INSTANCES=2
 *   compiler.cpp.extra_flags=(the same)
 * so that NimBLE-Arduino is built with two advertising sets.
 */
#include <ArduinoOTA.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <nvs.h>

#include "bridge_record.h"

#if !defined(CONFIG_IDF_TARGET_ESP32) && !CONFIG_BT_NIMBLE_EXT_ADV
#error "Bluetooth 5 target: build with CONFIG_BT_NIMBLE_EXT_ADV=1 and CONFIG_BT_NIMBLE_MAX_EXT_ADV_INSTANCES=2 (see the header)"
#endif
#if CONFIG_BT_NIMBLE_EXT_ADV && CONFIG_BT_NIMBLE_MAX_EXT_ADV_INSTANCES < 2
#error "two advertising sets needed: CONFIG_BT_NIMBLE_MAX_EXT_ADV_INSTANCES=2"
#endif

#define TEST_VERSION "ble-two-id-test S.4"
#define OTA_WINDOW_MS 120000UL
#define ADV_SLOT_MS 500UL  // turn length while both identities are advertised
// As the bridge (firmware/bridge/config.h)
#define HOSTNAME "wifi-bridgetom"
#define OTA_PASSWORD "BridgeTom-ota"
#define HOTSPOT_CHANNEL 11

static const char* NUS_SERVICE = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* NUS_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

// ---- Event log: RAM ring, lost on reset ----

static portMUX_TYPE logLock = portMUX_INITIALIZER_UNLOCKED;
static char events[64][80];
static uint32_t eventCount = 0;
static void event(const char* fmt, ...) {
    char e[sizeof events[0]];
    const int n = snprintf(e, sizeof e, "%lu ", (unsigned long)(millis() / 1000));
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(e + n, sizeof e - n, fmt, ap);
    va_end(ap);
    portENTER_CRITICAL(&logLock);  // written from loop() and the NimBLE task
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

// ---- OTA window (as stage 1a) ----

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
            // As the bridge: restart DHCP so leases come from the hotspot's range.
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

// ---- Identities ----

enum { NAV = 0, RADIO = 1, NONE = -1 };

struct Identity {
    const char* tag;
    const char* advName;
    char letter;  // sentence $PBLE<letter>
    uint8_t ownAddrType;
    volatile uint16_t conn = BLE_HS_CONN_HANDLE_NONE;
    volatile bool subscribed = false;
    volatile uint32_t lostAt = 0;     // millis() when the link went down (0: never up or counted)
    volatile uint32_t pauseUntil = 0;  // DROP: no advertising until then
    uint32_t writesOk = 0, writesRejected = 0, extraLinks = 0;  // NimBLE task only
    uint32_t sent = 0;
};
static Identity ids[2] = {
    {"NAV", "BridgeTom-NAV", 'N', BLE_OWN_ADDR_PUBLIC},
    {"RADIO", "BridgeTom-RADIO", 'R', BLE_OWN_ADDR_RANDOM},
};

static Preferences addrPrefs;
static uint8_t randomAddr[6];
static NimBLEServer* server = nullptr;
static NimBLECharacteristic* tx = nullptr;
#if !CONFIG_BT_NIMBLE_EXT_ADV
static int advId = NONE;       // identity being advertised (one set)
static uint32_t advSince = 0;  // millis() of its advertising start
static uint32_t advRetryAt = 0;
#endif
static uint32_t advStarts = 0, advFails = 0;

// Commands arrive in the NimBLE task; loop() runs them.
static portMUX_TYPE cmdLock = portMUX_INITIALIZER_UNLOCKED;
static char pendingCmd[33];
static volatile uint16_t pendingFrom = BLE_HS_CONN_HANDLE_NONE;
static volatile bool cmdPending = false;
static uint16_t replyTo = BLE_HS_CONN_HANDLE_NONE;  // link of the command being run

static int identityOf(uint16_t conn) {
    for (int i = 0; i < 2; i++)
        if (ids[i].conn == conn) return i;
    return NONE;
}

static void reply(const char* text) {
    Serial.println(text);
    if (!tx || replyTo == BLE_HS_CONN_HANDLE_NONE) return;
    char line[96];
    const int n = snprintf(line, sizeof line, "%s\r\n", text);
    tx->notify((const uint8_t*)line, n, replyTo);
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

#if CONFIG_BT_NIMBLE_EXT_ADV
// Two advertising sets: set NAV (0) with the public address, set RADIO (1) with the random
// static address. Created in startBle(), after NimBLEDevice::init().
static NimBLEExtAdvertisement* extAdv[2];
static NimBLEExtAdvertisement* extScan[2];
static uint32_t setRetryAt[2];

static const char* advText() {
    NimBLEExtAdvertising* adv = NimBLEDevice::getAdvertising();
    const bool n = adv->isActive(NAV), r = adv->isActive(RADIO);
    return n && r ? "NAV+RADIO" : n ? "NAV" : r ? "RADIO" : "off";
}

static void advStop(int id) {
    NimBLEExtAdvertising* adv = NimBLEDevice::getAdvertising();
    if (adv->isActive(id)) adv->stop(id);
}

// Called from loop(): each identity without a link has its own set on air.
static void scheduleAdvertising() {
    static uint8_t lastWanted = 0xFF;
    const uint32_t now = millis();
    uint8_t wanted = 0;
    for (int i = 0; i < 2; i++) {
        Identity& d = ids[i];
        if (d.pauseUntil && (int32_t)(now - d.pauseUntil) >= 0) d.pauseUntil = 0;
        if (d.conn == BLE_HS_CONN_HANDLE_NONE && !d.pauseUntil) wanted |= 1 << i;
    }
    if (wanted != lastWanted) {
        lastWanted = wanted;
        event("advertising %s", wanted == 3 ? "NAV+RADIO together" : wanted == 1 ? "NAV" : wanted == 2 ? "RADIO" : "off");
    }
    NimBLEExtAdvertising* adv = NimBLEDevice::getAdvertising();
    for (int i = 0; i < 2; i++) {
        const bool active = adv->isActive(i);  // a connect ends the set
        if (!(wanted & (1 << i))) {
            if (active) adv->stop(i);
            continue;
        }
        if (active || (setRetryAt[i] && (int32_t)(now - setRetryAt[i]) < 0)) continue;
        setRetryAt[i] = 0;
        advStarts++;
        if (!adv->start(i)) {
            advFails++;
            setRetryAt[i] = now + 1000;  // back off: no retry storm on the controller
            if (advFails <= 5 || advFails % 50 == 0) event("advertising %s failed (%lu)", ids[i].tag, (unsigned long)advFails);
        }
    }
}

static void setupAdvertising() {
    NimBLEExtAdvertising* adv = NimBLEDevice::getAdvertising();
    for (int i = 0; i < 2; i++) {
        NimBLEDevice::setOwnAddrType(ids[i].ownAddrType);  // read by the constructor
        extAdv[i] = new NimBLEExtAdvertisement();
        extScan[i] = new NimBLEExtAdvertisement();
        NimBLEExtAdvertisement& a = *extAdv[i];
        a.setLegacyAdvertising(true);  // legacy packets: every phone and OpenSoar scan sees them
        a.setConnectable(true);
        a.setScannable(true);
        a.setMinInterval(48);  // 30..60 ms, as each identity had on air with one set
        a.setMaxInterval(96);
        if (i == RADIO) {
            // NimBLEAddress(bytes, type) takes the most significant byte first and reverses
            // it; randomAddr is stored least significant byte first, as ble_hs_id_set_rnd wants.
            uint8_t msbFirst[6];
            for (int k = 0; k < 6; k++) msbFirst[k] = randomAddr[5 - k];
            a.setAddress(NimBLEAddress(msbFirst, BLE_ADDR_RANDOM));
        }
        a.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
        a.addServiceUUID(NimBLEUUID(NUS_SERVICE));
        extScan[i]->setName(ids[i].advName);
        if (!adv->setInstanceData(i, a) || !adv->setScanResponseData(i, *extScan[i]))
            event("advertising set %s: setup failed", ids[i].tag);
    }
    NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC);
}
#else
static NimBLEAdvertisementData advData[2], scanData[2];

static bool advertise(int id) {
    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    if (adv->isAdvertising()) adv->stop();  // the own-address type changes only while stopped
    advId = NONE;
    if (id == NONE) return true;
    NimBLEDevice::setOwnAddrType(ids[id].ownAddrType);
    adv->setAdvertisementData(advData[id]);
    adv->setScanResponseData(scanData[id]);
    advStarts++;
    if (!adv->start()) {
        advFails++;
        advRetryAt = millis() + 1000;  // back off: no retry storm on the controller
        if (advFails <= 5 || advFails % 50 == 0) event("advertising %s failed (%lu)", ids[id].tag, (unsigned long)advFails);
        return false;
    }
    advId = id;
    advSince = millis();
    return true;
}

// Called from loop(): advertise the identities without a link, taking turns if both.
static void scheduleAdvertising() {
    static uint8_t lastWanted = 0xFF;
    static int turn = NAV;
    const uint32_t now = millis();
    uint8_t wanted = 0;
    for (int i = 0; i < 2; i++) {
        Identity& d = ids[i];
        if (d.pauseUntil && (int32_t)(now - d.pauseUntil) >= 0) d.pauseUntil = 0;
        if (d.conn == BLE_HS_CONN_HANDLE_NONE && !d.pauseUntil) wanted |= 1 << i;
    }
    if (advId != NONE && !NimBLEDevice::getAdvertising()->isAdvertising()) advId = NONE;  // stopped by a connect
    if (wanted != lastWanted) {
        lastWanted = wanted;
        event("advertising %s", wanted == 3 ? "NAV+RADIO in turns" : wanted == 1 ? "NAV" : wanted == 2 ? "RADIO" : "off");
    }
    if (advRetryAt && (int32_t)(now - advRetryAt) < 0) return;
    advRetryAt = 0;
    int target = NONE;
    if (wanted == 1) target = NAV;
    else if (wanted == 2) target = RADIO;
    else if (wanted == 3) {
        if (advId != NONE && now - advSince < ADV_SLOT_MS) return;
        target = turn;
        turn = 1 - turn;
    }
    if (target != advId || (target != NONE && !NimBLEDevice::getAdvertising()->isAdvertising())) advertise(target);
}

static const char* advText() { return advId == NONE ? "off" : ids[advId].tag; }

static void advStop(int id) {
    if (advId == id) advertise(NONE);
}

static void setupAdvertising() {
    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->setMinInterval(48);  // 30..60 ms: each identity is on air only every other turn
    adv->setMaxInterval(96);
    for (int i = 0; i < 2; i++) {
        advData[i].setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
        advData[i].addServiceUUID(NimBLEUUID(NUS_SERVICE));
        scanData[i].setName(ids[i].advName);
    }
}
#endif

static void status() {
    char line[96];
    snprintf(line, sizeof line, "STATUS %s up=%lus adv=%s bonds=%d heap=%u/%u/%u", TEST_VERSION,
             (unsigned long)(millis() / 1000), advText(), NimBLEDevice::getNumBonds(),
             (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024),
             (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) / 1024));
    reply(line);
    for (int i = 0; i < 2; i++) {
        const Identity& d = ids[i];
        char addr[18];
        if (i == NAV)
            snprintf(addr, sizeof addr, "%s", NimBLEDevice::getAddress().toString().c_str());
        else
            snprintf(addr, sizeof addr, "%02x:%02x:%02x:%02x:%02x:%02x", randomAddr[5], randomAddr[4], randomAddr[3],
                     randomAddr[2], randomAddr[1], randomAddr[0]);
        char sec[24] = "";
        if (d.conn != BLE_HS_CONN_HANDLE_NONE) {
            const NimBLEConnInfo info = server->getPeerInfoByHandle(d.conn);
            snprintf(sec, sizeof sec, " enc=%d bond=%d", info.isEncrypted(), info.isBonded());
        }
        snprintf(line, sizeof line, "%s addr=%s link=%s sub=%d%s sent=%lu wr=%lu/%lu extra=%lu", d.tag, addr,
                 d.conn == BLE_HS_CONN_HANDLE_NONE ? "none" : "up", (int)d.subscribed, sec, (unsigned long)d.sent,
                 (unsigned long)d.writesOk, (unsigned long)d.writesRejected, (unsigned long)d.extraLinks);
        reply(line);
    }
}

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* s, NimBLEConnInfo& info) override {
        const uint16_t h = info.getConnHandle();
        ble_gap_conn_desc desc;
        if (ble_gap_conn_find(h, &desc) != 0) {
            event("connect h=%u: no connection record", h);
            return;
        }
        const int id = desc.our_ota_addr.type == BLE_ADDR_RANDOM ? RADIO : NAV;
        Identity& d = ids[id];
        if (d.conn != BLE_HS_CONN_HANDLE_NONE) {
            d.extraLinks++;
            event("%s connect h=%u peer=%s: second link, closed", d.tag, h, info.getAddress().toString().c_str());
            s->disconnect(h);
            return;
        }
        d.conn = h;
        d.subscribed = false;
        if (d.lostAt)
            event("%s connect h=%u peer=%s after %lu s down", d.tag, h, info.getAddress().toString().c_str(),
                  (unsigned long)((millis() - d.lostAt) / 1000));
        else
            event("%s connect h=%u peer=%s", d.tag, h, info.getAddress().toString().c_str());
        d.lostAt = 0;
        if (id == RADIO) NimBLEDevice::startSecurity(h);
    }
    void onDisconnect(NimBLEServer*, NimBLEConnInfo& info, int reason) override {
        const int id = identityOf(info.getConnHandle());
        if (id == NONE) return;  // a closed second link
        Identity& d = ids[id];
        d.conn = BLE_HS_CONN_HANDLE_NONE;
        d.subscribed = false;
        d.lostAt = millis() ? millis() : 1;
        event("%s disconnect h=%u reason=0x%x", d.tag, info.getConnHandle(), reason);
    }
    void onMTUChange(uint16_t mtu, NimBLEConnInfo& info) override {
        const int id = identityOf(info.getConnHandle());
        event("%s mtu %u", id == NONE ? "?" : ids[id].tag, mtu);
    }
    void onAuthenticationComplete(NimBLEConnInfo& info) override {
        const int id = identityOf(info.getConnHandle());
        event("%s security enc=%d bond=%d id=%s", id == NONE ? "?" : ids[id].tag, info.isEncrypted(), info.isBonded(),
              info.getIdAddress().toString().c_str());
    }
};

class TxCallbacks : public NimBLECharacteristicCallbacks {
    void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo& info, uint16_t subValue) override {
        const int id = identityOf(info.getConnHandle());
        if (id == NONE) return;
        ids[id].subscribed = subValue & 1;
        event("%s subscribe %u", ids[id].tag, subValue);
    }
};

class RxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* c, NimBLEConnInfo& info) override {
        const int id = identityOf(info.getConnHandle());
        if (id == RADIO && info.isEncrypted() && info.isBonded())
            ids[id].writesOk++;
        else if (id != NONE)
            ids[id].writesRejected++;  // NAV, or RADIO without its bonded encrypted link
        const NimBLEAttValue v = c->getValue();
        portENTER_CRITICAL(&cmdLock);
        const size_t n = v.size() < sizeof pendingCmd - 1 ? v.size() : sizeof pendingCmd - 1;
        memcpy(pendingCmd, v.data(), n);
        pendingCmd[n] = 0;
        pendingFrom = info.getConnHandle();
        cmdPending = true;
        portEXIT_CRITICAL(&cmdLock);
    }
};

// Security diagnostics: NimBLE host status codes of pairing and encryption (0 = ok;
// 0x3xx = we aborted with SMP reason xx, 0x4xx = the peer did; 13 = timeout).
static ble_gap_event_listener gapListener;
static int onGapEvent(struct ble_gap_event* e, void*) {
    switch (e->type) {
        case BLE_GAP_EVENT_ENC_CHANGE:
            event("gap enc_change h=%u status=0x%x", e->enc_change.conn_handle, e->enc_change.status);
            break;
        case BLE_GAP_EVENT_PARING_COMPLETE:
            event("gap pairing_complete h=%u status=0x%x", e->pairing_complete.conn_handle, e->pairing_complete.status);
            break;
        case BLE_GAP_EVENT_PASSKEY_ACTION:
            event("gap passkey action=%u h=%u", e->passkey.params.action, e->passkey.conn_handle);
            break;
        case BLE_GAP_EVENT_REPEAT_PAIRING:
            event("gap repeat pairing h=%u", e->repeat_pairing.conn_handle);
            break;
        default:
            break;
    }
    return 0;
}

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
        const uint32_t first = eventCount > 64 ? eventCount - 64 : 0;
        for (uint32_t i = first; i < eventCount; i++) {
            char e[sizeof events[0]];
            portENTER_CRITICAL(&logLock);
            memcpy(e, events[i % 64], sizeof e);
            portEXIT_CRITICAL(&logLock);
            reply(e);
            delay(20);  // let the notifications go out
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
        for (int i = 0; i < 2; i++) {
            if (!(i == NAV ? nav : radio)) continue;
            Identity& d = ids[i];
            d.pauseUntil = millis() + s * 1000UL;
            if (!d.pauseUntil) d.pauseUntil = 1;
            advStop(i);
            if (d.conn != BLE_HS_CONN_HANDLE_NONE) server->disconnect(d.conn);
            event("%s dropped for %ld s", d.tag, s);
        }
    } else if (line == "CLEAR") {
        reply(NimBLEDevice::deleteAllBonds() ? "CLEAR ok" : "CLEAR failed");
    } else {
        reply("Commands: STATUS LOG DROP NAV|RADIO|ALL <s> CLEAR");
    }
}

static void startBle() {
    loadRandomAddress();
    NimBLEDevice::init("BridgeTom");
    ble_gap_event_listener_register(&gapListener, onGapEvent, nullptr);
    NimBLEDevice::setMTU(247);
    NimBLEDevice::setOwnAddr(randomAddr);  // RADIO; NAV uses the public address
    NimBLEDevice::setSecurityAuth(true, false, true);  // bonding, Just Works, LE Secure Connections; only RADIO asks
    server = NimBLEDevice::createServer();
    server->setCallbacks(&serverCallbacks, false);
#if !CONFIG_BT_NIMBLE_EXT_ADV  // with advertising sets NimBLE never restarts them by itself
    server->advertiseOnDisconnect(false);  // loop() schedules advertising
#endif
    NimBLEService* nus = server->createService(NUS_SERVICE);
    nus->createCharacteristic(NUS_RX, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR)->setCallbacks(&rxCallbacks);
    tx = nus->createCharacteristic(NUS_TX, NIMBLE_PROPERTY::NOTIFY);  // CCCD added by NimBLE
    tx->setCallbacks(&txCallbacks);
    server->start();

    setupAdvertising();
    event("ble on, bonds=%d", NimBLEDevice::getNumBonds());
    status();
}

void setup() {
    Serial.begin(115200);
    Serial.printf("\n%s\n", TEST_VERSION);
    otaWindow();
    startBle();
    enableLoopWDT();  // after the OTA window: an upload in handle() would trip it
}

void loop() {
    static String serialLine;
    while (Serial.available()) {
        const char c = Serial.read();
        if (c == '\n' || c == '\r') {
            replyTo = BLE_HS_CONN_HANDLE_NONE;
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
        replyTo = pendingFrom;
        cmdPending = false;
        portEXIT_CRITICAL(&cmdLock);
        command(String(cmd));
        replyTo = BLE_HS_CONN_HANDLE_NONE;
    }

    static uint32_t lastAdv = 0;
    if (millis() - lastAdv >= 20) {
        lastAdv = millis();
        scheduleAdvertising();
    }

    // Diagnostics: mirror new log lines and a heartbeat to every subscribed link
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
        for (Identity& d : ids)
            if (d.conn != BLE_HS_CONN_HANDLE_NONE && d.subscribed) tx->notify((const uint8_t*)out, n, d.conn);
    }
    static uint32_t lastBeat = 0;
    if (millis() - lastBeat >= 10000) {
        lastBeat = millis();
        char out[100];
        const int n = snprintf(out, sizeof out, "$PBLES,up=%lu,adv=%s,starts=%lu,fails=%lu,nav=%d,radio=%d,heapmin=%u\r\n",
                               (unsigned long)(millis() / 1000), advText(),
                               (unsigned long)advStarts, (unsigned long)advFails, ids[NAV].conn != BLE_HS_CONN_HANDLE_NONE,
                               ids[RADIO].conn != BLE_HS_CONN_HANDLE_NONE, (unsigned)(ESP.getMinFreeHeap() / 1024));
        for (Identity& d : ids)
            if (d.conn != BLE_HS_CONN_HANDLE_NONE && d.subscribed) tx->notify((const uint8_t*)out, n, d.conn);
    }

    static uint32_t last = 0;
    if (millis() - last >= 1000) {
        last = millis();
        for (Identity& d : ids) {
            const uint16_t h = d.conn;
            if (h == BLE_HS_CONN_HANDLE_NONE || !d.subscribed) continue;
            char body[32], out[40];
            snprintf(body, sizeof body, "PBLE%c,%lu", d.letter, (unsigned long)(millis() / 1000));
            uint8_t cs = 0;
            for (const char* p = body; *p; p++) cs ^= (uint8_t)*p;
            const int n = snprintf(out, sizeof out, "$%s*%02X\r\n", body, cs);
            if (tx->notify((const uint8_t*)out, n, h)) d.sent++;
        }
    }
    delay(5);
}
