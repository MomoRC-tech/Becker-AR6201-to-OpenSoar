/*********************************************************************************
 * flight_data.h: what the flight log records (ADR-13, WP11 increments 2 and 3)
 *
 * Reads GPS time and position from the navigation data and the channels from the
 * radio's frames, sums up one minute, packs the records of record_stream.h and
 * turns them into CSV.
 *
 * No Arduino, globals or millis() in here: the caller passes the data and the
 * time. flight_log.cpp collects and stores. Host test:
 * tools/host_flight_data/flight_data_test.cpp.
*********************************************************************************/

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "flarm_data.h"
#include "record_stream.h"

#define LOG_PORT_COUNT 3  // Zander, FLARM, radio

// ---- GPS: $--RMC for time, position and speed, $--GGA for the height ---------------

struct GpsFix {
    bool valid;
    bool hasAlt;
    uint32_t utc;    // seconds since 1970
    int32_t lat;     // 1e-5 degrees, south negative
    int32_t lon;     // 1e-5 degrees, west negative
    int16_t alt;     // metres above mean sea level
    uint16_t speed;  // 0.1 km/h over ground
};

class NmeaReader {
public:
    bool feed(const uint8_t* data, size_t size);  // true: the fix has new values
    const GpsFix& fix() const { return fix_; }

private:
    bool take();

    char line_[96];
    size_t length_ = 0;  // 0: waiting for '$'
    GpsFix fix_ = {};
};

// ---- radio: the paired-channel frame (ID 22) ---------------------------------------

struct RadioChannels {
    uint32_t activeKhz;  // the channel label, 0 = not a known channel
    uint32_t standbyKhz;
};

class RadioReader {
public:
    bool feed(uint8_t byte, RadioChannels& out);  // true: this byte completed a frame

private:
    uint8_t window_[10] = {};
};

// ---- one minute --------------------------------------------------------------------

#define MINUTE_NO_CHIP (-128)

struct PortMinute {
    uint32_t bytes;   // received from the device in this minute
    uint16_t errors;  // receive errors in this minute
    uint8_t apps;     // most apps connected
};

struct MinuteData {
    uint16_t supplyLo, supplyMean, supplyHi;  // centivolts, 0 = no reading
    uint8_t supplyLowS;                       // seconds below the threshold
    int8_t chip;                              // degrees Celsius, MINUTE_NO_CHIP = no reading
    uint8_t phones;                           // fewest on the Wi-Fi
    int8_t rssi;                              // weakest signal in dBm, 0 = none
    PortMinute port[LOG_PORT_COUNT];
    uint32_t minHeap;  // 0 = not sampled
    GpsFix gps;        // the last fix of the minute
    FlarmMinute flarm;
};

class MinuteSum {
public:
    void supplySecond(float volts, float lowVolts);  // plausible readings only
    void chip(float celsius) { chip_ = celsius, hasChip_ = true; }
    void wifi(int phones, int rssi);  // phones -1: not known; rssi 0: none
    void heap(uint32_t freeBytes);
    void port(int num, uint32_t totalBytes, uint32_t totalErrors, uint32_t apps);  // counters since the start
    void gps(const GpsFix& fix) { gps_ = fix; }
    void flarm(const FlarmMinute& values) { flarm_ = values; }
    void take(MinuteData& out);  // and begin the next minute

private:
    float lo_ = 0, hi_ = 0, sum_ = 0, chip_ = 0;
    uint32_t seconds_ = 0, low_ = 0, heap_ = 0;
    int phones_ = -1, rssi_ = 0;
    bool hasChip_ = false;
    uint32_t bytes_[LOG_PORT_COUNT] = {}, errors_[LOG_PORT_COUNT] = {};          // latest counters
    uint32_t bytesBefore_[LOG_PORT_COUNT] = {}, errorsBefore_[LOG_PORT_COUNT] = {};  // at the last minute
    uint32_t apps_[LOG_PORT_COUNT] = {};
    GpsFix gps_ = {};
    FlarmMinute flarm_;
};

// ---- records and CSV ---------------------------------------------------------------

struct Stamp {
    uint16_t start;  // lifetime start number
    uint32_t upS;    // seconds since this start
    uint32_t utc;    // seconds since 1970, 0 = not known
    uint8_t version[3];
};

// Each returns the payload length; out holds RECORD_PAYLOAD_MAX bytes.
size_t packMinute(const Stamp& stamp, const MinuteData& minute, uint8_t* out);
size_t packStart(const Stamp& stamp, const char* reason, uint8_t* out);
size_t packRadio(const Stamp& stamp, const RadioChannels& channels, uint8_t* out);
size_t packFlarmEvent(const Stamp& stamp, const FlarmEvent& event, uint8_t* out);  // warning, error, version
size_t packNoTrack(const Stamp& stamp, uint16_t count, uint8_t* out);
size_t packFlight(const Stamp& stamp, FlightChange change, uint8_t* out);

const char* csvHeader(RecordKind kind);  // with line end
// One line for a record of this kind; 0 for another kind or a record it cannot read.
size_t csvRow(const Record& record, RecordKind kind, char* out, size_t capacity);
