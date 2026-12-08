/*********************************************************************************
 * planned_restart.h: planned-restart handshake (Project; module since 0.5.36, ADR-11)
 *
 * Before a planned restart every task stops accepting and closes the app sockets it
 * owns, so the apps see the close and reconnect to the restarted bridge by themselves.
 * Without it a phone that stays on the network keeps dead connections after the
 * restart and shows "no data" until the user reconnects (S197). The app ports stop
 * listening first: an app reconnects within a fraction of a second of the close, and
 * that new connection would die unnoticed with the restart (S198); refused, the app
 * tries again after the restart.
 *
 * Each task closes what it owns, so no accept() runs on a closed listener and no
 * pending connection is missed: the loop task Zander, FLARM and Becker, the status task
 * the voltage port (and it saves the lifetime counters). The calling task does its part
 * and waits up to 1 s for the other, which does its part on its next tick.
 *
 * No sockets, millis() or ESP calls in here: each task plugs in a RestartSide that
 * closes its own apps, and the time, the waiting, the log and the reboot come through
 * a RestartSystem. Host test: tools/host_planned_restart/planned_restart_test.cpp.
*********************************************************************************/

#pragma once

#include <stdint.h>
#include <stdio.h>

#include <atomic>

#define RESTART_WAIT_MS 1000  // the calling task waits this long for the other task's part
#define RESTART_POLL_MS 5     // how often it looks
#define RESTART_FIN_MS 300    // let the FINs go out before the reboot

enum class RestartTask : int { Loop = 0, Status = 1 };

// One per task: its part of the handshake, called once, from that task only.
struct RestartSide {
    virtual int closeApps() = 0;  // stop listening, close every own app socket; returns how many were closed
    virtual void save() {}        // after closing (status task: the lifetime counters)
    virtual ~RestartSide() = default;
};

struct RestartSystem {
    virtual uint32_t now() = 0;
    virtual void sleep(uint32_t ms) = 0;
    virtual void log(const char* line) = 0;  // information line
    virtual void reboot() = 0;
    virtual ~RestartSystem() = default;
};

class PlannedRestart {
public:
    PlannedRestart(RestartSystem& system, RestartSide& loopSide, RestartSide& statusSide)
        : sys_(system), sides_{&loopSide, &statusSide} {}

    bool closing() const { return closing_.load(); }

    // From each task's loop. While a restart is under way: does the task's part once and
    // returns true, and the task stops accepting and forwarding.
    bool tick(int task) {
        if (!closing_.load()) return false;
        ownPart(task);
        return true;
    }

    // The handshake without the reboot (firmware update: ArduinoOTA reboots afterwards).
    void prepare(int task) {
        closing_.store(true);
        ownPart(task);
        const uint32_t start = sys_.now();
        while (!bothDone() && sys_.now() - start < RESTART_WAIT_MS) sys_.sleep(RESTART_POLL_MS);
        char line[80];
        snprintf(line, sizeof(line), "Restart: %d app connection(s) closed%s", closed_[0].load() + closed_[1].load(),
                 bothDone() ? "" : " (one task did not answer in 1 s)");
        sys_.log(line);
        sys_.sleep(RESTART_FIN_MS);
    }

    void restart(int task) {
        prepare(task);
        sys_.reboot();
    }

private:
    bool bothDone() const { return done_[0].load() && done_[1].load(); }

    void ownPart(int task) {
        if (task < 0 || task > 1 || done_[task].load()) return;
        const int n = sides_[task]->closeApps();
        sides_[task]->save();
        closed_[task].store(n);
        done_[task].store(true);
    }

    RestartSystem& sys_;
    RestartSide* const sides_[2];
    std::atomic<bool> closing_{false};
    std::atomic<bool> done_[2] = {};
    std::atomic<int> closed_[2] = {};
};
