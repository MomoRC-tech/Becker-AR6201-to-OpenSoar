// Host test of the app session module (firmware/bridge/app_session.h, ADR-10).
//
// From the repository root (under WSL on Windows):
// g++ -std=c++17 -fsanitize=address,undefined tools/host_app_session/app_session_test.cpp -o /tmp/bridge-app-session-test
// /tmp/bridge-app-session-test
//
// Drives only the module's interface with a fake clock, a fake network and fake ports, and
// checks what an outsider sees: connects started and when, sessions taken over or ended,
// refusals, log lines and status rows. Pins the rules as they behave in firmware 0.5.34.
// The real adapters (lwIP, Wi-Fi, app slots) stay in app_ports.cpp, radio_port.cpp and supply.cpp and are not tested.

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#ifdef NDEBUG
#error "Build the host app session test with assertions enabled"
#endif

#include "../../firmware/bridge/app_session.h"

static uint32_t ip(unsigned a, unsigned b, unsigned c, unsigned d) { return a | b << 8 | c << 16 | (uint32_t)d << 24; }

static const uint32_t AP = ip(10, 10, 10, 10), PHONE = ip(10, 10, 10, 2), PHONE2 = ip(10, 10, 10, 3);

// ---- fakes ----------------------------------------------------------------------

enum class Answer { Accept, Refuse, Silent, Pending };  // Pending: no answer yet, decided later

struct FakeNet : SessionNet {
    bool ap = true, link = true;
    uint32_t own = AP, gateway = ip(192, 168, 1, 1), mask = ip(255, 255, 255, 0), phone = 0;
    std::vector<uint32_t> list;
    std::map<uint32_t, Answer> answers;  // per address; default Refuse
    struct Start { uint32_t ip; uint16_t port; uint32_t at; };
    std::vector<Start> starts;
    std::map<int, uint32_t> openConnects;  // handle -> address
    std::vector<int> closed;
    std::vector<std::string> lines;
    int next = 100;
    uint32_t* clock;

    explicit FakeNet(uint32_t* c) : clock(c) {}
    bool hotspot() override { return ap; }
    bool joined() override { return link; }
    uint32_t ownIp() override { return own; }
    uint32_t gatewayIp() override { return gateway; }
    uint32_t hotspotIp() override { return AP; }
    uint32_t hotspotMask() override { return mask; }
    uint32_t phoneSetting() override { return phone; }
    int stations(uint32_t* ips, int max) override {
        int n = 0;
        for (uint32_t a : list)
            if (n < max) ips[n++] = a;
        return n;
    }
    int connectStart(uint32_t a, uint16_t port, int& error) override {
        (void)error;
        starts.push_back({a, port, *clock});
        openConnects[next] = a;
        return next++;
    }
    ConnectState connectPoll(int h, int& error) override {
        assert(openConnects.count(h));
        const uint32_t a = openConnects[h];
        const Answer answer = answers.count(a) ? answers[a] : Answer::Refuse;
        if (answer == Answer::Accept) return ConnectState::Connected;
        if (answer == Answer::Refuse) {
            error = ECONNREFUSED;
            return ConnectState::Failed;
        }
        return ConnectState::Pending;
    }
    void connectClose(int h) override {
        assert(openConnects.erase(h) == 1);
        closed.push_back(h);
    }
    void log(char level, const char* line) override { lines.push_back(std::string(1, level) + " " + line); }

    bool logged(const std::string& s) const {
        for (const std::string& l : lines)
            if (l == s) return true;
        return false;
    }
    size_t count(const std::string& prefix) const {
        size_t n = 0;
        for (const std::string& l : lines) n += l.compare(0, prefix.size(), prefix) == 0;
        return n;
    }
};

struct FakePort : SessionPort {
    const char* label;
    uint16_t tcp;
    bool radio = false, owned = false;  // radio: one slot, free only while not owned
    bool takeOk = true;
    bool supply = false;
    bool isOpen[SESSION_TARGETS] = {};
    SessionApp appState[SESSION_TARGETS] = {};
    uint32_t progress[SESSION_TARGETS] = {}, remote[SESSION_TARGETS] = {};
    std::vector<int> taken, ended;
    FakeNet* net;

    FakePort(FakeNet* n, const char* l, uint16_t t) : label(l), tcp(t), net(n) {}
    const char* name() override { return label; }
    uint16_t tcpPort() override { return tcp; }
    int slots() override { return SESSION_TARGETS; }
    int freeSlot() override {
        if (radio) return owned || isOpen[0] ? -1 : 0;
        for (int i = 0; i < SESSION_TARGETS; i++)
            if (!isOpen[i]) return i;
        return -1;
    }
    bool open(int slot) override { return isOpen[slot]; }
    SessionApp app(int slot) override { return radio || supply ? SessionApp::Alive : appState[slot]; }
    bool takeOver(int slot, int h) override {
        assert(net->openConnects.erase(h) == 1);  // the port owns the socket either way
        if (!takeOk) return false;
        isOpen[slot] = true;
        appState[slot] = SessionApp::Alive;
        remote[slot] = 0;
        taken.push_back(slot);
        return true;
    }
    void end(int slot) override {
        assert(isOpen[slot]);
        isOpen[slot] = false;
        ended.push_back(slot);
    }
    const char* endLine() override { return supply ? "%s: app %s %s" : SessionPort::endLine(); }
    uint32_t remoteIp(int slot) override { return remote[slot]; }
    bool progressAt(int slot, uint32_t& at) override {
        if (!supply) return false;
        at = progress[slot];
        return true;
    }
    void accept(int slot, uint32_t from) {  // an app the port accepted itself
        isOpen[slot] = true;
        appState[slot] = SessionApp::Alive;
        remote[slot] = from;
    }
};

// One bridge: the loop task's session (Zander, FLARM, Becker) and the status task's (supply).
struct Bridge {
    uint32_t now = 1000;
    FakeNet net{&now};
    FakePort zander{&net, "Zander", 4352 - 2}, flarm{&net, "FLARM", 2000}, becker{&net, "Becker", 4352};
    FakePort volts{&net, "Supply voltage", 4353};
    SessionShared shared;
    SessionPort* loopPorts[3] = {&zander, &flarm, &becker};
    SessionPort* statusPorts[1] = {&volts};
    AppSession loop{shared, 0, net, loopPorts, 3};
    AppSession status{shared, 1, net, statusPorts, 1};

    Bridge() {
        becker.radio = true;
        volts.supply = true;
    }
    void tick() { loop.tick(now); }
    void run(uint32_t ms, uint32_t step = 10) {  // both tasks, every step ms
        for (uint32_t end = now + ms; now < end; now += step) {
            loop.netTargetTick(now);
            loop.tick(now);
            status.tick(now);
        }
    }
    SessionRow row(AppSession& s, int port, int k = 0) {
        SessionRow r[SESSION_TARGETS];
        s.rows(port, r);
        return r[k];
    }
    size_t startsTo(uint32_t a, uint16_t port) const {
        size_t n = 0;
        for (const FakeNet::Start& s : net.starts) n += s.ip == a && s.port == port;
        return n;
    }
};

// ---- dial schedule ----------------------------------------------------------------

static void testDialsAtOnceWhenPhoneJoins() {
    Bridge b;
    b.net.answers[PHONE] = Answer::Accept;
    b.tick();
    assert(b.net.starts.empty());
    b.net.list = {PHONE};
    b.tick();  // station list read: dial the first port at once
    assert(b.net.starts.size() == 1 && b.net.starts[0].ip == PHONE && b.net.starts[0].port == b.zander.tcp);
    assert(b.net.starts[0].at == b.now);
    b.tick();  // connected: taken over, next port dialled
    assert(b.zander.taken.size() == 1 && b.zander.isOpen[0]);
    assert(b.net.logged("I Zander: dialed app 10.10.10.2 connected (attempt 1)"));
    assert(std::string(b.row(b.loop, 0).state) == "connected" && b.row(b.loop, 0).ip == PHONE);
    assert(b.net.starts.size() == 2 && b.net.starts[1].port == b.flarm.tcp);
}

static void testRetriesEvery3s() {
    Bridge b;
    b.net.list = {PHONE};
    b.run(20);  // started, then refused on the next pass
    assert(b.startsTo(PHONE, b.zander.tcp) == 1);
    assert(b.net.logged("I Zander: no app answers at 10.10.10.2:4350 (refused), trying every 3 s"));
    const uint32_t first = b.net.starts[0].at;
    b.run(2900);
    assert(b.startsTo(PHONE, b.zander.tcp) == 1);
    b.run(200);
    assert(b.startsTo(PHONE, b.zander.tcp) == 2);
    uint32_t second = 0;
    for (const FakeNet::Start& s : b.net.starts)
        if (s.port == b.zander.tcp && s.at != first) second = s.at;
    assert(second - first == 3000);
    assert(b.net.count("I Zander: no app answers") == 1);  // first failure only
    const SessionRow r = b.row(b.loop, 0);
    assert(std::string(r.state) == "refused" && r.attempts == 2);
}

static void testTimeoutAfter1s() {
    Bridge b;
    b.net.answers[PHONE] = Answer::Silent;
    b.net.list = {PHONE};
    b.loop.tick(b.now);
    assert(std::string(b.row(b.loop, 0).state) == "connecting");
    b.loop.tick(b.now + 999);
    assert(std::string(b.row(b.loop, 0).state) == "connecting" && b.net.closed.empty());
    b.loop.tick(b.now + 1000);
    assert(std::string(b.row(b.loop, 0).state) == "no answer" && b.net.closed.size() == 1);
    assert(b.net.starts.size() == 2 && b.net.starts[1].port == b.flarm.tcp);  // the slot went to the next port
    assert(b.net.logged("I Zander: no app answers at 10.10.10.2:4350 (no answer), trying every 3 s"));
}

static void testSilentStationSlowsDownAndAnyAnswerResets() {
    Bridge b;
    b.net.answers[PHONE] = Answer::Silent;
    b.net.list = {PHONE};
    b.run(3 * 3000 + 1100);  // attempts at 0, 3 s, 6 s (or later: the other ports share the slot)
    assert(b.net.count("I Zander: 10.10.10.2 does not answer at all, trying every 30 s") == 1);
    const size_t after3 = b.startsTo(PHONE, b.zander.tcp);
    assert(after3 == 3);
    b.run(20000);
    assert(b.startsTo(PHONE, b.zander.tcp) == 3);  // nothing within 30 s
    b.run(10000);
    assert(b.startsTo(PHONE, b.zander.tcp) == 4);
    b.net.answers[PHONE] = Answer::Refuse;  // any answer resets the count
    b.run(31000);
    const size_t before = b.startsTo(PHONE, b.zander.tcp);
    b.run(3100);
    assert(b.startsTo(PHONE, b.zander.tcp) == before + 1);
    assert(b.net.count("I Zander: 10.10.10.2 does not answer at all") == 1);
}

static void testOneConnectAcrossPortsAndTasks() {
    Bridge b;
    b.net.answers[PHONE] = Answer::Pending;
    b.net.list = {PHONE};
    for (int i = 0; i < 50; i++) {  // both tasks, 500 ms: the first connect holds the slot
        b.loop.tick(b.now);
        b.status.tick(b.now);
        b.now += 10;
        assert(b.net.openConnects.size() <= 1);
    }
    assert(b.net.starts.size() == 1);
    assert(b.shared.connecting.load() == 1);
}

static void testLateDialToOwnedRadioIsDroppedWithoutFailure() {
    uint32_t now = 1000;
    FakeNet net(&now);
    FakePort radio(&net, "Becker", 4352);
    radio.radio = true;
    SessionShared shared;
    SessionPort* ports[1] = {&radio};
    AppSession s(shared, 0, net, ports, 1);
    net.answers[PHONE] = Answer::Pending;
    net.list = {PHONE};
    s.tick(now);
    assert(net.starts.size() == 1 && net.starts[0].port == 4352);
    radio.owned = true;  // an app took the radio while the dial was in progress
    net.answers[PHONE] = Answer::Accept;
    s.tick(now + 10);
    assert(radio.taken.empty() && net.openConnects.empty() && shared.connecting.load() == 0);
    SessionRow r[SESSION_TARGETS];
    s.rows(0, r);
    assert(std::string(r[0].state) == "waiting" && r[0].attempts == 0 && net.lines.empty());  // no failure
    s.tick(now + 5000);
    assert(net.starts.size() == 1);  // not dialled while owned
    radio.owned = false;
    s.tick(now + 5010);
    assert(net.starts.size() == 2);
}

// ---- socket budget ----------------------------------------------------------------

static void testBudgetCountsBothTasksAndDialledSessions() {
    Bridge b;
    assert(b.loop.budgetFree());
    b.zander.accept(0, PHONE);
    b.zander.accept(1, PHONE);
    b.flarm.accept(0, PHONE);
    b.becker.accept(0, PHONE);
    b.volts.accept(0, PHONE);
    assert(b.loop.budgetFree() && b.status.budgetFree());  // 5 of 6
    b.net.answers[PHONE2] = Answer::Accept;
    b.net.list = {PHONE2};
    b.run(20);  // the dialled one makes 6
    assert(b.zander.taken.size() == 1);
    assert(!b.loop.budgetFree() && !b.status.budgetFree());
    const size_t starts = b.net.starts.size();
    b.run(5000);
    assert(b.net.starts.size() == starts);  // budget full: no more dials
    b.volts.isOpen[0] = false;
    assert(b.status.budgetFree());
}

static void testRefusalLogPacing() {
    Bridge b;
    b.loop.refused(0, PHONE, 1000);
    assert(b.net.logged("W Zander: app 10.10.10.2 refused, 6 app connections in use (limit; 0 more since the last line)"));
    b.status.refused(0, PHONE2, 2000);  // the other task: same pacing
    b.loop.refused(2, PHONE, 30999);
    assert(b.net.lines.size() == 1);
    b.loop.refused(2, PHONE, 31000);  // stored as 1001 (now | 1)
    assert(b.net.lines.size() == 1);
    b.loop.refused(2, PHONE, 31001);
    assert(b.net.lines.size() == 2);
    assert(b.net.lines[1] == "W Becker: app 10.10.10.2 refused, 6 app connections in use (limit; 3 more since the last line)");
}

// ---- session ends ---------------------------------------------------------------

static Bridge* connected() {
    Bridge* b = new Bridge;
    b->net.answers[PHONE] = Answer::Accept;
    b->net.list = {PHONE};
    b->run(100);
    assert(b->zander.taken.size() == 1 && b->flarm.taken.size() == 1 && b->becker.taken.size() == 1);
    assert(b->volts.taken.size() == 1);
    return b;
}

static void testPhoneLeavesHotspot() {
    Bridge* b = connected();
    b->net.list.clear();
    b->run(1100);
    assert(b->net.logged("I Zander: dialed app 10.10.10.2 closed: the phone left the hotspot"));
    assert(b->net.logged("I Becker: dialed app 10.10.10.2 closed: the phone left the hotspot"));
    assert(b->net.logged("I Supply voltage: app 10.10.10.2 the phone left the hotspot"));
    assert(!b->zander.isOpen[0] && !b->becker.isOpen[0] && !b->volts.isOpen[0]);
    assert(b->row(b->loop, 0).ip == 0);
    delete b;
}

static void testAppResetOrClosedIsRedialled() {
    Bridge* b = connected();
    const size_t starts = b->startsTo(PHONE, b->zander.tcp);
    b->zander.appState[0] = SessionApp::Reset;
    b->flarm.appState[0] = SessionApp::Closed;
    b->tick();
    assert(b->net.logged("I Zander: dialed app 10.10.10.2 closed: the app reset it"));
    assert(b->net.logged("I FLARM: dialed app 10.10.10.2 closed: the app closed it"));
    b->run(2900);
    assert(b->startsTo(PHONE, b->zander.tcp) == starts);
    b->run(200);
    assert(b->startsTo(PHONE, b->zander.tcp) == starts + 1 && b->zander.isOpen[0]);
    delete b;
}

static void testRadioAndSupplyCloseByAppIsTheirOwn() {
    Bridge* b = connected();
    b->becker.appState[0] = SessionApp::Closed;  // the radio's own code sees it
    b->volts.appState[0] = SessionApp::Reset;
    b->run(100);
    assert(b->becker.ended.empty() && b->volts.ended.empty());
    delete b;
}

static void testClosedElsewhereRedialsAfter3s() {
    Bridge* b = connected();
    const size_t lines = b->net.lines.size();
    b->zander.isOpen[0] = false;  // send error, stall or keepalive: closed by the loop
    b->run(10);
    assert(b->net.lines.size() == lines);  // no line from the session
    const size_t starts = b->startsTo(PHONE, b->zander.tcp);
    b->run(2900);
    assert(b->startsTo(PHONE, b->zander.tcp) == starts);
    b->run(200);
    assert(b->startsTo(PHONE, b->zander.tcp) == starts + 1);
    delete b;
}

static void testAcceptedAppTakesDialledSlot() {
    Bridge* b = connected();
    b->zander.isOpen[0] = false;
    b->zander.accept(0, PHONE2);  // an accepted app got the same slot before the tick saw the close
    b->loop.slotTaken(0, 0, b->now);
    assert(std::string(b->row(b->loop, 0).state) == "waiting");
    const size_t starts = b->startsTo(PHONE, b->zander.tcp);
    b->run(2900);
    assert(b->startsTo(PHONE, b->zander.tcp) == starts);
    b->run(200);
    assert(b->startsTo(PHONE, b->zander.tcp) == starts + 1);
    assert(b->zander.isOpen[0] && b->zander.isOpen[1]);  // the accepted app kept its slot
    delete b;
}

static void testTakeOverFailureCountsAsError() {
    Bridge b;
    b.net.answers[PHONE] = Answer::Accept;
    b.zander.takeOk = false;
    b.net.list = {PHONE};
    b.tick();
    b.tick();
    assert(std::string(b.row(b.loop, 0).state) == "error" && b.row(b.loop, 0).attempts == 1);
    assert(b.net.count("I Zander: no app answers at 10.10.10.2:4350 (") == 1);
    assert(b.net.starts.size() == 2 && b.net.openConnects.size() == 1);  // slot free again: FLARM dialled
}

// ---- targets ----------------------------------------------------------------------

static void testHotspotSubnetFilter() {
    Bridge b;
    b.net.list = {0, ip(192, 168, 4, 2), PHONE};
    b.run(5000);
    for (const FakeNet::Start& s : b.net.starts) assert(s.ip == PHONE);
    assert(b.row(b.loop, 0).ip == PHONE && b.row(b.loop, 0, 1).ip == 0);
}

static void testTwoPhones() {
    Bridge b;
    b.net.answers[PHONE] = b.net.answers[PHONE2] = Answer::Accept;
    b.net.list = {PHONE, PHONE2};
    b.run(200);
    assert(b.zander.taken.size() == 2 && b.becker.taken.size() == 1);  // one radio owner
    assert(b.row(b.loop, 0).ip == PHONE && b.row(b.loop, 0, 1).ip == PHONE2);
}

static void testNetworkModeTargetPriority() {
    Bridge b;
    b.net.ap = false;
    b.net.own = ip(192, 168, 1, 50);
    b.run(10);
    assert(b.shared.netTarget.load() == b.net.gateway && b.shared.netSource.load() == 2);
    assert(b.net.logged("I Network mode: dialing the app at 192.168.1.1 (the gateway)"));
    assert(b.startsTo(b.net.gateway, b.zander.tcp) == 1);

    b.loop.rememberPhone(ip(192, 168, 1, 60));
    b.run(1000);
    assert(b.shared.netTarget.load() == ip(192, 168, 1, 60) && b.shared.netSource.load() == 1);
    assert(b.net.logged("I Network mode: dialing the app at 192.168.1.60 (the last phone seen)"));

    b.net.phone = ip(192, 168, 1, 70);
    b.run(1000);
    assert(b.shared.netTarget.load() == ip(192, 168, 1, 70) && b.shared.netSource.load() == 0);
    assert(b.net.logged("I Network mode: dialing the app at 192.168.1.70 (the settings page)"));

    b.net.phone = b.net.own;  // never the own address
    b.run(1000);
    assert(b.shared.netTarget.load() == 0);
    b.net.phone = 0;
    b.net.gateway = b.net.own;
    b.shared.lastPhone.store(0);
    b.run(1000);
    assert(b.shared.netTarget.load() == 0);
}

static void testNetworkModeTargetChangeEndsSession() {
    Bridge b;
    b.net.ap = false;
    b.net.own = ip(192, 168, 1, 50);
    b.net.answers[b.net.gateway] = Answer::Accept;
    b.run(200);
    assert(b.zander.isOpen[0] && b.volts.isOpen[0]);
    b.net.phone = ip(192, 168, 1, 70);
    b.run(1000);
    assert(b.net.logged("I Zander: dialed app 192.168.1.1 closed: the phone address changed"));
    assert(b.net.logged("I Supply voltage: app 192.168.1.1 the phone address changed"));
    assert(b.row(b.loop, 0).ip == ip(192, 168, 1, 70));
    b.net.link = false;
    b.run(1000);
    assert(b.shared.netTarget.load() == 0 && b.row(b.loop, 0).ip == 0);
    b.net.answers[ip(192, 168, 1, 70)] = Answer::Accept;
    b.net.link = true;
    b.run(1000);
    b.net.link = false;
    b.run(1000);
    assert(b.net.logged("I Zander: dialed app 192.168.1.70 closed: the network connection was lost"));
}

static void testRememberPhoneRules() {
    Bridge b;
    b.loop.rememberPhone(ip(192, 168, 1, 60));
    assert(b.shared.lastPhone.load() == 0);  // hotspot mode
    b.net.ap = false;
    b.net.own = ip(192, 168, 1, 50);
    b.net.link = false;
    b.loop.rememberPhone(ip(192, 168, 1, 60));
    assert(b.shared.lastPhone.load() == 0);  // not connected
    b.net.link = true;
    b.loop.rememberPhone(b.net.own);
    b.loop.rememberPhone(ip(192, 168, 1, 255));
    b.loop.rememberPhone(ip(127, 0, 0, 1));
    assert(b.shared.lastPhone.load() == 0);  // own or invalid address
    b.net.phone = ip(192, 168, 1, 70);
    b.loop.rememberPhone(ip(192, 168, 1, 60));
    assert(b.shared.lastPhone.load() == 0);  // the settings page names the phone
    b.net.phone = 0;
    b.loop.rememberPhone(ip(192, 168, 1, 60));
    assert(b.shared.lastPhone.load() == ip(192, 168, 1, 60));
}

// ---- restart, supply stall --------------------------------------------------------

static void testDropPendingForOwnPorts() {
    Bridge b;
    b.net.answers[PHONE] = Answer::Pending;
    b.net.list = {PHONE};
    b.status.tick(b.now);  // the status task dials first
    assert(b.net.openConnects.size() == 1);
    b.loop.dropPending();  // not the loop task's connect
    assert(b.net.openConnects.size() == 1 && b.shared.connecting.load() == 1);
    b.status.dropPending();
    assert(b.net.openConnects.empty() && b.shared.connecting.load() == 0);
    assert(std::string(b.row(b.status, 0).state) == "waiting");  // no failure
}

static void testSupplyStallClose() {
    Bridge b;
    b.volts.accept(1, PHONE2);
    b.volts.progress[1] = 5000;
    assert(!b.status.stallCheck(0, 1, 5000 + 59999, 60000) && b.volts.isOpen[1]);
    assert(b.status.stallCheck(0, 1, 5000 + 60000, 60000) && !b.volts.isOpen[1]);
    assert(b.net.logged("I Supply voltage: app 10.10.10.3 took no data for a minute, closed"));
    assert(!b.status.stallCheck(0, 1, 5000 + 90000, 60000));  // already closed
    b.zander.accept(0, PHONE2);  // ports without a stall timer here
    assert(!b.loop.stallCheck(0, 0, 999999, 60000) && b.zander.isOpen[0]);
}

int main() {
    testDialsAtOnceWhenPhoneJoins();
    testRetriesEvery3s();
    testTimeoutAfter1s();
    testSilentStationSlowsDownAndAnyAnswerResets();
    testOneConnectAcrossPortsAndTasks();
    testLateDialToOwnedRadioIsDroppedWithoutFailure();
    testBudgetCountsBothTasksAndDialledSessions();
    testRefusalLogPacing();
    testPhoneLeavesHotspot();
    testAppResetOrClosedIsRedialled();
    testRadioAndSupplyCloseByAppIsTheirOwn();
    testClosedElsewhereRedialsAfter3s();
    testAcceptedAppTakesDialledSlot();
    testTakeOverFailureCountsAsError();
    testHotspotSubnetFilter();
    testTwoPhones();
    testNetworkModeTargetPriority();
    testNetworkModeTargetChangeEndsSession();
    testRememberPhoneRules();
    testDropPendingForOwnPorts();
    testSupplyStallClose();
    puts("app session host test: 21 cases passed");
    return 0;
}
