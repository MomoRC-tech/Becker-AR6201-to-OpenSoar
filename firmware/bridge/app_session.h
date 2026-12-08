/*********************************************************************************
 * app_session.h: app sessions (Project; module since 0.5.35, ADR-10)
 *
 * Everything about getting apps connected to ports: the dialler (the bridge also
 * dials the app's "TCP port" on each phone, step 4a), the network-mode target and
 * the last phone seen, the socket budget, the refusal log pacing, session end
 * reasons, the supply port's stall close and the dial status rows.
 *
 * No sockets, Wi-Fi calls, globals or millis() in here: the outside world comes in
 * through a network adapter (SessionNet) and one port adapter per port
 * (SessionPort); the caller passes the time. Each task has its own AppSession for
 * the ports it owns (loop task: Zander, FLARM, Becker; status task: supply voltage);
 * what crosses the tasks sits in one SessionShared, as atomics.
 * Host test: tools/host_app_session/app_session_test.cpp.
*********************************************************************************/

#pragma once

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <atomic>

// OpenSoar's "TCP port" entry listens on the phone and takes each new connection in place of
// the old one, so a session left stale by a bridge power cut or a hotspot rejoin is replaced as
// soon as the bridge dials again (S204, S206). With mobile data on, connections the phone opens
// go out over mobile data; connections from the bridge reach it over Wi-Fi (S207, S209).
#define DIAL_RETRY_MS 3000    // one attempt per phone and port every 3 s, never given up
#define DIAL_TIMEOUT_MS 1000  // a connect without an answer is dropped after this (a phone on the hotspot answers in ms)
#define DIAL_LIST_MS 1000     // hotspot station list (network mode: the target) read once a second
// A station that never answers (no SYN-ACK and no reset, e.g. a laptop firewall) holds the
// one connect slot most of the time and delays the dials to the phones: after
// DIAL_SILENT_LIMIT silent attempts in a row it is tried every DIAL_SILENT_RETRY_MS only
// (S211 follow-up; owner decision).
#define DIAL_SILENT_LIMIT 3
#define DIAL_SILENT_RETRY_MS 30000

// 0.5.21: socket budget. lwIP has 16 sockets in all (fixed in the core libraries): 5 listening
// ports, OTA, the web connection, the network self-check, one dial attempt and one socket to
// refuse a surplus connection leave 6 for apps. With 13 app connections (the port limits) the
// web server and the self-check found no socket and the self-check restarted the bridge.
// Dialed sessions count; the one connect in progress has its own reserve. Owner decision (0.5.22).
#define APP_SOCKET_BUDGET 6
#define SESSION_REFUSED_LOG_MS 30000  // a surplus connection: one log line per 30 s at most

static constexpr int SESSION_PORTS = 3;    // ports of one session object at most
static constexpr int SESSION_TARGETS = 4;  // phones per port (app_ports.h: MAX_NMEA_CLIENTS)
static constexpr int SESSION_TASKS = 2;    // loop task, status task
static constexpr int SESSION_STATIONS = 16;

enum class SessionApp : uint8_t { Alive, Reset, Closed };      // an open session, as the app left it
enum class ConnectState : uint8_t { Pending, Connected, Failed };

// The network: lwIP sockets and the Wi-Fi functions on the bridge, scripted in the host test.
// Addresses as in ip4_addr (network order).
struct SessionNet {
    virtual bool hotspot() = 0;          // hotspot mode (else network mode)
    virtual bool joined() = 0;           // network mode: connected to the network
    virtual uint32_t ownIp() = 0;
    virtual uint32_t gatewayIp() = 0;
    virtual uint32_t hotspotIp() = 0;
    virtual uint32_t hotspotMask() = 0;
    virtual uint32_t phoneSetting() = 0;  // phone address from the settings page, 0 = none
    // Hotspot stations and their addresses (0 = none yet); 0 entries if the list cannot be read.
    virtual int stations(uint32_t* ips, int max) = 0;
    // Starts a non-blocking connect: a handle, or -1 with error set (nothing left open).
    virtual int connectStart(uint32_t ip, uint16_t port, int& error) = 0;
    virtual ConnectState connectPoll(int handle, int& error) = 0;  // never waits
    virtual void connectClose(int handle) = 0;
    virtual void log(char level, const char* line) = 0;  // 'I' or 'W'
    virtual ~SessionNet() {}
};

// One port with its app slots: Zander, FLARM, Becker radio or supply voltage.
struct SessionPort {
    virtual const char* name() = 0;
    virtual uint16_t tcpPort() = 0;
    virtual int slots() = 0;
    virtual int freeSlot() = 0;        // -1 = full (Becker: the radio is owned or not ready)
    virtual bool open(int slot) = 0;   // the slot holds a socket
    // How the app left an open session. Ports whose own code sees a close by the app say Alive.
    virtual SessionApp app(int slot) { (void)slot; return SessionApp::Alive; }
    // Takes a connected socket into the slot (socket setup included). False: refused (no
    // memory, the radio got an owner); the socket is closed then.
    virtual bool takeOver(int slot, int handle) = 0;
    virtual void end(int slot) = 0;    // closes the session without a log line
    virtual const char* endLine() { return "%s: dialed app %s closed: %s"; }  // name, address, reason
    virtual uint32_t remoteIp(int slot) { (void)slot; return 0; }
    // When the app last took data, for ports whose stall the session closes (supply voltage).
    virtual bool progressAt(int slot, uint32_t& at) { (void)slot; (void)at; return false; }
    virtual ~SessionPort() {}
};

// What crosses the tasks.
struct SessionShared {
    std::atomic<int> sockets[SESSION_TASKS]{};  // open app sessions per task
    std::atomic<int> connecting{0};             // 0.5.22: one connect in progress across both tasks
    std::atomic<uint32_t> netTarget{0};         // network mode: the address dialled; 0 = none
    std::atomic<uint8_t> netSource{0};          // 0 settings page, 1 last phone seen, 2 gateway
    std::atomic<uint32_t> lastPhone{0};         // loop task writes, status task saves it
    std::atomic<uint32_t> refusedAt{0};
    std::atomic<uint32_t> refusedMore{0};
};

struct SessionRow {
    uint32_t ip;  // 0 = entry unused
    uint32_t attempts;
    const char* state;
};

// Same rule as validIp() in settings.h.
static inline bool sessionValidIp(uint32_t ip) {
    const uint8_t a = ip & 0xff, d = ip >> 24;
    return a >= 1 && a <= 223 && a != 127 && d >= 1 && d <= 254;
}

class AppSession {
  public:
    AppSession(SessionShared& shared, int task, SessionNet& net, SessionPort* const* ports, int count)
        : shared_(shared), task_(task), net_(net), count_(count) {
        for (int p = 0; p < SESSION_PORTS; p++) {
            ports_[p] = p < count ? ports[p] : nullptr;
            for (SessionTarget& t : targets_[p]) t = {0, -1, -1, 0, 0, 0, ERR_NONE};
        }
    }

    // Counts this task's open sessions and checks the budget across both tasks.
    bool budgetFree() {
        countSockets();
        int n = 0;
        for (const std::atomic<int>& s : shared_.sockets) n += s.load();
        return n < APP_SOCKET_BUDGET;
    }

    // An accepted connection over the budget: the caller closes it. One line per 30 s at most.
    void refused(int port, uint32_t ip, uint32_t now) {
        const uint32_t at = shared_.refusedAt.load();
        if (at == 0 || (int32_t)(now - at) >= SESSION_REFUSED_LOG_MS) {
            char a[16];
            logf('W', "%s: app %s refused, %d app connections in use (limit; %lu more since the last line)",
                 ports_[port]->name(), ipText(ip, a), APP_SOCKET_BUDGET, (unsigned long)shared_.refusedMore.load());
            shared_.refusedAt.store(now | 1u);
            shared_.refusedMore.store(0);
        } else {
            shared_.refusedMore.fetch_add(1);
        }
    }

    // An accepted app took the slot: a dialled session there is gone, its next attempt in 3 s.
    void slotTaken(int port, int slot, uint32_t now) {
        for (SessionTarget& t : targets_[port]) {
            if (!t.ip || t.slot != slot) continue;
            t.slot = -1;
            t.attemptAt = now;
        }
    }

    // Network mode: an accepted instrument app is the phone to dial next time.
    void rememberPhone(uint32_t ip) {
        if (net_.phoneSetting() || net_.hotspot() || !net_.joined()) return;
        if (ip == shared_.lastPhone.load() || ip == net_.ownIp() || !sessionValidIp(ip)) return;
        shared_.lastPhone.store(ip);
    }

    // Loop task, network mode: the configured address, the last phone seen or the gateway.
    void netTargetTick(uint32_t now) {
        if (net_.hotspot() || (netAt_ && now - netAt_ < DIAL_LIST_MS)) return;
        netAt_ = now;
        if (!net_.joined()) {
            shared_.netTarget.store(0);
            return;
        }
        const uint32_t own = net_.ownIp(), learned = shared_.lastPhone.load();
        const char* source = "the settings page";
        uint8_t from = 0;
        uint32_t target = net_.phoneSetting();
        if (!target && learned) target = learned, source = "the last phone seen", from = 1;
        if (!target) target = net_.gatewayIp(), source = "the gateway", from = 2;
        shared_.netSource.store(from);
        if (target == own || !sessionValidIp(target)) target = 0;
        if (target == shared_.netTarget.load()) return;
        char a[16];
        if (target) logf('I', "Network mode: dialing the app at %s (%s)", ipText(target, a), source);
        shared_.netTarget.store(target);
    }

    // Keeps one dialled session per phone on the hotspot (network mode: per target) for this
    // task's ports.
    void tick(uint32_t now) {
        countSockets();
        const bool hotspot = net_.hotspot();
        if (!hotspot) {  // network mode: entry 0 follows the target
            const uint32_t target = shared_.netTarget.load();
            for (int p = 0; p < count_; p++) {
                SessionTarget& t = targets_[p][0];
                if (t.ip == target) continue;
                if (t.ip) {
                    dropPending(p, 0);
                    endSession(p, 0, target ? "the phone address changed" : "the network connection was lost");
                }
                t = {target, -1, -1, now - DIAL_RETRY_MS, 0, 0, ERR_NONE};  // dial at once
            }
        }
        if (hotspot && (listAt_ == 0 || now - listAt_ >= DIAL_LIST_MS)) {
            listAt_ = now | 1u;
            uint32_t ips[SESSION_STATIONS];
            int n = net_.stations(ips, SESSION_STATIONS);
            if (n < 0) n = 0;
            const uint32_t mask = net_.hotspotMask(), subnet = net_.hotspotIp() & mask;
            for (int p = 0; p < count_; p++) {
                for (int k = 0; k < SESSION_TARGETS; k++) {  // phones that left: end their session
                    SessionTarget& t = targets_[p][k];
                    if (!t.ip) continue;
                    bool present = false;
                    for (int i = 0; i < n; i++) present |= ips[i] == t.ip;
                    if (present) continue;
                    dropPending(p, k);
                    endSession(p, k, "the phone left the hotspot");
                    t.ip = 0;
                }
                for (int i = 0; i < n; i++) {  // new phones (no address yet: next time)
                    // 0.5.26: a station that joined before the address change keeps its old lease in
                    // the list for the boot; it rejoins with a hotspot address (S211, S220)
                    if (!ips[i] || (ips[i] & mask) != subnet) continue;
                    int freeK = -1, known = -1;
                    for (int k = 0; k < SESSION_TARGETS; k++) {
                        if (targets_[p][k].ip == ips[i]) known = k;
                        else if (!targets_[p][k].ip && freeK < 0) freeK = k;
                    }
                    if (known >= 0 || freeK < 0) continue;
                    targets_[p][freeK] = {ips[i], -1, -1, now - DIAL_RETRY_MS, 0, 0, ERR_NONE};  // dial at once
                }
            }
        }
        for (int p = 0; p < count_; p++) {
            for (int k = 0; k < SESSION_TARGETS; k++) {
                SessionTarget& t = targets_[p][k];
                if (!t.ip) continue;
                if (t.conn >= 0) {
                    dialCheck(p, k, now);
                    continue;
                }
                if (t.slot >= 0) {
                    if (!ports_[p]->open(t.slot)) {  // closed elsewhere (send error, stall, keepalive, app left)
                        t.slot = -1;
                        t.attemptAt = now;  // next attempt in DIAL_RETRY_MS
                        continue;
                    }
                    // 0.5.26: after a reset by the app the core's connected() turns false but keeps
                    // the socket, so the session was never redialled (S223). Core 3.3.12 connected()
                    // keeps a socket with a FIN: the app closed or replaced it.
                    const SessionApp app = ports_[p]->app(t.slot);
                    if (app != SessionApp::Alive) {
                        endSession(p, k, app == SessionApp::Reset ? "the app reset it" : "the app closed it");
                        t.attemptAt = now;
                    }
                    continue;
                }
                if (now - t.attemptAt >= (t.silent >= DIAL_SILENT_LIMIT ? DIAL_SILENT_RETRY_MS : DIAL_RETRY_MS))
                    dialStart(p, k, now);
            }
        }
    }

    // Supply voltage, after each send: closes an app that took no data for limitMs.
    bool stallCheck(int port, int slot, uint32_t now, uint32_t limitMs) {
        SessionPort& sp = *ports_[port];
        uint32_t at;
        if (!sp.open(slot) || !sp.progressAt(slot, at) || now - at < limitMs) return false;
        char a[16];
        logf('I', sp.endLine(), sp.name(), ipText(sp.remoteIp(slot), a), "took no data for a minute, closed");
        sp.end(slot);
        return true;
    }

    // Planned restart: abandon the connects in progress (no session exists for them yet).
    void dropPending() {
        for (int p = 0; p < count_; p++)
            for (int k = 0; k < SESSION_TARGETS; k++)
                if (targets_[p][k].ip) dropPending(p, k);
    }

    // Dial status for the status page.
    void rows(int port, SessionRow out[SESSION_TARGETS]) const {
        for (int k = 0; k < SESSION_TARGETS; k++) {
            const SessionTarget& t = targets_[port][k];
            const char* state = t.slot >= 0               ? "connected"
                                : t.conn >= 0             ? "connecting"
                                : t.failures == 0         ? "waiting"
                                : t.lastError == ERR_REFUSED ? "refused"
                                : t.lastError == ERR_SILENT  ? "no answer"
                                                             : "error";
            out[k] = {t.ip, t.failures, state};
        }
    }

  private:
    enum : uint8_t { ERR_NONE, ERR_REFUSED, ERR_SILENT, ERR_OTHER };
    struct SessionTarget {
        uint32_t ip;         // phone address; 0 = entry unused
        int conn;            // connect in progress, -1 = none
        int8_t slot;         // app slot of the dialled session, -1 = none
        uint32_t attemptAt;  // start of the last attempt
        uint32_t failures;   // attempts without a session since the last one
        uint8_t silent;      // attempts in a row without any answer (no SYN-ACK, no reset)
        uint8_t lastError;   // why the last attempt failed, for the status page
    };

    SessionShared& shared_;
    const int task_;
    SessionNet& net_;
    SessionPort* ports_[SESSION_PORTS];
    const int count_;
    SessionTarget targets_[SESSION_PORTS][SESSION_TARGETS];
    uint32_t listAt_ = 0, netAt_ = 0;

    static const char* ipText(uint32_t ip, char* out) {
        snprintf(out, 16, "%u.%u.%u.%u", (unsigned)(ip & 0xff), (unsigned)((ip >> 8) & 0xff),
                 (unsigned)((ip >> 16) & 0xff), (unsigned)(ip >> 24));
        return out;
    }

    void logf(char level, const char* format, ...) {
        char line[160];
        va_list args;
        va_start(args, format);
        vsnprintf(line, sizeof(line), format, args);
        va_end(args);
        net_.log(level, line);
    }

    void countSockets() {
        int n = 0;
        for (int p = 0; p < count_; p++)
            for (int s = 0; s < ports_[p]->slots(); s++) n += ports_[p]->open(s);
        shared_.sockets[task_].store(n);
    }

    void dropPending(int p, int k) {
        SessionTarget& t = targets_[p][k];
        if (t.conn < 0) return;
        net_.connectClose(t.conn);
        t.conn = -1;
        shared_.connecting.store(0);
    }

    void endSession(int p, int k, const char* why) {
        SessionTarget& t = targets_[p][k];
        if (t.slot >= 0 && ports_[p]->open(t.slot)) {
            char a[16];
            logf('I', ports_[p]->endLine(), ports_[p]->name(), ipText(t.ip, a), why);
            ports_[p]->end(t.slot);
        }
        t.slot = -1;
    }

    void dialFailed(int p, int k, int error) {
        SessionTarget& t = targets_[p][k];
        dropPending(p, k);
        const bool refused = error == ECONNREFUSED || error == ECONNRESET;
        t.lastError = refused ? ERR_REFUSED : error == ETIMEDOUT ? ERR_SILENT : ERR_OTHER;
        char a[16];
        if (error != ETIMEDOUT) t.silent = 0;
        else if (++t.silent == DIAL_SILENT_LIMIT)
            logf('I', "%s: %s does not answer at all, trying every %u s", ports_[p]->name(), ipText(t.ip, a),
                 (unsigned)(DIAL_SILENT_RETRY_MS / 1000));
        if (t.failures++ == 0)  // first failure only; the next attempts are counted
            logf('I', "%s: no app answers at %s:%u (%s), trying every %u s", ports_[p]->name(), ipText(t.ip, a),
                 (unsigned)ports_[p]->tcpPort(), refused ? "refused" : error == ETIMEDOUT ? "no answer" : strerror(error),
                 (unsigned)(DIAL_RETRY_MS / 1000));
    }

    void dialStart(int p, int k, uint32_t now) {
        SessionTarget& t = targets_[p][k];
        if (ports_[p]->freeSlot() < 0) return;  // port full (Becker: owned): checked again on the next pass
        if (!budgetFree()) return;              // socket budget full: try again later
        int idle = 0;
        if (!shared_.connecting.compare_exchange_strong(idle, 1)) return;  // another connect in progress
        t.attemptAt = now;  // only a real attempt starts the retry time
        int error = 0;
        const int conn = net_.connectStart(t.ip, ports_[p]->tcpPort(), error);
        if (conn < 0) {
            shared_.connecting.store(0);
            dialFailed(p, k, error);
            return;
        }
        t.conn = conn;
    }

    // A connect in progress: done, failed or still waiting (never waits itself).
    void dialCheck(int p, int k, uint32_t now) {
        SessionTarget& t = targets_[p][k];
        int error = 0;
        const ConnectState state = net_.connectPoll(t.conn, error);
        if (state == ConnectState::Pending) {
            if (now - t.attemptAt >= DIAL_TIMEOUT_MS) dialFailed(p, k, ETIMEDOUT);
            return;
        }
        if (state == ConnectState::Failed) {
            dialFailed(p, k, error);
            return;
        }
        const int slot = ports_[p]->freeSlot();
        if (slot < 0) {  // an accepted app took the last slot (Becker: the radio) meanwhile: no failure
            dropPending(p, k);
            return;
        }
        const int conn = t.conn;  // the port owns the socket from here
        t.conn = -1;
        shared_.connecting.store(0);
        if (!ports_[p]->takeOver(slot, conn)) {
            dialFailed(p, k, ENOMEM);
            return;
        }
        slotTaken(p, slot, now);
        t.slot = slot;
        char a[16];
        logf('I', "%s: dialed app %s connected (attempt %lu)", ports_[p]->name(), ipText(t.ip, a),
             (unsigned long)t.failures + 1);
        t.failures = 0;
        t.silent = 0;
        t.lastError = ERR_NONE;
    }
};
