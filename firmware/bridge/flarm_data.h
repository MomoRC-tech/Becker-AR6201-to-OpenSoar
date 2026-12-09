/*********************************************************************************
 * flarm_data.h: FLARM values for the flight log (ADR-13, WP11 increment 3)
 *
 * Reads copies of the FLARM data port: $PFLAU (status, warning), $PFLAA (other
 * aircraft), $PFLAE (errors) and $PFLAV (versions). It keeps minute values and
 * a few events, never an aircraft's ID, position or path. Aircraft flagged "no
 * track" (data port protocol 8 or later) are only counted, by ID in RAM.
 * Without the flag nothing is kept about other aircraft's distance or height.
 *
 * The flight tracker infers take-off and landing from the GPS ground speed.
 *
 * No Arduino, globals or millis() in here: the caller passes the data and the
 * time. Host test: tools/host_flarm_data/flarm_data_test.cpp.
*********************************************************************************/

#pragma once

#include <stddef.h>
#include <stdint.h>

#define FLARM_NONE 65535       // nearest distance: no aircraft or not known
#define FLARM_NOTRACK_MAX 32   // aircraft with "no track" counted per flight; later ones are not
#define FLARM_QUEUE 6          // events waiting for the log
#define FLARM_ADVISORY_GAP_MS 10000  // traffic advisories (AlarmType 4): at most one event this often
#define FLARM_ZONE_GAP_MS 30000      // Alert Zone (AlarmType 0x10 and up): a new visit after this long without an alarm

struct FlarmMinute {
    bool seen;        // a status sentence arrived in this minute
    bool tx;          // FLARM transmitting
    uint8_t gps;      // 0 none, 1 3D without movement, 2 3D fix
    bool power;       // supply voltage OK
    bool distValid;   // protocol 8 or later seen: aircraft values are kept
    uint8_t rxMax;    // most aircraft received
    uint16_t nearestM = FLARM_NONE;   // FLARM_NONE: none
    int16_t nearestDv;   // height difference of the nearest, metres, + above
    uint8_t within1km;   // most aircraft within 1 km in one second
    uint16_t farthestM;  // 0: none
};

enum FlarmEventType : uint8_t {
    FLARM_EVENT_WARNING = 1,
    FLARM_EVENT_ERROR = 2,
    FLARM_EVENT_VERSION = 3,
};

struct FlarmEvent {
    uint8_t type;
    uint8_t level;     // warning level or error severity
    uint8_t kind;      // alarm type or error code
    bool hasDetail;    // warning: bearing, distance and height difference are kept
    int16_t bearing;   // degrees relative to the track
    uint16_t dist;     // metres
    int16_t vert;      // metres, + above
    char text[24];     // versions: "hardware/software/obstacles"
};

class FlarmReader {
public:
    void feed(const uint8_t* data, size_t size, uint32_t nowMs);
    void settle(uint32_t nowMs);  // a warning waits briefly for its aircraft sentence
    void takeMinute(FlarmMinute& out);  // and begin the next minute
    bool nextEvent(FlarmEvent& out);
    uint16_t noTrackCount() const { return noTrackCount_; }
    void resetNoTrack() { noTrackCount_ = 0; }

private:
    void take(uint32_t nowMs);
    void status(char** f, int n, uint32_t nowMs);
    void aircraft(char** f, int n);
    void commitWarning();
    void push(const FlarmEvent& e);
    void endCycle();

    char line_[120];
    size_t length_ = 0;  // 0: waiting for '$'

    FlarmMinute minute_ = {};
    bool protocol8_ = false;  // sticky: an aircraft sentence with the flag arrived
    uint8_t cycleNear_ = 0;

    bool pending_ = false;
    uint32_t pendingAt_ = 0;
    FlarmEvent warning_ = {};
    uint8_t lastLevel_ = 0;  // level of the current aircraft or obstacle alarm; 0: none
    bool advisorySeen_ = false;
    uint32_t advisoryAt_ = 0;  // last logged traffic advisory
    bool zoneSeen_ = false;
    uint32_t zoneAt_ = 0;      // last Alert Zone alarm sentence

    uint8_t lastSeverity_ = 0, lastCode_ = 0;
    char lastVersion_[24] = {};

    FlarmEvent queue_[FLARM_QUEUE];
    uint8_t queueHead_ = 0, queueCount_ = 0;

    uint32_t noTrackIds_[FLARM_NOTRACK_MAX] = {};
    uint16_t noTrackCount_ = 0;
};

// ---- flights -----------------------------------------------------------------------

enum FlightChange : uint8_t { FLIGHT_NONE = 0, FLIGHT_TAKEOFF = 1, FLIGHT_LANDING = 2 };

// Take-off: 30 km/h or more on 3 fixes in a row. Landing: below 20 km/h for 30 s.
class FlightTracker {
public:
    FlightChange update(uint16_t speed, uint32_t upS);  // ground speed in 0.1 km/h, for each new valid fix
    bool airborne() const { return airborne_; }

private:
    bool airborne_ = false;
    uint8_t fast_ = 0;
    bool slow_ = false;
    uint32_t slowSince_ = 0;
};
