// Host test of the flight log's data (firmware/bridge/flight_data.h, ADR-13).
//
// From the repository root (under WSL on Windows):
// g++ -std=c++17 -fsanitize=address,undefined tools/host_flight_data/flight_data_test.cpp firmware/bridge/flight_data.cpp firmware/bridge/flarm_data.cpp firmware/bridge/record_stream.cpp -o /tmp/bridge-flight-data-test
// /tmp/bridge-flight-data-test
//
// Sentences and radio frames are synthetic. Frames are those of
// docs/research/becker-driver.md#protocol-details.

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifdef NDEBUG
#error "Build the host flight data test with assertions enabled"
#endif

#include "../../firmware/bridge/flight_data.h"

static bool feed(NmeaReader& nmea, const std::string& text) {
    return nmea.feed(reinterpret_cast<const uint8_t*>(text.data()), text.size());
}

static const char* const RMC = "$GPRMC,123519.00,A,4807.038,N,01131.000,E,022.4,084.4,081226,,*3F\r\n";
static const char* const GGA = "$GPGGA,123519.00,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*69\r\n";

// ---- GPS --------------------------------------------------------------------------

static void gpsFix() {
    NmeaReader nmea;
    assert(!nmea.fix().valid);
    assert(feed(nmea, RMC));
    GpsFix f = nmea.fix();
    assert(f.valid && f.utc == 1796733319u);  // 2026-12-08 12:35:19
    assert(f.lat == 4811730 && f.lon == 1151667);
    assert(f.speed == 415 && !f.hasAlt);  // 22.4 kn = 41.5 km/h
    assert(feed(nmea, GGA));
    f = nmea.fix();
    assert(f.hasAlt && f.alt == 545);
}

// South and west, another talker, split across reads at every place.
static void gpsSplit() {
    const std::string line = "$GNRMC,000000,A,3351.500,S,15112.250,W,0.0,,010127,,*27\r\n";
    for (size_t cut = 0; cut < line.size() - 2; cut++) {
        NmeaReader nmea;
        const bool first = feed(nmea, "garbage*00\r\n" + line.substr(0, cut));
        const bool second = feed(nmea, line.substr(cut));
        assert(!first && second);
        assert(nmea.fix().utc == 1798761600u && nmea.fix().lat == -3385833 && nmea.fix().lon == -15120417);
    }
}

// A bad checksum, a void fix, an overlong line and other sentences change nothing.
static void gpsRejects() {
    NmeaReader nmea;
    std::string bad = RMC;
    bad[20] = '9';
    assert(!feed(nmea, bad));
    assert(!feed(nmea, "$GPRMC,123520,V,,,,,,,081226,,*39\r\n"));
    assert(!feed(nmea, "$GPRMC," + std::string(300, '1') + "*00\r\n"));
    assert(!feed(nmea, GGA));  // height alone is no fix
    assert(!nmea.fix().valid);
    assert(feed(nmea, RMC));
}

// ---- radio ------------------------------------------------------------------------

typedef std::vector<uint8_t> Bytes;

static int feed(RadioReader& radio, const Bytes& bytes, RadioChannels& out) {
    int found = 0;
    for (uint8_t b : bytes) found += radio.feed(b, out);
    return found;
}

static void radioFrames() {
    RadioReader radio;
    RadioChannels c = {};
    assert(feed(radio, {0xA5, 0x14, 0x05, 0x16, 0x00, 0x00, 0x03, 0x70, 0x53, 0x17}, c) == 1);
    assert(c.activeKhz == 118000 && c.standbyKhz == 123500);
    // A5 inside the payload, after noise and half a frame.
    assert(feed(radio, {0x00, 0xA5, 0x14, 0x05, 0xA5, 0x14, 0x05, 0x16, 0x03, 0x20, 0x03, 0xA5, 0x6F, 0x69}, c) == 1);
    assert(c.activeKhz == 123000 && c.standbyKhz == 123830);
    assert(feed(radio, {0xA5, 0x14, 0x05, 0x16, 0x03, 0x20, 0x00, 0x83, 0xE5, 0xBE}, c) == 1);
    assert(c.standbyKhz == 118815);
    // Bad CRC: nothing.
    assert(feed(radio, {0xA5, 0x14, 0x05, 0x16, 0x03, 0x20, 0x00, 0x83, 0xE5, 0xBF}, c) == 0);
}

// ---- minute, records, CSV ----------------------------------------------------------

static std::string row(const Stamp&, RecordKind kind, const uint8_t* payload, size_t length, RecordKind want) {
    uint8_t buf[300];
    RecordBatch batch(buf, sizeof(buf));
    assert(length && batch.add(kind, payload, length));
    Record r;
    r.format = buf[0];
    r.kind = (RecordKind)buf[1];
    r.length = buf[2];
    memcpy(r.payload, buf + 3, r.length);
    char out[400];
    const size_t n = csvRow(r, want, out, sizeof(out));
    assert(n == strlen(n ? out : ""));
    return std::string(out, n);
}

static const Stamp STAMP = {7, 125, 1796733319u, {0, 5, 42}};

static void minuteToCsv() {
    MinuteSum sum;
    sum.supplySecond(12.50f, 11.5f);
    sum.supplySecond(11.40f, 11.5f);
    sum.supplySecond(12.70f, 11.5f);
    sum.chip(46.6f);
    sum.chip(47.4f);
    sum.wifi(2, -60);
    sum.wifi(1, -71);
    sum.wifi(2, -50);
    sum.heap(90000);
    sum.heap(61000);
    sum.heap(88000);
    sum.port(0, 4000, 0, 1);
    sum.port(0, 5000, 2, 0);
    sum.port(2, 20, 0, 1);
    NmeaReader nmea;
    feed(nmea, RMC);
    feed(nmea, GGA);
    sum.gps(nmea.fix());
    MinuteData m;
    sum.take(m);
    uint8_t p[RECORD_PAYLOAD_MAX];
    const size_t n = packMinute(STAMP, m, p);
    assert(n == 70);
    const std::string base =
        "1,0.5.42,7,125,2026-12-08T12:35:19Z,11.40,12.20,12.70,1,47,1,-71,5000,2,1,0,0,0,20,0,1,61000,48.11730,11.51667,545,41.5";
    assert(row(STAMP, RecordKind::Minute, p, n, RecordKind::Minute) == base + ",,,,,,,,\n");  // no FLARM seen
    assert(row(STAMP, RecordKind::Minute, p, 61, RecordKind::Minute) == base + ",,,,,,,,\n");  // a record of 0.5.42, no tail
    assert(row(STAMP, RecordKind::Minute, p, n, RecordKind::Event).empty());
}

// FLARM values of a minute: all, no aircraft, only the status (no flag in the protocol), no FLARM.
static void flarmMinute() {
    MinuteData m = {};
    m.flarm.seen = m.flarm.tx = m.flarm.power = m.flarm.distValid = true;
    m.flarm.gps = 2;
    m.flarm.rxMax = 5;
    m.flarm.nearestM = 120;
    m.flarm.nearestDv = -35;
    m.flarm.within1km = 2;
    m.flarm.farthestM = 8340;
    auto tail = [](const MinuteData& d) {  // the 8 FLARM cells
        uint8_t q[RECORD_PAYLOAD_MAX];
        const size_t len = packMinute(STAMP, d, q);
        const std::string r = row(STAMP, RecordKind::Minute, q, len, RecordKind::Minute);
        size_t commas = 0, at = r.size() - 1;
        while (commas < 8) commas += r[--at] == ',';
        return r.substr(at, r.size() - 1 - at);
    };
    assert(tail(m) == ",1,2,1,5,120,-35,2,8340");
    m.flarm.nearestM = FLARM_NONE;
    m.flarm.within1km = 0;
    m.flarm.farthestM = 0;
    assert(tail(m) == ",1,2,1,5,,,0,");
    m.flarm.distValid = false;
    assert(tail(m) == ",1,2,1,5,,,,");
    m.flarm.seen = false;
    assert(tail(m) == ",,,,,,,,");
}

// The next minute starts afresh: counters give the increase, unknown values stay empty.
static void emptyMinute() {
    MinuteSum sum;
    MinuteData m;
    sum.port(1, 300, 4, 2);
    sum.take(m);
    sum.port(1, 450, 4, 0);
    sum.take(m);
    uint8_t p[RECORD_PAYLOAD_MAX];
    const Stamp noClock = {8, 60, 0, {0, 5, 42}};
    const size_t n = packMinute(noClock, m, p);
    assert(row(noClock, RecordKind::Minute, p, n, RecordKind::Minute) ==
           "1,0.5.42,8,60,,,,,0,,,,0,0,0,150,0,0,0,0,0,,,,,,,,,,,,,\n");
}

static void eventsToCsv() {
    uint8_t p[RECORD_PAYLOAD_MAX];
    size_t n = packStart(STAMP, "power on, \"cold\"", p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) ==
           "1,0.5.42,7,125,2026-12-08T12:35:19Z,start,power on   cold ,,\n");
    n = packRadio(STAMP, RadioChannels{123005, 0}, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) ==
           "1,0.5.42,7,125,2026-12-08T12:35:19Z,radio,,123.005,\n");
}

static void flarmEventsToCsv() {
    uint8_t p[RECORD_PAYLOAD_MAX];
    const std::string at = "1,0.5.42,7,125,2026-12-08T12:35:19Z,";
    FlarmEvent w = {};
    w.type = FLARM_EVENT_WARNING;
    w.level = 3;
    w.kind = 2;
    w.hasDetail = true;
    w.bearing = -30;
    w.dist = 350;
    w.vert = -40;
    size_t n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) ==
           at + "warning,level 3 type 2 bearing -30 deg dist 350 m dv -40 m,,\n");
    w.hasDetail = false;
    n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "warning,level 3,,\n");
    // level 1 and the other alarm types (owner decision 2026-12-09)
    w.level = 1;
    w.hasDetail = true;
    n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) ==
           at + "warning,level 1 type 2 bearing -30 deg dist 350 m dv -40 m,,\n");
    w.kind = 5;  // another kind below 0x10: as before
    n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) ==
           at + "warning,level 1 type 5 bearing -30 deg dist 350 m dv -40 m,,\n");
    w.hasDetail = false;
    n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "warning,level 1,,\n");
    w.kind = 4;  // traffic advisory
    w.hasDetail = true;
    n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) ==
           at + "warning,level 1 type 4 advisory bearing -30 deg dist 350 m dv -40 m,,\n");
    w.hasDetail = false;
    n = packFlarmEvent(STAMP, w, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "warning,level 1,,\n");
    for (int detail = 0; detail < 2; detail++) {  // obstacle and zone: never numbers, whatever the flag
        w.hasDetail = detail != 0;
        w.kind = 3;
        n = packFlarmEvent(STAMP, w, p);
        assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "warning,level 1 type 3 obstacle,,\n");
        w.kind = 0x12;
        n = packFlarmEvent(STAMP, w, p);
        assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "warning,level 1 type 0x12 zone,,\n");
        w.kind = 0xAB;
        n = packFlarmEvent(STAMP, w, p);
        assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "warning,level 1 type 0xAB zone,,\n");
    }
    // a record written by 0.5.43 (level 2, type 2, detail 1, bearing -30, dist 350, vert -40) still reads
    {
        uint8_t q[RECORD_PAYLOAD_MAX];
        FlarmEvent o = {};
        o.type = FLARM_EVENT_WARNING;
        o.level = 2;
        o.kind = 2;
        o.hasDetail = true;
        o.bearing = -30;
        o.dist = 350;
        o.vert = -40;
        const size_t m = packFlarmEvent(STAMP, o, q);
        const uint8_t tail[10] = {3, 2, 2, 1, 0xE2, 0xFF, 0x5E, 0x01, 0xD8, 0xFF};  // type 3, then little endian
        assert(m >= 10 && memcmp(q + m - 10, tail, 10) == 0);
        assert(row(STAMP, RecordKind::Event, q, m, RecordKind::Event) ==
               at + "warning,level 2 type 2 bearing -30 deg dist 350 m dv -40 m,,\n");
    }
    FlarmEvent e = {};
    e.type = FLARM_EVENT_ERROR;
    e.level = 2;
    e.kind = 0x81;
    n = packFlarmEvent(STAMP, e, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "flarm_error,severity 2 code 0x81,,\n");
    FlarmEvent v = {};
    v.type = FLARM_EVENT_VERSION;
    strcpy(v.text, "2.00/7.13/o,\"1");
    n = packFlarmEvent(STAMP, v, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "flarm_version,2.00/7.13/o  1,,\n");
    n = packNoTrack(STAMP, 3, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "no_track,count 3,,\n");
    n = packFlight(STAMP, FLIGHT_TAKEOFF, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "takeoff,,,\n");
    n = packFlight(STAMP, FLIGHT_LANDING, p);
    assert(row(STAMP, RecordKind::Event, p, n, RecordKind::Event) == at + "landing,,,\n");
}

// A record of another format or a short one gives no row; the headers match the rows.
static void csvEdges() {
    Record r = {};
    r.format = 2;
    r.kind = RecordKind::Minute;
    r.length = 61;
    char out[400];
    assert(csvRow(r, RecordKind::Minute, out, sizeof(out)) == 0);
    r.format = 1;
    r.length = 10;
    assert(csvRow(r, RecordKind::Minute, out, sizeof(out)) == 0);
    auto columns = [](const char* s) {
        int n = 1;
        for (; *s; s++) n += *s == ',';
        return n;
    };
    assert(columns(csvHeader(RecordKind::Minute)) == 34 && columns(csvHeader(RecordKind::Event)) == 9);
}

// Network mode: the number of phones is not known, the signal is.
static void networkMode() {
    MinuteSum sum;
    sum.wifi(-1, -80);
    sum.wifi(-1, -66);
    MinuteData m;
    sum.take(m);
    uint8_t p[RECORD_PAYLOAD_MAX];
    const Stamp noClock = {8, 60, 0, {0, 5, 42}};
    const size_t n = packMinute(noClock, m, p);
    assert(row(noClock, RecordKind::Minute, p, n, RecordKind::Minute).rfind("1,0.5.42,8,60,,,,,0,,,-80,", 0) == 0);
}

int main() {
    gpsFix();
    gpsSplit();
    gpsRejects();
    radioFrames();
    minuteToCsv();
    flarmMinute();
    emptyMinute();
    eventsToCsv();
    flarmEventsToCsv();
    csvEdges();
    networkMode();
    printf("flight data host test: 11 cases passed\n");
    return 0;
}
