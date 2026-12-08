// Project (ADR-12): the app ports and their dial status. The UART objects, the app servers and
// sockets, the per-app queues, the app sessions of the loop task (app_session.h, ADR-10) and the
// dial status of the status page. Interface in app_ports.h.

#include "app_ports.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <esp_wifi.h>
#include <esp_wifi_ap_get_sta_list.h>
#include <lwip/sockets.h>
#include <nvs.h>
#include <cerrno>

#include "app_queue.h"  // Project (step 5, module since 0.5.34): per-app queue and its rules (ADR-09)
#include "config.h"
#include "radio_port.h"
#include "settings.h"
#include "status_page.h"
#include "weblog.h"

// Project: the upstream UDP broadcast (PROTOCOL_UDP) is removed; TCP only.

HardwareSerial Serial_one(1);
HardwareSerial Serial_two(2);
HardwareSerial* COM[NUM_COM] = {&Serial, &Serial_one, &Serial_two};

static WiFiServer server_0(SERIAL0_TCP_PORT);
static WiFiServer server_1(SERIAL1_TCP_PORT);

static WiFiServer server_2(SERIAL2_TCP_PORT);
WiFiServer* server[NUM_COM] = {&server_0, &server_1, &server_2};
WiFiClient TCPClient[NUM_COM][MAX_NMEA_CLIENTS];

// Planned restart (0.5.18; module since 0.5.36, planned_restart.h): every task stops accepting
// and closes the app sockets it owns. The loop task owns Zander, FLARM and Becker, the status
// task the voltage port. The handshake object is in settings_page.h.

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
SessionShared appSessions;  // declared in app_ports.h, with DIAL_TARGETS, DIAL_SUPPLY and DIAL_PORTS
static void loopSessionDropPending();  // loop task

// The loop task's part of a planned restart (planned_restart.h calls it once).
static int closeNavApps() {
    int closed = 0;
    loopSessionDropPending();
    for (int num = 0; num < NUM_COM; num++) closed += closeServerApps(*server[num], TCPClient[num], MAX_NMEA_CLIENTS);
    return closed;
}
int NavRestartSide::closeApps() { return closeNavApps(); }
NavRestartSide navRestartSide;

// Project (0.5.21): one transfer buffer instead of two per port (6 kB). Only the loop task
// uses it, and each use ends (data written to the UART or queued for the apps) before the next.
uint8_t ioBuf[BUFFERSIZE];

// Every app connection: TCP keepalive after 5 s idle, three probes 3 s apart, so the
// connection of a phone that left (Wi-Fi off, out of range) is closed after about 14 s
// even on a quiet port. The core turns keepalive on at accept only, with lwIP's 2 h default;
// 0.5.40: a dialled socket had the timing but keepalive off, so it is switched on here (S302).
bool appKeepalive(WiFiClient& c) {
    const int on = 1, idle = 5, interval = 3, probes = 3;
    return c.setSocketOption(SOL_SOCKET, SO_KEEPALIVE, &on, sizeof(on)) == 0 &&
           c.setSocketOption(IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle)) == 0 &&
           c.setSocketOption(IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof(interval)) == 0 &&
           c.setSocketOption(IPPROTO_TCP, TCP_KEEPCNT, &probes, sizeof(probes)) == 0;
}

// The network of the app sessions (app_session.h): lwIP sockets and the Wi-Fi functions.
bool BridgeNet::hotspot() { return WiFi.getMode() & WIFI_AP; }
bool BridgeNet::joined() { return WiFi.status() == WL_CONNECTED; }
uint32_t BridgeNet::ownIp() { return (uint32_t)WiFi.localIP(); }
uint32_t BridgeNet::gatewayIp() { return (uint32_t)WiFi.gatewayIP(); }
uint32_t BridgeNet::hotspotIp() { return (uint32_t)WiFi.softAPIP(); }
uint32_t BridgeNet::hotspotMask() { return (uint32_t)NETMASK; }
uint32_t BridgeNet::phoneSetting() { return settings.phoneIp; }
int BridgeNet::stations(uint32_t* ips, int max) {
    wifi_sta_list_t stations;
    wifi_sta_mac_ip_list_t addresses;
    addresses.num = 0;
    if (esp_wifi_ap_get_sta_list(&stations) == ESP_OK) esp_wifi_ap_get_sta_list_with_ip(&stations, &addresses);
    int n = 0;
    for (int i = 0; i < addresses.num && n < max; i++) ips[n++] = addresses.sta[i].ip.addr;
    return n;
}
int BridgeNet::connectStart(uint32_t ip, uint16_t port, int& error) {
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
ConnectState BridgeNet::connectPoll(int fd, int& error) {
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
void BridgeNet::connectClose(int fd) { close(fd); }
void BridgeNet::log(char level, const char* line) {
    if (level == 'W') LOGW(LOG_PORTS, "%s", line);
    else LOGI(LOG_PORTS, "%s", line);
}
BridgeNet bridgeNet;

// A dialled socket, set up as accepted ones: blocking (sends use MSG_DONTWAIT), no delay and
// keepalive. False: the caller closes it.
bool dialledSetup(int fd, WiFiClient& session) {
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) & ~O_NONBLOCK);
    session.setNoDelay(true);
    return appKeepalive(session);
}

using DialStatus = SessionRow;  // address, attempts, state

static DialStatus dialStatus[DIAL_PORTS][DIAL_TARGETS];
static portMUX_TYPE dialStatusLock = portMUX_INITIALIZER_UNLOCKED;

// Each task publishes only the ports it owns, from status index first on. The lock protects
// the copy and is released before the status task formats JSON or writes to the network.
void publishDialStatus(const AppSession& session, int first, int count) {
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

void dialJson(String& out, int p) {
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

// 0.5.15: a queue is taken from the heap only while its app is connected (a phone uses
// four, about 8 kB), not for all twelve slots (24 kB). The heap ran out under load (S186).
AppQueue* appQueues[NUM_COM][MAX_NMEA_CLIENTS];

// Gives a newly accepted app an empty queue. False when the heap has no room for one.
bool openAppQueue(int num, int cln) {
    if (!appQueues[num][cln]) appQueues[num][cln] = static_cast<AppQueue*>(malloc(sizeof(AppQueue)));
    if (!appQueues[num][cln]) return false;
    appQueues[num][cln]->reset(millis());
    return true;
}

void freeAppQueue(int num, int cln) {
    free(appQueues[num][cln]);
    appQueues[num][cln] = nullptr;
}

// Below this much free heap, apps that took no data for APP_GUARD_IDLE_MS get nothing
// more sent until it recovers: their data waits in (and is skipped from) the fixed queue
// instead of filling network buffers that Wi-Fi joins, the web pages and the saved log need.
#define APP_MEMORY_GUARD (16 * 1024)
#define APP_GUARD_IDLE_MS 1000

// Sends as much of the queue as the app's socket takes now. False when the connection
// is lost; errorOut then holds the reason.
bool flushAppQueue(WiFiClient& client, int num, int cln, int& errorOut, bool memoryLow) {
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
void serviceNavApps(int num) {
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
AppSession loopSession(appSessions, 0, bridgeNet, loopSessionPorts, NUM_COM);  // loop task only
static void loopSessionDropPending() { loopSession.dropPending(); }

// Network mode dials the configured address, the latest accepted instrument client,
// or the gateway (app_session.h). The loop task learns the address and the status task saves it.
#define DIAL_NVS "bridge-dial"
#define DIAL_NVS_LAST "last"
static constexpr uint32_t PHONE_SAVE_INTERVAL_MS = 5000;
static uint32_t savedPhoneIp = 0;  // status task after setup

void lastPhoneLoad() {
    nvs_handle_t nvs;
    if (nvs_open(DIAL_NVS, NVS_READONLY, &nvs) != ESP_OK) return;  // never saved yet
    uint32_t ip = 0;
    if (nvs_get_u32(nvs, DIAL_NVS_LAST, &ip) == ESP_OK && validIp(ip)) {
        savedPhoneIp = ip;
        appSessions.lastPhone.store(ip);
    }
    nvs_close(nvs);
}

void lastPhonePersistTick() {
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

