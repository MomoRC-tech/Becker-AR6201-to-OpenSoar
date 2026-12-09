// Project: FLARM values for the flight log (ADR-13). Definitions of flarm_data.h.

#include "flarm_data.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

// ---- sentences ---------------------------------------------------------------------

void FlarmReader::feed(const uint8_t* data, size_t size, uint32_t nowMs) {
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
            take(nowMs);
            length_ = 0;
        } else if (length_ < sizeof(line_) - 1) {
            line_[length_++] = c;
        } else {
            length_ = 0;  // too long for a FLARM sentence
        }
    }
}

// A complete line without '$' and line end.
void FlarmReader::take(uint32_t nowMs) {
    if (length_ < 8 || line_[length_ - 3] != '*') return;
    uint8_t sum = 0;
    for (size_t i = 0; i < length_ - 3; i++) sum ^= (uint8_t)line_[i];
    const int high = hexDigit(line_[length_ - 2]), low = hexDigit(line_[length_ - 1]);
    if (high < 0 || low < 0 || sum != high * 16 + low) return;
    line_[length_ - 3] = 0;

    char* field[20];
    int n = 0;
    field[n++] = line_;
    for (char* p = line_; *p && n < 20; p++)
        if (*p == ',') {
            *p = 0;
            field[n++] = p + 1;
        }
    if (strcmp(field[0], "PFLAU") == 0) status(field, n, nowMs);
    else if (strcmp(field[0], "PFLAA") == 0) aircraft(field, n);
    else if (strcmp(field[0], "PFLAE") == 0 && n >= 4) {
        const int severity = atoi(field[2]);
        const int code = (int)strtol(field[3], nullptr, 16);
        if (severity < 2) {
            lastSeverity_ = 0;  // cleared (or not worth a record): the same fault is new again
            return;
        }
        if (severity == lastSeverity_ && code == lastCode_) return;
        lastSeverity_ = (uint8_t)severity;
        lastCode_ = (uint8_t)code;
        FlarmEvent e = {};
        e.type = FLARM_EVENT_ERROR;
        e.level = (uint8_t)severity;
        e.kind = (uint8_t)code;
        push(e);
    } else if (strcmp(field[0], "PFLAV") == 0 && n >= 5) {
        FlarmEvent e = {};
        e.type = FLARM_EVENT_VERSION;
        snprintf(e.text, sizeof(e.text), "%s/%s/%s", field[2], field[3], field[4]);
        for (char* p = e.text; *p; p++)
            if (*p < 0x20 || *p == ',' || *p == '"') *p = ' ';
        if (strcmp(e.text, lastVersion_) == 0) return;
        strcpy(lastVersion_, e.text);
        push(e);
    }
}

// $PFLAU,<RX>,<TX>,<GPS>,<Power>,<AlarmLevel>,<Bearing>,<AlarmType>,<Vertical>,<Distance>[,<ID>]
void FlarmReader::status(char** f, int n, uint32_t nowMs) {
    if (n < 10) return;
    endCycle();
    commitWarning();
    minute_.seen = true;
    minute_.tx = atoi(f[2]) != 0;
    minute_.gps = (uint8_t)atoi(f[3]);
    minute_.power = atoi(f[4]) != 0;
    const int rx = atoi(f[1]);
    if (rx > minute_.rxMax) minute_.rxMax = (uint8_t)(rx > 255 ? 255 : rx);

    const int level = atoi(f[5]);
    if (level < 1) {
        lastLevel_ = 0;
        return;
    }
    // AlarmType is hexadecimal: 2 aircraft, 3 obstacle, 4 traffic advisory, 0x10..0xFF Alert Zone
    const long kind = strtol(f[7], nullptr, 16);
    const bool advisory = kind == 4;
    const bool zone = kind >= 0x10;
    if (advisory) {
        lastLevel_ = 0;  // no aircraft alarm is current
        if (advisorySeen_ && nowMs - advisoryAt_ < FLARM_ADVISORY_GAP_MS) return;
        advisorySeen_ = true;
        advisoryAt_ = nowMs;
    } else if (zone) {
        lastLevel_ = 0;
        const bool sameVisit = zoneSeen_ && nowMs - zoneAt_ < FLARM_ZONE_GAP_MS;
        zoneSeen_ = true;
        zoneAt_ = nowMs;  // each zone sentence extends the visit
        if (sameVisit) return;
    } else {
        if (level <= lastLevel_) return;  // the same warning, each second
        lastLevel_ = (uint8_t)level;
    }
    warning_ = {};
    warning_.type = FLARM_EVENT_WARNING;
    warning_.level = (uint8_t)level;
    warning_.kind = (uint8_t)(kind > 255 ? 255 : kind < 0 ? 0 : kind);
    if (kind != 3 && !zone) {  // obstacle and zone: bearing, vertical and distance are 0 and not kept
        warning_.bearing = (int16_t)atoi(f[6]);
        warning_.vert = (int16_t)atoi(f[8]);
        const long dist = atol(f[9]);
        warning_.dist = (uint16_t)(dist < 0 ? 0 : dist > 65535 ? 65535 : dist);
    }
    warning_.hasDetail = protocol8_;  // unknown flag: time and level only
    pending_ = true;
    pendingAt_ = nowMs;
}

// $PFLAA,<AlarmLevel>,<North>,<East>,<Vertical>,<IDType>,<ID>,<Track>,<TurnRate>,<Speed>,<Climb>,<Type>[,<NoTrack>,...]
void FlarmReader::aircraft(char** f, int n) {
    if (n < 7) return;
    const bool hasFlag = n >= 13 && f[12][0];
    if (hasFlag) {
        protocol8_ = true;
        minute_.distValid = true;
    }
    const bool flagged = hasFlag && atoi(f[12]) == 1;
    if (pending_ && atoi(f[1]) > 0 && (flagged || !hasFlag)) warning_.hasDetail = false;

    if (flagged) {
        const uint32_t id = (uint32_t)strtoul(f[6], nullptr, 16);
        for (uint16_t i = 0; i < noTrackCount_; i++)
            if (noTrackIds_[i] == id) return;
        if (noTrackCount_ < FLARM_NOTRACK_MAX) noTrackIds_[noTrackCount_++] = id;
        return;
    }
    if (!hasFlag || !f[2][0] || !f[3][0] || !f[4][0]) return;

    const double north = atof(f[2]), east = atof(f[3]);
    const double d = sqrt(north * north + east * east);
    const uint16_t dist = d >= 65534.0 ? 65534 : (uint16_t)(d + 0.5);
    const int vert = atoi(f[4]);
    if (dist < minute_.nearestM) {
        minute_.nearestM = dist;
        minute_.nearestDv = (int16_t)(vert > 32767 ? 32767 : vert < -32768 ? -32768 : vert);
    }
    if (dist > minute_.farthestM) minute_.farthestM = dist;
    if (dist <= 1000 && cycleNear_ < 255) cycleNear_++;
}

void FlarmReader::endCycle() {
    if (cycleNear_ > minute_.within1km) minute_.within1km = cycleNear_;
    cycleNear_ = 0;
}

// ---- warnings and events -----------------------------------------------------------

void FlarmReader::commitWarning() {
    if (!pending_) return;
    pending_ = false;
    push(warning_);
}

void FlarmReader::settle(uint32_t nowMs) {
    if (pending_ && nowMs - pendingAt_ >= 500) commitWarning();
}

void FlarmReader::push(const FlarmEvent& e) {
    if (queueCount_ == FLARM_QUEUE) return;  // the log is not keeping up: this one is lost
    queue_[(queueHead_ + queueCount_++) % FLARM_QUEUE] = e;
}

bool FlarmReader::nextEvent(FlarmEvent& out) {
    if (!queueCount_) return false;
    out = queue_[queueHead_];
    queueHead_ = (uint8_t)((queueHead_ + 1) % FLARM_QUEUE);
    queueCount_--;
    return true;
}

void FlarmReader::takeMinute(FlarmMinute& out) {
    endCycle();
    out = minute_;
    minute_ = FlarmMinute{};
    minute_.distValid = protocol8_;
}

// ---- flights -----------------------------------------------------------------------

FlightChange FlightTracker::update(uint16_t speed, uint32_t upS) {
    if (!airborne_) {
        fast_ = speed >= 300 ? (uint8_t)(fast_ + 1) : 0;
        if (fast_ < 3) return FLIGHT_NONE;
        airborne_ = true;
        slow_ = false;
        return FLIGHT_TAKEOFF;
    }
    if (speed >= 200) {
        slow_ = false;
        return FLIGHT_NONE;
    }
    if (!slow_) {
        slow_ = true;
        slowSince_ = upS;
    }
    if (upS - slowSince_ < 30) return FLIGHT_NONE;
    airborne_ = false;
    fast_ = 0;
    slow_ = false;
    return FLIGHT_LANDING;
}
