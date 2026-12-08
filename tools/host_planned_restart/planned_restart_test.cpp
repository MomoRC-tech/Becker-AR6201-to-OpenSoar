// Host test of the planned-restart handshake (firmware/bridge/planned_restart.h, ADR-11).
//
// From the repository root (under WSL on Windows):
// g++ -std=c++17 -fsanitize=address,undefined tools/host_planned_restart/planned_restart_test.cpp -o /tmp/bridge-planned-restart-test
// /tmp/bridge-planned-restart-test
//
// Drives only the module's interface with a fake clock and fake task sides. While the
// calling task waits, the fake clock runs the other task's tick, as the real other task
// would. Checks what an outsider sees: which side closed its apps and saved, in which
// order, the log lines, the time spent and whether the bridge rebooted.
// The real sides (sockets, lifetime counters) stay in app_ports.cpp and supply.cpp.

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#ifdef NDEBUG
#error "Build the host planned restart test with assertions enabled"
#endif

#include "../../firmware/bridge/planned_restart.h"

static std::vector<std::string> events;  // shared order of closes, saves, logs and reboots

struct FakeSide : RestartSide {
    const char* name;
    int apps;
    bool saves;
    int closes = 0, savesDone = 0;
    FakeSide(const char* n, int a, bool s) : name(n), apps(a), saves(s) {}
    int closeApps() override {
        closes++;
        events.push_back(std::string(name) + " close");
        return apps;
    }
    void save() override {
        if (!saves) return;
        savesDone++;
        events.push_back(std::string(name) + " save");
    }
};

struct FakeSystem : RestartSystem {
    uint32_t clock = 50000;
    uint32_t slept = 0;
    int reboots = 0;
    std::vector<std::string> lines;
    std::function<void()> otherTask;  // runs once per sleep, like the other task's loop
    uint32_t now() override { return clock; }
    void sleep(uint32_t ms) override {
        clock += ms;
        slept += ms;
        if (otherTask) otherTask();
    }
    void log(const char* line) override {
        lines.push_back(line);
        events.push_back("log");
    }
    void reboot() override {
        reboots++;
        events.push_back("reboot");
    }
};

struct Bridge {
    FakeSystem sys;
    FakeSide loopSide{"loop", 3, false};
    FakeSide statusSide{"status", 1, true};
    PlannedRestart restart{sys, loopSide, statusSide};
    Bridge() { events.clear(); }
};

static const int LOOP = (int)RestartTask::Loop, STATUS = (int)RestartTask::Status;

// ---- cases -----------------------------------------------------------------------

// Nothing happens before a restart: ticks report "not closing" and close nothing.
static void quietUntilRequested() {
    Bridge b;
    for (int i = 0; i < 5; i++) {
        assert(!b.restart.tick(LOOP));
        assert(!b.restart.tick(STATUS));
    }
    assert(!b.restart.closing());
    assert(b.loopSide.closes == 0 && b.statusSide.closes == 0 && events.empty());
}

// Settings page (status task): the status task closes its apps and saves, the loop task
// closes its apps on its next tick, the line counts both, 300 ms for the FINs, reboot.
static void statusTaskRestart() {
    Bridge b;
    int loopTicks = 0;
    b.sys.otherTask = [&] {
        if (b.restart.tick(LOOP)) loopTicks++;
    };
    b.restart.restart(STATUS);
    assert(b.restart.closing());
    assert(b.loopSide.closes == 1 && b.statusSide.closes == 1);
    assert(b.statusSide.savesDone == 1);
    assert(b.sys.lines.size() == 1 && b.sys.lines[0] == "Restart: 4 app connection(s) closed");
    assert(b.sys.reboots == 1);
    // Order: own part first (close, then save), the other task, the line, the FIN wait, reboot.
    const std::vector<std::string> want = {"status close", "status save", "loop close", "log", "reboot"};
    assert(events == want);
    assert(b.sys.slept == RESTART_POLL_MS + RESTART_FIN_MS);  // one poll until the loop task answered
    assert(loopTicks >= 1);
}

// Firmware update end (loop task): same handshake, the status task saves the lifetime
// counters in its part, and the module does not reboot (ArduinoOTA does).
static void firmwareUpdate() {
    Bridge b;
    b.sys.otherTask = [&] { b.restart.tick(STATUS); };
    b.restart.prepare(LOOP);
    assert(b.loopSide.closes == 1 && b.statusSide.closes == 1);
    assert(b.statusSide.savesDone == 1);
    assert(b.sys.lines.size() == 1 && b.sys.lines[0] == "Restart: 4 app connection(s) closed");
    assert(b.sys.reboots == 0);
    const std::vector<std::string> want = {"loop close", "status close", "status save", "log"};
    assert(events == want);
}

// Stuck status task: the loop task waits 1 s, says so in the line, and reboots anyway.
// The status side neither closes nor saves.
static void otherTaskSilent() {
    Bridge b;
    const uint32_t start = b.sys.clock;
    b.restart.restart(LOOP);
    assert(b.loopSide.closes == 1 && b.statusSide.closes == 0 && b.statusSide.savesDone == 0);
    assert(b.sys.lines.size() == 1 &&
           b.sys.lines[0] == "Restart: 3 app connection(s) closed (one task did not answer in 1 s)");
    assert(b.sys.reboots == 1);
    const uint32_t waited = b.sys.clock - start - RESTART_FIN_MS;
    assert(waited >= RESTART_WAIT_MS && waited < RESTART_WAIT_MS + RESTART_POLL_MS);
}

// The other task answers late but within 1 s: no suffix, the count includes it.
static void otherTaskLate() {
    Bridge b;
    b.sys.otherTask = [&] {
        if (b.sys.clock - 50000 >= 900) b.restart.tick(STATUS);
    };
    b.restart.restart(LOOP);
    assert(b.sys.lines[0] == "Restart: 4 app connection(s) closed");
    assert(b.statusSide.savesDone == 1);
}

// Each task closes its apps once, however often it ticks or asks for the restart.
static void closeOnlyOnce() {
    Bridge b;
    b.sys.otherTask = [&] {
        b.restart.tick(LOOP);
        b.restart.tick(LOOP);
    };
    b.restart.restart(STATUS);
    for (int i = 0; i < 10; i++) {
        assert(b.restart.tick(LOOP));
        assert(b.restart.tick(STATUS));
    }
    assert(b.loopSide.closes == 1 && b.statusSide.closes == 1 && b.statusSide.savesDone == 1);
}

// Both tasks ask at once (a firmware update ends while the settings page restarts): the
// second request does not close again, finds the handshake done, logs and reboots too.
static void bothTasksAsk() {
    Bridge b;
    bool loopAsked = false;
    b.sys.otherTask = [&] {
        if (loopAsked) return;
        loopAsked = true;
        b.restart.restart(LOOP);  // runs inside the status task's wait, like a parallel task
    };
    b.restart.restart(STATUS);
    assert(b.loopSide.closes == 1 && b.statusSide.closes == 1 && b.statusSide.savesDone == 1);
    assert(b.sys.lines.size() == 2);
    for (const std::string& l : b.sys.lines) assert(l == "Restart: 4 app connection(s) closed");
    assert(b.sys.reboots == 2);
}

// A tick after the request reports "closing", so the task stops accepting and forwarding.
static void ticksReportClosing() {
    Bridge b;
    bool sawClosing = false;
    b.sys.otherTask = [&] { sawClosing = b.restart.tick(STATUS) || sawClosing; };
    b.restart.prepare(LOOP);
    assert(sawClosing);
    assert(b.restart.tick(LOOP) && b.restart.tick(STATUS));
}

// The clock may wrap during the wait.
static void clockWraps() {
    Bridge b;
    b.sys.clock = 0xFFFFFF00u;
    b.restart.restart(LOOP);
    assert(b.sys.lines[0] == "Restart: 3 app connection(s) closed (one task did not answer in 1 s)");
    const uint32_t waited = b.sys.clock - 0xFFFFFF00u - RESTART_FIN_MS;
    assert(waited >= RESTART_WAIT_MS && waited < RESTART_WAIT_MS + RESTART_POLL_MS);
}

int main() {
    quietUntilRequested();
    statusTaskRestart();
    firmwareUpdate();
    otherTaskSilent();
    otherTaskLate();
    closeOnlyOnce();
    bothTasksAsk();
    ticksReportClosing();
    clockWraps();
    printf("planned restart host test: 9 cases passed\n");
    return 0;
}
