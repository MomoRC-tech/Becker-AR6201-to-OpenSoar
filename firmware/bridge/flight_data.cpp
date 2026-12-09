// Project: flight log data (ADR-13). Definitions of flight_data.h.

#include "flight_data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- GPS --------------------------------------------------------------------------

static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static int twoDigits(const char* p) {
    return p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9' ? (p[0] - '0') * 10 + p[1] - '0' : -1;
}

static uint32_t unixDay(int year, int month, int day) {  // days since 1970 (civil calendar)
    year -= month <= 2;
    const int era = year / 400;
    const int yoe = year - era * 400;
    const int doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    return (uint32_t)(era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468);
}

// "ddmm.mmm" or "dddmm.mmm" with its hemisphere, in 1e-5 degrees.
static bool angle(const char* value, const char* hemisphere, char negative, int32_t& out) {
    if (!*value || !*hemisphere) return false;
    const double raw = atof(value);
    const int degrees = (int)(raw / 100);
    const double result = (degrees + (raw - degrees * 100) / 60.0) * 1e5;
    out = (int32_t)(result + 0.5);
    if (*hemisphere == negative) out = -out;
    return true;
}

// A complete line without '$' and line end: checksum, then the fields.
bool NmeaReader::take() {
    if (length_ < 8 || line_[length_ - 3] != '*') return false;
    uint8_t sum = 0;
    for (size_t i = 0; i < length_ - 3; i++) sum ^= (uint8_t)line_[i];
    const int high = hexDigit(line_[length_ - 2]), low = hexDigit(line_[length_ - 1]);
    if (high < 0 || low < 0 || sum != high * 16 + low) return false;
    line_[length_ - 3] = 0;

    const char* field[16];
    int fields = 0;
    field[fields++] = line_;
    for (char* p = line_; *p && fields < 16; p++)
        if (*p == ',') {
            *p = 0;
            field[fields++] = p + 1;
        }
    if (strlen(field[0]) != 5 || field[0][0] != 'G') return false;
    const char* type = field[0] + 2;

    if (strcmp(type, "RMC") == 0 && fields >= 10 && field[2][0] == 'A') {
        const char* t = field[1];
        const char* d = field[9];
        if (strlen(t) < 6 || strlen(d) != 6) return false;
        const int hour = twoDigits(t), minute = twoDigits(t + 2), second = twoDigits(t + 4);
        const int day = twoDigits(d), month = twoDigits(d + 2), year = twoDigits(d + 4);
        if (hour < 0 || minute < 0 || second < 0 || day < 1 || month < 1 || month > 12 || year < 0) return false;
        int32_t lat, lon;
        if (!angle(field[3], field[4], 'S', lat) || !angle(field[5], field[6], 'W', lon)) return false;
        fix_.utc = unixDay(2000 + year, month, day) * 86400u + hour * 3600u + minute * 60u + second;
        fix_.lat = lat;
        fix_.lon = lon;
        fix_.speed = (uint16_t)(atof(field[7]) * 18.52 + 0.5);  // knots to 0.1 km/h
        fix_.valid = true;
        return true;
    }
    if (strcmp(type, "GGA") == 0 && fields >= 10 && field[6][0] > '0' && field[9][0] && fix_.valid) {
        const double alt = atof(field[9]);
        fix_.alt = (int16_t)(alt < 0 ? alt - 0.5 : alt + 0.5);
        fix_.hasAlt = true;
        return true;
    }
    return false;
}

bool NmeaReader::feed(const uint8_t* data, size_t size) {
    bool updated = false;
    for (size_t i = 0; i < size; i++) {
        const char c = (char)data[i];
        if (c == '$') {
            length_ = 0;
            line_[length_++] = c;
        } else if (length_ == 0) {
            continue;
        } else if (c == '\r' || c == '\n') {
            memmove(line_, line_ + 1, --length_);  // drop the '$'
            line_[length_] = 0;
            if (take()) updated = true;
            length_ = 0;
        } else if (length_ < sizeof(line_) - 1) {
            line_[length_++] = c;
        } else {
            length_ = 0;  // too long for NMEA
        }
    }
    return updated;
}

// ---- radio ------------------------------------------------------------------------

static uint32_t channelKhz(uint16_t id) {
    static const uint8_t kSuffix[16] = {0, 5, 10, 15, 25, 30, 35, 40, 50, 55, 60, 65, 75, 80, 85, 90};
    return id > 3039 ? 0 : (id / 16 + 1180) * 100u + kSuffix[id % 16];
}

// The frame has a fixed length, so a sliding window finds it: header and CRC decide.
bool RadioReader::feed(uint8_t byte, RadioChannels& out) {
    memmove(window_, window_ + 1, sizeof(window_) - 1);
    window_[sizeof(window_) - 1] = byte;
    if (window_[0] != 0xA5 || window_[1] != 0x14 || window_[2] != 0x05 || (window_[3] & 0x7F) != 0x16) return false;
    uint16_t crc = 0;  // polynomial 0x8005, start 0
    for (int i = 0; i < 8; i++) {
        crc ^= (uint16_t)(window_[i] << 8);
        for (int bit = 0; bit < 8; bit++) crc = (uint16_t)(crc & 0x8000 ? (crc << 1) ^ 0x8005 : crc << 1);
    }
    if (crc != (uint16_t)((window_[8] << 8) | window_[9])) return false;
    out.activeKhz = channelKhz((uint16_t)((window_[4] << 8) | window_[5]));
    out.standbyKhz = channelKhz((uint16_t)((window_[6] << 8) | window_[7]));
    return true;
}

// ---- one minute --------------------------------------------------------------------

static uint16_t centivolts(float v) { return v <= 0 ? 1 : v > 655 ? 65500 : (uint16_t)(v * 100 + 0.5f); }

void MinuteSum::supplySecond(float volts, float lowVolts) {
    if (!seconds_ || volts < lo_) lo_ = volts;
    if (!seconds_ || volts > hi_) hi_ = volts;
    sum_ += volts;
    seconds_++;
    if (volts < lowVolts) low_++;
}

void MinuteSum::wifi(int phones, int rssi) {
    if (phones_ < 0 || phones < phones_) phones_ = phones;
    if (rssi && (!rssi_ || rssi < rssi_)) rssi_ = rssi;
}

void MinuteSum::heap(uint32_t freeBytes) {
    if (!heap_ || freeBytes < heap_) heap_ = freeBytes;
}

void MinuteSum::port(int num, uint32_t totalBytes, uint32_t totalErrors, uint32_t apps) {
    if (num < 0 || num >= LOG_PORT_COUNT) return;
    bytes_[num] = totalBytes;
    errors_[num] = totalErrors;
    if (apps > apps_[num]) apps_[num] = apps;
}

void MinuteSum::take(MinuteData& out) {
    out = MinuteData{};
    if (seconds_) {
        out.supplyLo = centivolts(lo_);
        out.supplyMean = centivolts(sum_ / seconds_);
        out.supplyHi = centivolts(hi_);
    }
    out.supplyLowS = (uint8_t)(low_ > 255 ? 255 : low_);
    out.chip = hasChip_ ? (int8_t)(chip_ > 127 ? 127 : chip_ < -127 ? -127 : chip_ + (chip_ < 0 ? -0.5f : 0.5f)) : MINUTE_NO_CHIP;
    out.phones = (uint8_t)(phones_ < 0 ? 255 : phones_);  // 255: not sampled
    out.rssi = (int8_t)rssi_;
    for (int i = 0; i < LOG_PORT_COUNT; i++) {
        const uint32_t errors = errors_[i] - errorsBefore_[i];
        out.port[i] = {bytes_[i] - bytesBefore_[i], (uint16_t)(errors > 65535 ? 65535 : errors),
                       (uint8_t)(apps_[i] > 255 ? 255 : apps_[i])};
        bytesBefore_[i] = bytes_[i];
        errorsBefore_[i] = errors_[i];
        apps_[i] = 0;
    }
    out.minHeap = heap_;
    out.gps = gps_;
    out.flarm = flarm_;
    seconds_ = low_ = heap_ = 0;
    sum_ = 0;
    phones_ = -1;
    rssi_ = 0;
    hasChip_ = false;
    gps_ = GpsFix{};
    flarm_ = FlarmMinute{};
}

// ---- records -----------------------------------------------------------------------

#define STAMP_BYTES 13
#define MINUTE_BYTES (STAMP_BYTES + 10 + 7 * LOG_PORT_COUNT + 4 + 13)
#define MINUTE_TAIL 9  // the FLARM values of increment 3; a record of 0.5.42 ends before it
#define EVENT_START 1
#define EVENT_RADIO 2
#define EVENT_WARNING 3
#define EVENT_FLARM_ERROR 4
#define EVENT_FLARM_VERSION 5
#define EVENT_NO_TRACK 6
#define EVENT_FLIGHT 7

static uint8_t* put(uint8_t* out, uint32_t value, int bytes) {  // low byte first
    while (bytes--) {
        *out++ = (uint8_t)value;
        value >>= 8;
    }
    return out;
}

static uint32_t get(const uint8_t*& in, int bytes) {
    uint32_t value = 0;
    for (int i = 0; i < bytes; i++) value |= (uint32_t)*in++ << (8 * i);
    return value;
}

static uint8_t* putStamp(uint8_t* out, const Stamp& s) {
    out = put(put(put(out, s.start, 2), s.upS, 4), s.utc, 4);
    for (uint8_t v : s.version) *out++ = v;
    return out;
}

size_t packMinute(const Stamp& stamp, const MinuteData& m, uint8_t* out) {
    uint8_t* p = putStamp(out, stamp);
    p = put(put(put(p, m.supplyLo, 2), m.supplyMean, 2), m.supplyHi, 2);
    p = put(put(put(put(p, m.supplyLowS, 1), (uint8_t)m.chip, 1), m.phones, 1), (uint8_t)m.rssi, 1);
    for (const PortMinute& port : m.port) p = put(put(put(p, port.bytes, 4), port.errors, 2), port.apps, 1);
    p = put(p, m.minHeap, 4);
    p = put(p, (m.gps.valid ? 1 : 0) | (m.gps.hasAlt ? 2 : 0), 1);
    p = put(put(put(put(p, (uint32_t)m.gps.lat, 4), (uint32_t)m.gps.lon, 4), (uint16_t)m.gps.alt, 2), m.gps.speed, 2);
    const FlarmMinute& f = m.flarm;  // tail: flags, aircraft received, nearest, its height, within 1 km, farthest (10 m)
    p = put(p, (f.seen ? 1 : 0) | (f.tx ? 2 : 0) | (f.power ? 4 : 0) | (f.distValid ? 8 : 0) | ((f.gps & 3) << 4), 1);
    p = put(put(put(put(p, f.rxMax, 1), f.nearestM, 2), (uint16_t)f.nearestDv, 2), f.within1km, 1);
    p = put(p, f.farthestM / 10, 2);
    return (size_t)(p - out);
}

size_t packStart(const Stamp& stamp, const char* reason, uint8_t* out) {
    uint8_t* p = putStamp(out, stamp);
    *p++ = EVENT_START;
    for (int i = 0; i < 40 && reason[i]; i++) *p++ = (uint8_t)reason[i];
    return (size_t)(p - out);
}

size_t packRadio(const Stamp& stamp, const RadioChannels& c, uint8_t* out) {
    uint8_t* p = putStamp(out, stamp);
    *p++ = EVENT_RADIO;
    return (size_t)(put(put(p, c.activeKhz, 4), c.standbyKhz, 4) - out);
}

size_t packFlarmEvent(const Stamp& stamp, const FlarmEvent& e, uint8_t* out) {
    uint8_t* p = putStamp(out, stamp);
    if (e.type == FLARM_EVENT_WARNING) {
        *p++ = EVENT_WARNING;
        p = put(put(put(p, e.level, 1), e.kind, 1), e.hasDetail ? 1 : 0, 1);
        p = put(put(put(p, (uint16_t)e.bearing, 2), e.dist, 2), (uint16_t)e.vert, 2);
    } else if (e.type == FLARM_EVENT_ERROR) {
        *p++ = EVENT_FLARM_ERROR;
        p = put(put(p, e.level, 1), e.kind, 1);
    } else {
        *p++ = EVENT_FLARM_VERSION;
        for (int i = 0; i < (int)sizeof(e.text) && e.text[i]; i++) *p++ = (uint8_t)e.text[i];
    }
    return (size_t)(p - out);
}

size_t packNoTrack(const Stamp& stamp, uint16_t count, uint8_t* out) {
    uint8_t* p = putStamp(out, stamp);
    *p++ = EVENT_NO_TRACK;
    return (size_t)(put(p, count, 2) - out);
}

size_t packFlight(const Stamp& stamp, FlightChange change, uint8_t* out) {
    uint8_t* p = putStamp(out, stamp);
    *p++ = EVENT_FLIGHT;
    return (size_t)(put(p, change, 1) - out);
}

// ---- CSV ---------------------------------------------------------------------------

const char* csvHeader(RecordKind kind) {
    if (kind == RecordKind::Minute)
        return "format,firmware,start,uptime_s,utc,supply_min_v,supply_mean_v,supply_max_v,supply_low_s,chip_c,"
               "phones_min,weakest_dbm,zander_bytes,zander_errors,zander_apps,flarm_bytes,flarm_errors,flarm_apps,"
               "radio_bytes,radio_errors,radio_apps,free_memory_min,lat,lon,gps_alt_m,speed_kmh,"
               "flarm_tx,flarm_gps,flarm_power,flarm_aircraft_max,nearest_m,nearest_dv_m,within_1km,farthest_m\n";
    return "format,firmware,start,uptime_s,utc,event,detail,active_mhz,standby_mhz\n";
}

namespace {
struct Line {  // appends to a fixed buffer; overflow gives no line
    char* out;
    size_t capacity, length = 0;
    bool full = false;

    template <typename... Args>
    void add(const char* format, Args... args) {
        if (full) return;
        const int n = snprintf(out + length, capacity - length, format, args...);
        if (n < 0 || (size_t)n >= capacity - length) full = true;
        else length += (size_t)n;
    }
};
}  // namespace

static void addUtc(Line& line, uint32_t utc) {
    if (!utc) {
        line.add("%s", ",");
        return;
    }
    const int day = (int)(utc / 86400u) + 719468;  // civil calendar from days
    const int era = day / 146097;
    const int doe = day - era * 146097;
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int mp = (5 * doy + 2) / 153;
    const int month = mp < 10 ? mp + 3 : mp - 9;
    const uint32_t s = utc % 86400u;
    line.add(",%04d-%02d-%02dT%02u:%02u:%02uZ", yoe + era * 400 + (month <= 2), month, doy - (153 * mp + 2) / 5 + 1,
             (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
}

static void addVolts(Line& line, uint32_t cv) {
    if (cv) line.add(",%u.%02u", (unsigned)(cv / 100), (unsigned)(cv % 100));
    else line.add("%s", ",");
}

static void addDegrees(Line& line, int32_t value) {  // 1e-5 degrees
    const uint32_t v = value < 0 ? (uint32_t)-(int64_t)value : (uint32_t)value;
    line.add(",%s%u.%05u", value < 0 ? "-" : "", (unsigned)(v / 100000), (unsigned)(v % 100000));
}

static void addMhz(Line& line, uint32_t khz) {
    if (khz) line.add(",%u.%03u", (unsigned)(khz / 1000), (unsigned)(khz % 1000));
    else line.add("%s", ",");
}

size_t csvRow(const Record& record, RecordKind kind, char* out, size_t capacity) {
    if (record.format != RECORD_FORMAT || record.kind != kind) return 0;
    const bool minute = kind == RecordKind::Minute;
    if (record.length < (minute ? MINUTE_BYTES : STAMP_BYTES + 1)) return 0;

    const uint8_t* in = record.payload;
    const uint32_t start = get(in, 2), upS = get(in, 4), utc = get(in, 4);
    const unsigned major = in[0], minor = in[1], patch = in[2];
    in += 3;
    Line line{out, capacity};
    line.add("%u,%u.%u.%u,%lu,%lu", record.format, major, minor, patch, (unsigned long)start, (unsigned long)upS);
    addUtc(line, utc);

    if (!minute) {
        const uint8_t type = *in++;
        if (type == EVENT_START) {
            char reason[41];
            size_t n = record.length - STAMP_BYTES - 1;
            if (n > 40) n = 40;
            for (size_t i = 0; i < n; i++) reason[i] = in[i] < 0x20 || in[i] == ',' || in[i] == '"' ? ' ' : (char)in[i];
            reason[n] = 0;
            line.add(",start,%s,,", reason);
        } else if (type == EVENT_RADIO && record.length >= STAMP_BYTES + 9) {
            line.add("%s", ",radio,");
            addMhz(line, get(in, 4));
            addMhz(line, get(in, 4));
        } else if (type == EVENT_WARNING && record.length >= STAMP_BYTES + 10) {
            const uint32_t level = get(in, 1), kind = get(in, 1), detail = get(in, 1);
            const int16_t bearing = (int16_t)get(in, 2);
            const uint32_t dist = get(in, 2);
            const int16_t vert = (int16_t)get(in, 2);
            line.add(",warning,level %lu", (unsigned long)level);
            if (kind == 3)
                line.add("%s", " type 3 obstacle");
            else if (kind >= 0x10)
                line.add(" type 0x%02lX zone", (unsigned long)kind);
            else if (detail && kind == 4)
                line.add(" type 4 advisory bearing %d deg dist %lu m dv %d m", bearing, (unsigned long)dist, vert);
            else if (detail)
                line.add(" type %lu bearing %d deg dist %lu m dv %d m", (unsigned long)kind, bearing, (unsigned long)dist, vert);
            line.add("%s", ",,");
        } else if (type == EVENT_FLARM_ERROR && record.length >= STAMP_BYTES + 3) {
            const uint32_t severity = get(in, 1), code = get(in, 1);
            line.add(",flarm_error,severity %lu code 0x%02lX,,", (unsigned long)severity, (unsigned long)code);
        } else if (type == EVENT_FLARM_VERSION) {
            char text[25];
            size_t n = record.length - STAMP_BYTES - 1;
            if (n > 24) n = 24;
            for (size_t i = 0; i < n; i++) text[i] = in[i] < 0x20 || in[i] == ',' || in[i] == '"' ? ' ' : (char)in[i];
            text[n] = 0;
            line.add(",flarm_version,%s,,", text);
        } else if (type == EVENT_NO_TRACK && record.length >= STAMP_BYTES + 3) {
            line.add(",no_track,count %lu,,", (unsigned long)get(in, 2));
        } else if (type == EVENT_FLIGHT && record.length >= STAMP_BYTES + 2) {
            line.add("%s", get(in, 1) == FLIGHT_TAKEOFF ? ",takeoff,,," : ",landing,,,");
        } else {
            return 0;
        }
    } else {
        const uint32_t lo = get(in, 2), mean = get(in, 2), hi = get(in, 2), lowS = get(in, 1);
        const int8_t chip = (int8_t)get(in, 1);
        const uint32_t phones = get(in, 1);
        const int8_t rssi = (int8_t)get(in, 1);
        addVolts(line, lo);
        addVolts(line, mean);
        addVolts(line, hi);
        line.add(",%lu", (unsigned long)lowS);
        if (chip != MINUTE_NO_CHIP) line.add(",%d", chip);
        else line.add("%s", ",");
        if (phones != 255) line.add(",%lu", (unsigned long)phones);
        else line.add("%s", ",");
        if (rssi) line.add(",%d", rssi);
        else line.add("%s", ",");
        for (int i = 0; i < LOG_PORT_COUNT; i++) {
            const uint32_t bytes = get(in, 4), errors = get(in, 2), apps = get(in, 1);
            line.add(",%lu,%lu,%lu", (unsigned long)bytes, (unsigned long)errors, (unsigned long)apps);
        }
        const uint32_t heap = get(in, 4), flags = get(in, 1);
        const int32_t lat = (int32_t)get(in, 4), lon = (int32_t)get(in, 4);
        const int16_t alt = (int16_t)get(in, 2);
        const uint32_t speed = get(in, 2);
        if (heap) line.add(",%lu", (unsigned long)heap);
        else line.add("%s", ",");
        if (flags & 1) {
            addDegrees(line, lat);
            addDegrees(line, lon);
        } else {
            line.add("%s", ",,");
        }
        if (flags & 2) line.add(",%d", alt);
        else line.add("%s", ",");
        if (flags & 1) line.add(",%u.%u", (unsigned)(speed / 10), (unsigned)(speed % 10));
        else line.add("%s", ",");
        if (record.length >= MINUTE_BYTES + MINUTE_TAIL) {
            const uint32_t fl = get(in, 1), rx = get(in, 1), nearest = get(in, 2);
            const int16_t dv = (int16_t)get(in, 2);
            const uint32_t within = get(in, 1), farthest = get(in, 2) * 10;
            if (fl & 1) {
                line.add(",%u,%u,%u,%lu", (fl & 2) ? 1u : 0u, (unsigned)((fl >> 4) & 3), (fl & 4) ? 1u : 0u, (unsigned long)rx);
                if (fl & 8) {
                    if (nearest != FLARM_NONE) line.add(",%lu,%d", (unsigned long)nearest, dv);
                    else line.add("%s", ",,");
                    line.add(",%lu", (unsigned long)within);
                    if (farthest) line.add(",%lu", (unsigned long)farthest);
                    else line.add("%s", ",");
                } else {
                    line.add("%s", ",,,,");
                }
            } else {
                line.add("%s", ",,,,,,,,");
            }
        } else {
            line.add("%s", ",,,,,,,,");  // a record written before the FLARM values
        }
    }
    line.add("%s", "\n");
    return line.full ? 0 : line.length;
}
