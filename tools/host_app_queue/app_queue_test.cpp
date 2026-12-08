// Host test of the per-app NMEA queue (firmware/bridge/app_queue.h, ADR-09).
//
// From the repository root (under WSL on Windows):
// g++ -std=c++17 -fsanitize=address,undefined tools/host_app_queue/app_queue_test.cpp -o /tmp/bridge-app-queue-test
// /tmp/bridge-app-queue-test
//
// Pins the queue rules as they behave on the bridge, quirks included: the plain cut, the
// line resync and skip of Zander and FLARM, the stall and memory-guard timing. Sockets,
// the heap guard threshold and the closing of apps stay in app_ports.cpp and are not tested.

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#ifdef NDEBUG
#error "Build the host app queue test with assertions enabled"
#endif

#include "../../firmware/bridge/app_queue.h"

static AppQueue q;

static std::string text(const AppQueue& a) { return std::string(reinterpret_cast<const char*>(a.data), a.len); }

static size_t push(const std::string& s, uint32_t now = 0) {
    return q.push(reinterpret_cast<const uint8_t*>(s.data()), s.size(), now);
}

static size_t pushNav(const std::string& s, uint32_t now = 0) {
    return q.pushNav(reinterpret_cast<const uint8_t*>(s.data()), s.size(), now);
}

// Fills the queue to `free` bytes below full: complete lines, then `tail` bytes of an
// unfinished line, so the last line end sits `free + tail` bytes below full.
static void fillLines(size_t free, size_t tail) {
    q.reset(0);
    const size_t lines = APP_QUEUE - free - tail;
    std::string s;
    while (s.size() + 10 <= lines) s += "$GPXXX,1\r\n";
    s.insert(0, lines - s.size(), 'x');  // lengthens the first line
    s += std::string(tail, 'y');
    assert(push(s) == 0);
    assert(q.len == APP_QUEUE - free);
}

static void testLayout() {
    // The queue is taken from the heap per connected app (S186): its size must not grow.
    static_assert(sizeof(AppQueue) == 8 + APP_QUEUE, "app queue layout changed");
}

static void testResetEmptiesQueue() {
    q.reset(5);
    assert(push("abc") == 0);
    q.skipped = 7;
    q.reset(42);
    assert(q.len == 0 && q.skipped == 0 && q.progressAt == 42);
}

static void testPushAppends() {
    q.reset(0);
    assert(push("$A*00\r\n", 100) == 0);
    assert(q.progressAt == 100);  // queue was empty: the wait starts now
    assert(push("$B*00\r\n", 200) == 0);
    assert(q.progressAt == 100);  // not empty: the time of the last progress stays
    assert(text(q) == "$A*00\r\n$B*00\r\n");
}

static void testPushCutsPlainWhenFull() {
    q.reset(0);
    assert(push(std::string(APP_QUEUE - 3, 'a')) == 0);
    assert(push("bcdef") == 2);  // the Becker port: whatever does not fit is cut, mid-line or not
    assert(q.len == APP_QUEUE);
    assert(text(q).substr(APP_QUEUE - 3) == "bcd");
    assert(q.skipped == 0);
}

static void testPushNavInStepAppends() {
    q.reset(0);
    assert(pushNav("$GPRMC,1*00\r\n", 10) == 0);
    assert(q.progressAt == 10);
    assert(text(q) == "$GPRMC,1*00\r\n");
}

static void testPushNavCutsBackToLastLineEnd() {
    fillLines(4, 6);  // 6 bytes of an unfinished line at the end, 4 bytes of room
    const size_t dropped = pushNav("ZZZZZZZZ");
    // 4 bytes fit, 4 do not; then the queue goes back to its last line end: 6 + 4 bytes cut.
    assert(dropped == 4 + 10);
    assert(q.len == APP_QUEUE - 4 - 6);
    assert(q.data[q.len - 1] == '\n');
    assert(q.skipped == 1);  // quirk: marks "skipping", not the number of bytes dropped
}

static void testSkipDropsUpToNextLineEnd() {
    fillLines(4, 6);
    pushNav("ZZZZZZZZ");
    const size_t before = q.len;
    assert(pushNav("rest of line\r\n$NEXT*00\r\n") == 14);  // up to and including '\n'
    assert(q.skipped == 0);
    assert(text(q).substr(before) == "$NEXT*00\r\n");
}

static void testSkipWithoutLineEndDropsAll() {
    fillLines(4, 6);
    pushNav("ZZZZZZZZ");
    const size_t before = q.len;
    assert(pushNav("abcdef") == 6);
    assert(q.skipped == 1 + 6);
    assert(q.len == before);
}

static void testSkipGivesUpAfterResyncMax() {
    fillLines(4, 6);
    pushNav("ZZZZZZZZ");
    q.len = 0;  // the app took everything meanwhile
    const std::string chunk(NAV_RESYNC_MAX - 1, 'm');  // 1 + 511 reaches the limit
    // Quirk: no line end in sight, the queue gives up waiting and takes the data from
    // mid-line, so this app sees one broken sentence. The only such path.
    assert(pushNav(chunk) == 0);
    assert(q.skipped == 0);
    assert(text(q) == chunk);
}

static void testSkipBelowResyncMaxStillWaits() {
    fillLines(4, 6);
    pushNav("ZZZZZZZZ");
    assert(pushNav(std::string(NAV_RESYNC_MAX - 2, 'm')) == NAV_RESYNC_MAX - 2);  // 1 + 510 < 512
    assert(q.skipped == NAV_RESYNC_MAX - 1);
}

static void testLineEndAtChunkEndResyncs() {
    fillLines(4, 6);
    pushNav("ZZZZZZZZ");
    const size_t before = q.len;
    assert(pushNav("tail\n") == 5);  // nothing left after the line end
    assert(q.skipped == 0);
    assert(q.len == before);
}

static void testNoLineStructureCutsPlain() {
    q.reset(0);
    assert(pushNav(std::string(APP_QUEUE - 2, 'b')) == 0);
    assert(pushNav("cdef") == 2);  // no line end in the queue: plain cut, no skipping
    assert(q.len == APP_QUEUE);
    assert(q.skipped == 0);
}

static void testConsumeKeepsTheRest() {
    q.reset(0);
    push("0123456789", 0);
    q.consume(4, 500);
    assert(text(q) == "456789");
    assert(q.progressAt == 500);
    q.consume(6, 600);
    assert(q.len == 0);
}

static void testStallAndIdle() {
    q.reset(1000);
    assert(!q.stalled(1000 + 60000, 60000));  // empty: never stalled
    push("x", 1000);
    assert(!q.stalled(1000 + 59999, 60000));
    assert(q.stalled(1000 + 60000, 60000));
    assert(!q.idle(1999, 1000));
    assert(q.idle(2000, 1000));
    q.consume(1, 70000);
    assert(!q.stalled(200000, 60000));  // empty again
}

static void testTimeWrapsAround() {
    q.reset(0xFFFFFF00u);
    push("x", 0xFFFFFF00u);
    assert(!q.stalled(0x00000100u, 60000));  // 512 ms later, across the millis() wrap
    assert(q.stalled(0xFFFFFF00u + 60000u, 60000));
}

int main() {
    testLayout();
    testResetEmptiesQueue();
    testPushAppends();
    testPushCutsPlainWhenFull();
    testPushNavInStepAppends();
    testPushNavCutsBackToLastLineEnd();
    testSkipDropsUpToNextLineEnd();
    testSkipWithoutLineEndDropsAll();
    testSkipGivesUpAfterResyncMax();
    testSkipBelowResyncMaxStillWaits();
    testLineEndAtChunkEndResyncs();
    testNoLineStructureCutsPlain();
    testConsumeKeepsTheRest();
    testStallAndIdle();
    testTimeWrapsAround();
    std::puts("app queue tests passed");
    return 0;
}
