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
#include <driver/uart.h>
#include <esp_wifi.h>
#include <esp_wifi_ap_get_sta_list.h>
#include <lwip/sockets.h>
#include <cerrno>
#include <atomic>

#include "config.h"
#include "weblog.h"  // Project: web log (step 3c); before every module that logs
#include "app_session.h"  // Project (ADR-10): app sessions; before the sketch prototypes that use it

#ifdef BENCH_OPEN  // Project: bench build (bench.h)
#include <esp_ota_ops.h>
static bool otaStarted = false;
#endif
#include "bench.h"  // Project: bench build without OTA password (BENCH_OPEN only)

#include <ArduinoOTA.h>
static_assert(sizeof(OTA_PASSWORD) - 1 >= 8, "OTA_PASSWORD needs at least 8 characters.");  // Project
static_assert(sizeof(HOTSPOT_PASSWORD) - 1 >= 8, "HOTSPOT_PASSWORD needs at least 8 characters (WPA2).");  // Project

// Project: the upstream UDP broadcast (PROTOCOL_UDP) is removed; TCP only.

HardwareSerial Serial_one(1);
HardwareSerial Serial_two(2);
HardwareSerial* COM[NUM_COM] = {&Serial, &Serial_one, &Serial_two};

#include <WiFiClient.h>
WiFiServer server_0(SERIAL0_TCP_PORT);
WiFiServer server_1(SERIAL1_TCP_PORT);

WiFiServer server_2(SERIAL2_TCP_PORT);
WiFiServer* server[NUM_COM] = {&server_0, &server_1, &server_2};
WiFiClient TCPClient[NUM_COM][MAX_NMEA_CLIENTS];

// Planned restart (0.5.18): every task stops accepting and closes the app sockets it owns,
// so the apps see the close and no connection accepted meanwhile survives into the reboot
// (S198). The loop task owns Zander, FLARM and Becker, the status task the voltage port.
static volatile bool appsClosing = false;       // a restart follows: stop accepting, close apps
static volatile bool navAppsClosed = false;     // loop task done
static volatile bool supplyAppsClosed = false;  // status task done
static volatile int navAppsClosedN = 0, supplyAppsClosedN = 0;

// Accept what is pending (hasClient() may hold an accepted socket that end() would leave
// open), close it, stop listening, then send a FIN on every app socket of this server.
static int closeServerApps(WiFiServer& srv, WiFiClient* clients, int count) {
    int closed = 0;
    for (int i = 0; i < 8 && srv.hasClient(); i++) {
        WiFiClient c = srv.accept();
        if (c.fd() >= 0 && shutdown(c.fd(), SHUT_RDWR) == 0) closed++;
        c.stop();
    }
    srv.end();
    for (int i = 0; i < count; i++) {
        const int fd = clients[i].fd();
        if (fd >= 0 && shutdown(fd, SHUT_RDWR) == 0) closed++;
    }
    return closed;
}

// Project (step 4a, 0.5.20): the bridge also dials the app's "TCP port" on each phone. The
// rules (dialler, socket budget, last phone) are in app_session.h (ADR-10): each task has its
// own AppSession for its ports, and what crosses the tasks sits in appSessions. A dialled
// session sits in an ordinary app slot and is closed with the others before a restart.
#define DIAL_TARGETS MAX_NMEA_CLIENTS  // phones per port, within the app limit
static_assert(DIAL_TARGETS == SESSION_TARGETS, "app_session.h: SESSION_TARGETS");
#define DIAL_SUPPLY NUM_COM  // status page index of the voltage port's dial entries
#define DIAL_PORTS (NUM_COM + 1)
static SessionShared appSessions;
static void loopSessionDropPending();  // loop task

// Loop task only.
static void closeNavApps() {
    if (navAppsClosed) return;
    int closed = 0;
    loopSessionDropPending();
    for (int num = 0; num < NUM_COM; num++) closed += closeServerApps(*server[num], TCPClient[num], MAX_NMEA_CLIENTS);
    navAppsClosedN = closed;
    navAppsClosed = true;
}

// Project (0.5.21): one transfer buffer instead of two per port (6 kB). Only the loop task
// uses it, and each use ends (data written to the UART or queued for the apps) before the next.
uint8_t ioBuf[BUFFERSIZE];

uint16_t i1[NUM_COM] = {0, 0, 0};

#include "settings.h"     // Project: stored settings (step 3a)
#define NAV_DETECTION
#include "nav_scan.h"
// Every app connection: TCP keepalive after 5 s idle, three probes 3 s apart, so the
// connection of a phone that left (Wi-Fi off, out of range) is closed after about 14 s
// even on a quiet port. The core turns keepalive on at accept, with lwIP's 2 h default.
static bool appKeepalive(WiFiClient& c) {
    const int idle = 5, interval = 3, probes = 3;
    return c.setSocketOption(IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle)) == 0 &&
           c.setSocketOption(IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof(interval)) == 0 &&
           c.setSocketOption(IPPROTO_TCP, TCP_KEEPCNT, &probes, sizeof(probes)) == 0;
}

// The network of the app sessions (app_session.h): lwIP sockets and the Wi-Fi functions.
struct BridgeNet : SessionNet {
    bool hotspot() override { return WiFi.getMode() & WIFI_AP; }
    bool joined() override { return WiFi.status() == WL_CONNECTED; }
    uint32_t ownIp() override { return (uint32_t)WiFi.localIP(); }
    uint32_t gatewayIp() override { return (uint32_t)WiFi.gatewayIP(); }
    uint32_t hotspotIp() override { return (uint32_t)WiFi.softAPIP(); }
    uint32_t hotspotMask() override { return (uint32_t)NETMASK; }
    uint32_t phoneSetting() override { return settings.phoneIp; }
    int stations(uint32_t* ips, int max) override {
        wifi_sta_list_t stations;
        wifi_sta_mac_ip_list_t addresses;
        addresses.num = 0;
        if (esp_wifi_ap_get_sta_list(&stations) == ESP_OK) esp_wifi_ap_get_sta_list_with_ip(&stations, &addresses);
        int n = 0;
        for (int i = 0; i < addresses.num && n < max; i++) ips[n++] = addresses.sta[i].ip.addr;
        return n;
    }
    int connectStart(uint32_t ip, uint16_t port, int& error) override {
        const int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (fd < 0) {
            error = errno;  // no socket left
            return -1;
        }
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = ip;
        if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 && errno != EINPROGRESS) {
            error = errno;
            close(fd);
            return -1;
        }
        return fd;
    }
    ConnectState connectPoll(int fd, int& error) override {
        fd_set writable, failed;
        FD_ZERO(&writable);
        FD_ZERO(&failed);
        FD_SET(fd, &writable);
        FD_SET(fd, &failed);
        timeval now = {0, 0};
        const int ready = select(fd + 1, nullptr, &writable, &failed, &now);
        if (ready == 0) return ConnectState::Pending;
        int result = 0;
        socklen_t len = sizeof(result);
        if (ready < 0 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &result, &len) != 0 || result != 0) {
            error = result ? result : errno;
            return ConnectState::Failed;
        }
        return ConnectState::Connected;
    }
    void connectClose(int fd) override { close(fd); }
    void log(char level, const char* line) override {
        if (level == 'W') LOGW(LOG_PORTS, "%s", line);
        else LOGI(LOG_PORTS, "%s", line);
    }
};
static BridgeNet bridgeNet;

// A dialled socket, set up as accepted ones: blocking (sends use MSG_DONTWAIT), no delay and
// keepalive. False: the caller closes it.
static bool dialledSetup(int fd, WiFiClient& session) {
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) & ~O_NONBLOCK);
    session.setNoDelay(true);
    return appKeepalive(session);
}

static void lastPhonePersistTick();  // status task

using DialStatus = SessionRow;  // address, attempts, state

static DialStatus dialStatus[DIAL_PORTS][DIAL_TARGETS];
static portMUX_TYPE dialStatusLock = portMUX_INITIALIZER_UNLOCKED;

// Each task publishes only the ports it owns, from status index first on. The lock protects
// the copy and is released before the status task formats JSON or writes to the network.
static void publishDialStatus(const AppSession& session, int first, int count) {
    static uint32_t publishedAt[DIAL_PORTS];
    const uint32_t now = millis();
    if (now - publishedAt[first] < 100) return;
    publishedAt[first] = now;

    for (int p = 0; p < count; ++p) {
        DialStatus snapshot[DIAL_TARGETS];
        session.rows(p, snapshot);
        portENTER_CRITICAL(&dialStatusLock);
        memcpy(dialStatus[first + p], snapshot, sizeof(snapshot));
        portEXIT_CRITICAL(&dialStatusLock);
    }
}

static void dialJson(String& out, int p) {
    DialStatus snapshot[DIAL_TARGETS];
    portENTER_CRITICAL(&dialStatusLock);
    memcpy(snapshot, dialStatus[p], sizeof(snapshot));
    portEXIT_CRITICAL(&dialStatusLock);

    out += ",\"dial\":[";
    bool first = true;
    for (const DialStatus& t : snapshot) {
        if (!t.ip) continue;
        char b[96];
        snprintf(b, sizeof(b), "%s{\"ip\":\"%s\",\"state\":\"%s\",\"attempts\":%lu}", first ? "" : ",",
                 IPAddress(t.ip).toString().c_str(), t.state, (unsigned long)t.attempts);
        out += b;
        first = false;
    }
    out += "]";
}

#include "status_page.h"  // Project: status page and counters (step 3)

// The Wi-Fi event task only marks a departed owner. The bridge loop owns sockets.
static portMUX_TYPE radioStationLock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t radioStationMac[6];
static bool radioStationTracked = false;
static bool radioStationLeft = false;

static void radioStationDisconnected(WiFiEvent_t, WiFiEventInfo_t info) {
    portENTER_CRITICAL(&radioStationLock);
    if (radioStationTracked && memcmp(radioStationMac, info.wifi_ap_stadisconnected.mac, sizeof(radioStationMac)) == 0)
        radioStationLeft = true;
    portEXIT_CRITICAL(&radioStationLock);
}

#include "app_queue.h"  // Project (step 5, module since 0.5.34): per-app queue and its rules (ADR-09)
// 0.5.15: a queue is taken from the heap only while its app is connected (a phone uses
// four, about 8 kB), not for all twelve slots (24 kB). The heap ran out under load (S186).
static AppQueue* appQueues[NUM_COM][MAX_NMEA_CLIENTS];

// Gives a newly accepted app an empty queue. False when the heap has no room for one.
static bool openAppQueue(int num, int cln) {
    if (!appQueues[num][cln]) appQueues[num][cln] = static_cast<AppQueue*>(malloc(sizeof(AppQueue)));
    if (!appQueues[num][cln]) return false;
    appQueues[num][cln]->reset(millis());
    return true;
}

static void freeAppQueue(int num, int cln) {
    free(appQueues[num][cln]);
    appQueues[num][cln] = nullptr;
}

// Below this much free heap, apps that took no data for APP_GUARD_IDLE_MS get nothing
// more sent until it recovers: their data waits in (and is skipped from) the fixed queue
// instead of filling network buffers that Wi-Fi joins, the web pages and the saved log need.
#define APP_MEMORY_GUARD (16 * 1024)
#define APP_GUARD_IDLE_MS 1000

// Adds data to the app's queue (Becker: plain cut). Returns the number of bytes that did not fit.
static size_t queueForApp(int num, int cln, const uint8_t* data, size_t size) {
    AppQueue* q = appQueues[num][cln];
    return q ? q->push(data, size, millis()) : size;
}

// Zander and FLARM: an app that falls behind skips whole lines (AppQueue::pushNav).
// Returns the number of bytes dropped.
static size_t queueNavForApp(int num, int cln, const uint8_t* data, size_t size) {
    AppQueue* q = appQueues[num][cln];
    return q ? q->pushNav(data, size, millis()) : size;
}

// Sends as much of the queue as the app's socket takes now. False when the connection
// is lost; errorOut then holds the reason.
static bool flushAppQueue(WiFiClient& client, int num, int cln, int& errorOut, bool memoryLow = false) {
    AppQueue* q = appQueues[num][cln];
    if (!q || q->len == 0) return true;
    if (memoryLow && q->idle(millis(), APP_GUARD_IDLE_MS)) return true;  // lagging app: wait for memory
    const int fd = client.fd();
    if (fd < 0) {
        errorOut = 0;
        return false;
    }
    const int sent = send(fd, q->data, q->len, MSG_DONTWAIT);
    if (sent > 0) {
        q->consume(sent, millis());
        return true;
    }
    errorOut = errno;
    return sent == 0 || errorOut == EAGAIN || errorOut == EWOULDBLOCK || errorOut == EINTR || errorOut == ENOMEM;
}

// Zander and FLARM: an app that falls behind skips the data that does not fit its queue,
// so the other apps and ports keep their data and its connection stays open. It is
// closed only after it took no data at all for APP_STALL_CLOSE_MS, as a dead connection.
static void serviceNavApps(int num) {
    const size_t heapFree = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    const bool memoryLow = heapFree < APP_MEMORY_GUARD;
    if (memoryLow) {  // one line per minute at most
        static uint32_t lowAt = 0;
        if (lowAt == 0 || (int32_t)(millis() - lowAt) >= 60000) {  // signed: lowAt may be 1 ms ahead (| 1u)
            LOGW(LOG_SYSTEM, "Memory low (%u kB free): apps that are behind get no new data until it recovers",
                 (unsigned)(heapFree / 1024));
            lowAt = millis() | 1u;
        }
    }
    for (int cln = 0; cln < MAX_NMEA_CLIENTS; cln++) {
        WiFiClient& client = TCPClient[num][cln];
        if (!client) {
            if (appQueues[num][cln]) freeAppQueue(num, cln);  // the core closed it: give the memory back
            continue;
        }
        if (!appQueues[num][cln]) continue;
        int error = 0;
        if (!flushAppQueue(client, num, cln, error, memoryLow)) {
            LOGI(LOG_PORTS, "%s: app %s connection lost (error %d), closed", kPortName[num],
                 client.remoteIP().toString().c_str(), error);
            client.stop();
            freeAppQueue(num, cln);
        } else if (appQueues[num][cln]->stalled(millis(), APP_STALL_CLOSE_MS)) {
            LOGW(LOG_PORTS, "%s: app %s took no data for %lu s, closed", kPortName[num],
                 client.remoteIP().toString().c_str(), (unsigned long)(APP_STALL_CLOSE_MS / 1000));
            client.stop();
            freeAppQueue(num, cln);
        }
    }
}

// Project (step 4a, 0.5.20/0.5.21): the bridge also dials the app; the rules are in
// app_session.h (ADR-10). Zander, FLARM and Becker are dialled from the loop task, the voltage
// port from the status task (each task owns its sockets). Becker: dialled only while no app
// owns the radio. Below: the loop task's port adapters and session.
static void closeRadioOwner(WiFiClient& owner);
static bool radioOwnerReady();
static bool adoptRadioOwner(WiFiClient& candidate);

static int freeAppSlot(int num) {
    for (int i = 0; i < MAX_NMEA_CLIENTS; i++)
        if (!TCPClient[num][i]) return i;  // connected() also drops a slot the core found closed
    return -1;
}

// Zander and FLARM: app slots with their queues.
struct NavSessionPort : SessionPort {
    const int num;
    explicit NavSessionPort(int n) : num(n) {}
    const char* name() override { return kPortName[num]; }
    uint16_t tcpPort() override { return settings.port[num].tcpPort; }
    int slots() override { return MAX_NMEA_CLIENTS; }
    int freeSlot() override { return freeAppSlot(num); }
    bool open(int slot) override { return TCPClient[num][slot].fd() >= 0; }
    SessionApp app(int slot) override {
        WiFiClient& c = TCPClient[num][slot];
        if (!c.connected()) return SessionApp::Reset;
        uint8_t byte;
        if (c.available() == 0 && recv(c.fd(), &byte, 1, MSG_DONTWAIT | MSG_PEEK) == 0) return SessionApp::Closed;
        return SessionApp::Alive;
    }
    bool takeOver(int slot, int fd) override {
        WiFiClient session(fd);  // owns the socket from here
        if (!dialledSetup(fd, session) || !openAppQueue(num, slot)) {
            session.stop();
            return false;
        }
        TCPClient[num][slot] = session;
        return true;
    }
    void end(int slot) override {
        TCPClient[num][slot].stop();
        freeAppQueue(num, slot);
    }
};

// Becker: one owner (ADR-01). Its own code sees a close by the app (serviceRadioPort).
struct RadioSessionPort : SessionPort {
    const char* name() override { return kPortName[RADIO_COM]; }
    uint16_t tcpPort() override { return settings.port[RADIO_COM].tcpPort; }
    int slots() override { return MAX_NMEA_CLIENTS; }
    int freeSlot() override { return radioOwnerReady() ? 0 : -1; }
    bool open(int slot) override { return TCPClient[RADIO_COM][slot].fd() >= 0; }
    bool takeOver(int slot, int fd) override {
        (void)slot;
        WiFiClient session(fd);  // owns the socket from here
        if (!dialledSetup(fd, session) || !adoptRadioOwner(session)) {
            session.stop();
            return false;
        }
        return true;
    }
    void end(int slot) override {
        (void)slot;
        closeRadioOwner(TCPClient[RADIO_COM][0]);
    }
};

static_assert(NUM_COM == 3 && RADIO_COM == 2, "loop task session ports: Zander, FLARM, Becker");
static NavSessionPort zanderSessionPort(0), flarmSessionPort(1);
static RadioSessionPort radioSessionPort;
static SessionPort* const loopSessionPorts[NUM_COM] = {&zanderSessionPort, &flarmSessionPort, &radioSessionPort};
static AppSession loopSession(appSessions, 0, bridgeNet, loopSessionPorts, NUM_COM);  // loop task only
static void loopSessionDropPending() { loopSession.dropPending(); }

// Network mode dials the configured address, the latest accepted instrument client,
// or the gateway (app_session.h). The loop task learns the address and the status task saves it.
#define DIAL_NVS "bridge-dial"
#define DIAL_NVS_LAST "last"
static constexpr uint32_t PHONE_SAVE_INTERVAL_MS = 5000;
static uint32_t savedPhoneIp = 0;  // status task after setup

static void lastPhoneLoad() {
    nvs_handle_t nvs;
    if (nvs_open(DIAL_NVS, NVS_READONLY, &nvs) != ESP_OK) return;  // never saved yet
    uint32_t ip = 0;
    if (nvs_get_u32(nvs, DIAL_NVS_LAST, &ip) == ESP_OK && validIp(ip)) {
        savedPhoneIp = ip;
        appSessions.lastPhone.store(ip);
    }
    nvs_close(nvs);
}

static void lastPhonePersistTick() {
    const uint32_t ip = appSessions.lastPhone.load();
    if (!ip || ip == savedPhoneIp) return;

    // Coalesce rapid changes and pace retries after a flash error.
    static uint32_t attemptedAt = 0u - PHONE_SAVE_INTERVAL_MS;
    const uint32_t now = millis();
    if (now - attemptedAt < PHONE_SAVE_INTERVAL_MS) return;
    attemptedAt = now;

    nvs_handle_t nvs;
    esp_err_t result = nvs_open(DIAL_NVS, NVS_READWRITE, &nvs);
    if (result == ESP_OK) {
        result = nvs_set_u32(nvs, DIAL_NVS_LAST, ip);
        if (result == ESP_OK) result = nvs_commit(nvs);
        nvs_close(nvs);
    }
    // A failed commit leaves the stored value uncertain until a write succeeds.
    savedPhoneIp = result == ESP_OK ? ip : 0;
    if (result != ESP_OK) LOGW(LOG_PORTS, "Could not save the phone address (0x%x)", unsigned(result));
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

static void closeRadioOwner(WiFiClient& owner) {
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

static bool radioOwnerReady() {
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

static bool adoptRadioOwner(WiFiClient& candidate) {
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

static void serviceRadioPort() {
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
            closeAppsBeforeRestart(true);  // loop task; apps reconnect to the new firmware by themselves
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
        closeAppsBeforeRestart(true);
        ESP.restart();
#endif
    }

    void loop() {
        if (appsClosing) {  // a planned restart from the status task: no more accepts or forwarding
            closeNavApps();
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
                navScan.tick(num);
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
                    for (byte cln = 0; cln < MAX_NMEA_CLIENTS; cln++) {
                        if (TCPClient[num][cln])
                            if (queueNavForApp(num, cln, ioBuf, readCount) > 0) STAT(num, shortWrites, 1);  // Project (step 5): skipped
                    }
                }
            }
        }
    }
