// Host test of the FLARM reader and the flight tracker (firmware/bridge/flarm_data.h, ADR-13).
//
// From the repository root (under WSL on Windows):
// g++ -std=c++17 -fsanitize=address,undefined tools/host_flarm_data/flarm_data_test.cpp firmware/bridge/flarm_data.cpp -o /tmp/bridge-flarm-data-test
// /tmp/bridge-flarm-data-test
//
// Sentences are synthetic, built from the field lists of the FLARM data port
// description (S303); checksums are computed here.

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#ifdef NDEBUG
#error "Build the host FLARM data test with assertions enabled"
#endif

#include "../../firmware/bridge/flarm_data.h"

static std::string sentence(const std::string& body) {
    uint8_t sum = 0;
    for (char c : body) sum ^= (uint8_t)c;
    char tail[8];
    snprintf(tail, sizeof(tail), "*%02X\r\n", sum);
    return "$" + body + tail;
}

static uint32_t clockMs = 1000;

static void feed(FlarmReader& r, const std::string& body, uint32_t advanceMs = 100) {
    const std::string s = sentence(body);
    clockMs += advanceMs;
    r.feed(reinterpret_cast<const uint8_t*>(s.data()), s.size(), clockMs);
}

// type is written in hex, as FLARM sends AlarmType (0x10..0xFF: Alert Zone)
static std::string pflau(int rx, int tx, int gps, int power, int level = 0, int bearing = 0, int type = 0, int vert = 0,
                         int dist = 0) {
    char b[100];
    snprintf(b, sizeof(b), "PFLAU,%d,%d,%d,%d,%d,%d,%X,%d,%d,", rx, tx, gps, power, level, level ? bearing : 0, level ? type : 0,
             level ? vert : 0, level ? dist : 0);
    return b;
}

// protocol 8+: with the NoTrack field
static std::string pflaa(int level, int north, int east, int vert, const char* id, int noTrack) {
    char b[120];
    snprintf(b, sizeof(b), "PFLAA,%d,%d,%d,%d,2,%s,90,0,30,0.5,1,%d,0,-80", level, north, east, vert, id, noTrack);
    return b;
}

// protocol 7: no NoTrack field
static std::string pflaaOld(int north, int east, int vert, const char* id) {
    char b[120];
    snprintf(b, sizeof(b), "PFLAA,0,%d,%d,%d,2,%s,90,0,30,0.5,1", north, east, vert, id);
    return b;
}

// ---- minute values -----------------------------------------------------------------

static void minuteValues() {
    FlarmReader r;
    feed(r, pflau(3, 1, 2, 1));
    feed(r, pflaa(0, 300, 400, 20, "DD1111", 0));   // 500 m, +20 m
    feed(r, pflaa(0, -2000, 0, -50, "DD2222", 0));  // 2000 m
    feed(r, pflau(3, 1, 2, 1));
    feed(r, pflaa(0, 100, 0, -5, "DD3333", 0));    // 100 m, -5 m
    feed(r, pflaa(0, 0, 900, 0, "DD1111", 0));     // 900 m
    feed(r, pflaa(0, 0, 3000, 0, "DD2222", 0));    // 3000 m
    feed(r, pflau(2, 1, 2, 1));
    FlarmMinute m;
    r.takeMinute(m);
    assert(m.seen && m.tx && m.gps == 2 && m.power && m.distValid);
    assert(m.rxMax == 3);
    assert(m.nearestM == 100 && m.nearestDv == -5);
    assert(m.within1km == 2);   // the busiest cycle: DD3333 and DD1111 at 900 m
    assert(m.farthestM == 3000);
    // the next minute starts afresh; the protocol stays known
    r.takeMinute(m);
    assert(!m.seen && m.distValid && m.nearestM == FLARM_NONE && m.within1km == 0 && m.farthestM == 0);
}

static void noFlarm() {
    FlarmReader r;
    FlarmMinute m;
    r.takeMinute(m);
    assert(!m.seen && !m.distValid && m.nearestM == FLARM_NONE);
}

// ---- no track ----------------------------------------------------------------------

static void noTrack() {
    FlarmReader r;
    feed(r, pflau(2, 1, 2, 1));
    feed(r, pflaa(0, 50, 0, 0, "AA0001", 1));   // flagged: only counted
    feed(r, pflaa(0, 5000, 0, 0, "AA0002", 1));
    feed(r, pflau(2, 1, 2, 1));
    feed(r, pflaa(0, 50, 0, 0, "AA0001", 1));   // the same aircraft again
    feed(r, pflaa(0, 700, 0, 10, "BB0001", 0));
    feed(r, pflau(2, 1, 2, 1));
    FlarmMinute m;
    r.takeMinute(m);
    assert(m.nearestM == 700 && m.farthestM == 700 && m.within1km == 1);
    assert(r.noTrackCount() == 2);
    r.resetNoTrack();
    assert(r.noTrackCount() == 0);
}

static void noTrackTableFull() {
    FlarmReader r;
    for (int i = 0; i < 40; i++) {
        char id[8];
        snprintf(id, sizeof(id), "C%05X", i + 1);
        feed(r, pflaa(0, 10, 10, 0, id, 1), 1);
    }
    assert(r.noTrackCount() == FLARM_NOTRACK_MAX);  // the rest is not counted
}

// Protocol below 8: no distances or heights of other aircraft are kept.
static void oldProtocol() {
    FlarmReader r;
    feed(r, pflau(2, 1, 2, 1));
    feed(r, pflaaOld(100, 0, 5, "EE0001"));
    feed(r, pflau(2, 1, 2, 1));
    FlarmMinute m;
    r.takeMinute(m);
    assert(m.seen && m.rxMax == 2 && !m.distValid);
    assert(m.nearestM == FLARM_NONE && m.within1km == 0 && m.farthestM == 0);
    assert(r.noTrackCount() == 0);
}

// ---- warnings ----------------------------------------------------------------------

static bool next(FlarmReader& r, FlarmEvent& e) { return r.nextEvent(e); }

static void warnings() {
    FlarmReader r;
    FlarmEvent e;
    feed(r, pflaa(0, 5000, 0, 0, "AC0001", 0));     // an aircraft sentence shows the protocol has the flag
    feed(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));  // level 1 is logged too (owner decision 2026-12-09)
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.type == FLARM_EVENT_WARNING && e.level == 1 && e.kind == 2 && !next(r, e));
    feed(r, pflau(1, 1, 2, 1, 2, -30, 2, -40, 350));
    feed(r, pflau(1, 1, 2, 1, 2, -25, 2, -40, 300));  // still level 2: no new event
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.type == FLARM_EVENT_WARNING && e.level == 2 && e.kind == 2);
    assert(e.hasDetail && e.bearing == -30 && e.dist == 350 && e.vert == -40);
    assert(!next(r, e));
    feed(r, pflau(1, 1, 2, 1, 3, 0, 2, 0, 200));  // up to level 3
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.level == 3 && e.dist == 200);
    feed(r, pflau(1, 1, 2, 1));                    // clear
    feed(r, pflau(1, 1, 2, 1, 2, 5, 2, 0, 900));  // a new warning
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.level == 2 && !next(r, e));
}

// A warning from an aircraft flagged "no track" keeps time and level only.
static void warningNoTrack() {
    FlarmReader r;
    FlarmEvent e;
    feed(r, pflau(1, 1, 2, 1, 3, 10, 2, 5, 300));
    feed(r, pflaa(3, 300, 0, 5, "AB0001", 1));
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.level == 3 && !e.hasDetail && !next(r, e));
}

// Without the flag, the position of a warning is not kept either.
static void warningOldProtocol() {
    FlarmReader r;
    FlarmEvent e;
    feed(r, pflau(1, 1, 2, 1, 2, 10, 2, 5, 300));
    feed(r, pflaaOld(300, 0, 5, "AB0002"));
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.level == 2 && !e.hasDetail);
    // a warning with no aircraft sentence before settle() is also reduced: the flag is unknown
    FlarmReader q;
    feed(q, pflau(1, 1, 2, 1, 2, 10, 2, 5, 300));
    q.settle(clockMs + 1000);
    assert(next(q, e) && !e.hasDetail);
}

// ---- level 1 warnings (aircraft, obstacle, traffic advisory, Alert Zone) -------------

// One PFLAU second at the given time step; the settle call lets a warning commit.
static void second(FlarmReader& r, const std::string& body, uint32_t advanceMs = 1000) {
    feed(r, body, advanceMs);
    r.settle(clockMs + 600);
}

static int drain(FlarmReader& r, FlarmEvent* last = nullptr) {
    FlarmEvent e;
    int n = 0;
    while (r.nextEvent(e)) {
        n++;
        if (last) *last = e;
    }
    return n;
}

static void protocol8(FlarmReader& r) { feed(r, pflaa(0, 5000, 0, 0, "AC0001", 0)); }

static void level1Aircraft() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    assert(next(r, e) && e.type == FLARM_EVENT_WARNING && e.level == 1 && e.kind == 2 && e.hasDetail);
    assert(e.bearing == 10 && e.dist == 400 && e.vert == 20);
    for (int i = 0; i < 5; i++) second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 380 - i * 10));  // 5 s at level 1
    assert(!next(r, e));
    second(r, pflau(1, 1, 2, 1, 2, 10, 2, 20, 300));  // rises
    assert(next(r, e) && e.level == 2 && !next(r, e));
    second(r, pflau(1, 1, 2, 1));                     // 2, then 0, then 1: new event
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 500));
    assert(next(r, e) && e.level == 1 && !next(r, e));
    second(r, pflau(1, 1, 2, 1));                     // flicker 1, 0, 1: two events
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 500));
    assert(next(r, e) && e.level == 1 && !next(r, e));
}

static void flickerLevel1() {
    FlarmReader r;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    second(r, pflau(1, 1, 2, 1));
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    assert(drain(r) == 2);
}

static void advisories() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1200), 1000);   // t = 0
    assert(next(r, e) && e.level == 1 && e.kind == 4 && e.hasDetail && e.bearing == 45 && e.dist == 1200 && e.vert == 100);
    second(r, pflau(1, 1, 2, 1), 2000);
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1200), 3000);   // t = 5 s: too soon
    assert(!next(r, e));
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1100), 6000);   // t = 11 s: again
    assert(next(r, e) && e.kind == 4 && e.dist == 1100 && !next(r, e));
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1100), 9000);   // 9 s after the last logged one
    assert(!next(r, e));
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1100), 1000);   // 10 s: allowed (gap >= 10 s)
    assert(next(r, e) && !next(r, e));
}

// An advisory is no aircraft alarm: a following level 1 aircraft alarm is a new event.
static void advisoryResetsAlarm() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    assert(next(r, e) && e.kind == 2);
    second(r, pflau(1, 1, 2, 1, 1, 0, 4, 20, 900));  // advisory in the middle, level never 0
    assert(next(r, e) && e.kind == 4);
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    assert(next(r, e) && e.kind == 2 && !next(r, e));
}

static void alertZone() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    int seconds = 0;
    while (seconds < 90) {  // 4 s level 1, 12 s level 0
        for (int i = 0; i < 4; i++, seconds++) second(r, pflau(1, 1, 2, 1, 1, 33, 0x12, 44, 55));
        for (int i = 0; i < 12; i++, seconds++) second(r, pflau(1, 1, 2, 1));
    }
    assert(next(r, e) && e.type == FLARM_EVENT_WARNING && e.level == 1 && e.kind == 0x12);
    assert(e.bearing == 0 && e.dist == 0 && e.vert == 0);  // no numbers are kept for a zone
    assert(!next(r, e));
    for (int i = 0; i < 31; i++) second(r, pflau(1, 1, 2, 1));  // 31 s without an alarm
    second(r, pflau(1, 1, 2, 1, 1, 33, 0x12, 44, 55));
    assert(next(r, e) && e.kind == 0x12 && !next(r, e));
    for (int i = 0; i < 29; i++) second(r, pflau(1, 1, 2, 1));  // 30 s since the last zone sentence
    second(r, pflau(1, 1, 2, 1, 1, 33, 0x12, 44, 55));          // exactly 30 s: a new visit
    assert(next(r, e) && !next(r, e));
    for (int i = 0; i < 28; i++) second(r, pflau(1, 1, 2, 1));  // 29 s: the same visit
    second(r, pflau(1, 1, 2, 1, 1, 33, 0x12, 44, 55));
    assert(!next(r, e));
}

static void zoneResetsAlarm() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    assert(next(r, e));
    second(r, pflau(1, 1, 2, 1, 1, 0, 0x10, 0, 0));
    assert(next(r, e) && e.kind == 0x10);
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
    assert(next(r, e) && e.kind == 2 && !next(r, e));
}

static void obstacle() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 77, 3, 88, 99));
    assert(next(r, e) && e.level == 1 && e.kind == 3 && e.bearing == 0 && e.dist == 0 && e.vert == 0);
    for (int i = 0; i < 4; i++) second(r, pflau(1, 1, 2, 1, 1, 77, 3, 88, 99));
    assert(!next(r, e));
    second(r, pflau(1, 1, 2, 1, 2, 0, 3, 0, 0));
    assert(next(r, e) && e.level == 2 && e.kind == 3 && !next(r, e));
}

static void level1NoTrackAndOldProtocol() {
    FlarmReader r;
    FlarmEvent e;
    feed(r, pflau(1, 1, 2, 1, 1, 10, 2, 5, 300));
    feed(r, pflaa(1, 300, 0, 5, "AB0001", 1));
    r.settle(clockMs + 1000);
    assert(next(r, e) && e.level == 1 && !e.hasDetail && !next(r, e));
    FlarmReader q;
    feed(q, pflau(1, 1, 2, 1, 1, 10, 2, 5, 300));
    feed(q, pflaaOld(300, 0, 5, "AB0002"));
    q.settle(clockMs + 1000);
    assert(next(q, e) && e.level == 1 && !e.hasDetail && !next(q, e));
}

// The millisecond clock wraps at 2^32: the 10 s and 30 s gaps keep working.
static void clockWrap() {
    FlarmReader r;
    FlarmEvent e;
    clockMs = 0xFFFFFFFFu - 2000;
    protocol8(r);
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1200));   // advisory 1 s before the wrap
    assert(next(r, e));
    second(r, pflau(1, 1, 2, 1), 4000);
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1200), 1000);  // 6 s: no
    assert(!next(r, e));
    second(r, pflau(1, 1, 2, 1, 1, 45, 4, 100, 1200), 5000);  // 10 s, past the wrap: yes
    assert(clockMs < 20000);
    assert(next(r, e) && !next(r, e));

    FlarmReader z;
    clockMs = 0xFFFFFFFFu - 10000;
    protocol8(z);
    second(z, pflau(1, 1, 2, 1, 1, 0, 0x12, 0, 0));
    assert(next(z, e));
    second(z, pflau(1, 1, 2, 1, 1, 0, 0x12, 0, 0), 25000);  // 25 s apart over the wrap: same visit
    assert(clockMs < 20000 && !next(z, e));
    second(z, pflau(1, 1, 2, 1, 1, 0, 0x12, 0, 0), 31000);  // 31 s: new visit
    assert(next(z, e) && !next(z, e));
    clockMs = 1000;
}

static void queueFull() {
    FlarmReader r;
    FlarmEvent e;
    protocol8(r);
    for (int i = 0; i < 10; i++) {
        second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));
        second(r, pflau(1, 1, 2, 1));
    }
    int n = 0;
    while (next(r, e)) n++;
    assert(n == FLARM_QUEUE);  // later events are lost, not a crash
    second(r, pflau(1, 1, 2, 1, 1, 10, 2, 20, 400));  // room again
    assert(next(r, e) && !next(r, e));
}

// ---- errors and versions -----------------------------------------------------------

static void errors() {
    FlarmReader r;
    FlarmEvent e;
    feed(r, "PFLAE,A,1,11,low");      // severity 1: not logged
    assert(!next(r, e));
    feed(r, "PFLAE,A,2,81,Firmware expired");
    assert(next(r, e) && e.type == FLARM_EVENT_ERROR && e.level == 2 && e.kind == 0x81);
    feed(r, "PFLAE,A,2,81,Firmware expired");  // repeated: once
    assert(!next(r, e));
    feed(r, "PFLAE,A,3,21");
    assert(next(r, e) && e.level == 3 && e.kind == 0x21);
    feed(r, "PFLAE,A,0,0");  // cleared, then the same error is new again
    feed(r, "PFLAE,A,3,21");
    assert(next(r, e) && e.kind == 0x21);
}

static void versions() {
    FlarmReader r;
    FlarmEvent e;
    feed(r, "PFLAV,A,2.00,7.13,obs1");
    assert(next(r, e) && e.type == FLARM_EVENT_VERSION && std::string(e.text) == "2.00/7.13/obs1");
    feed(r, "PFLAV,A,2.00,7.13,obs1");
    assert(!next(r, e));
    feed(r, "PFLAV,A,2.00,7.14,obs1");  // changed
    assert(next(r, e) && std::string(e.text) == "2.00/7.14/obs1");
}

// ---- stream handling ---------------------------------------------------------------

static void badInput() {
    FlarmReader r;
    FlarmEvent e;
    std::string bad = sentence(pflau(1, 1, 2, 1, 3, 0, 2, 0, 100));
    bad[bad.size() - 4] ^= 1;  // damages the checksum
    r.feed(reinterpret_cast<const uint8_t*>(bad.data()), bad.size(), clockMs += 100);
    r.settle(clockMs + 1000);
    FlarmMinute m;
    r.takeMinute(m);
    assert(!next(r, e) && !m.seen);
    // too long and unrelated sentences
    const std::string junk = "$GPGGA," + std::string(300, 'x') + "\r\n" + sentence("PFLAA,1");
    r.feed(reinterpret_cast<const uint8_t*>(junk.data()), junk.size(), clockMs += 100);
    r.takeMinute(m);
    assert(!m.seen && r.noTrackCount() == 0);
}

static void splitReads() {
    const std::string line = sentence(pflau(4, 1, 2, 1)) ;
    for (size_t cut = 1; cut < line.size(); cut++) {
        FlarmReader r;
        r.feed(reinterpret_cast<const uint8_t*>(line.data()), cut, 1);
        r.feed(reinterpret_cast<const uint8_t*>(line.data()) + cut, line.size() - cut, 2);
        FlarmMinute m;
        r.takeMinute(m);
        assert(m.seen && m.rxMax == 4);
    }
}

// ---- flights -----------------------------------------------------------------------

static uint16_t fix(unsigned kmh10) { return (uint16_t)kmh10; }

static void flights() {
    FlightTracker t;
    uint32_t s = 100;
    assert(!t.airborne());
    assert(t.update(fix(500), s++) == FLIGHT_NONE);   // 1st fast fix
    assert(t.update(fix(600), s++) == FLIGHT_NONE);
    assert(t.update(fix(200), s++) == FLIGHT_NONE);   // a bump on the ground: start again
    for (int i = 0; i < 2; i++) assert(t.update(fix(900), s++) == FLIGHT_NONE);
    assert(t.update(fix(900), s++) == FLIGHT_TAKEOFF && t.airborne());
    for (int i = 0; i < 200; i++) assert(t.update(fix(1000), s++) == FLIGHT_NONE);
    for (int i = 0; i < 29; i++) assert(t.update(fix(100), s++) == FLIGHT_NONE);  // rolling out
    assert(t.update(fix(900), s++) == FLIGHT_NONE);   // slow soaring above 20 km/h: still flying
    for (int i = 0; i < 30; i++) assert(t.update(fix(100), s++) == FLIGHT_NONE);
    assert(t.update(fix(100), s++) == FLIGHT_LANDING && !t.airborne());
    assert(t.update(fix(100), s++) == FLIGHT_NONE);
}

int main() {
    minuteValues();
    noFlarm();
    noTrack();
    noTrackTableFull();
    oldProtocol();
    warnings();
    warningNoTrack();
    warningOldProtocol();
    level1Aircraft();
    flickerLevel1();
    advisories();
    advisoryResetsAlarm();
    alertZone();
    zoneResetsAlarm();
    obstacle();
    level1NoTrackAndOldProtocol();
    clockWrap();
    queueFull();
    errors();
    versions();
    badInput();
    splitReads();
    flights();
    printf("flarm data host test: 23 cases passed\n");
    return 0;
}
