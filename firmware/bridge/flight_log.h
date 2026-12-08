// Project: flight log (ADR-13, WP11). ESP32 only.
//
// One record a minute and events (each start, radio channel changes), kept through
// power cuts in /flog on the LittleFS partition the saved log mounts. The record
// format is in record_stream.h, the contents in flight_data.h.
//
// The forwarding loop only reads copies of the received bytes and leaves the latest
// GPS fix and radio channels behind; it never writes flash. The status task sums up,
// and appends once a minute (flash writes pause code from flash on both cores, S133).
//
//   GET  /api/flightlog/minutes.csv
//   GET  /api/flightlog/events.csv
//   POST /api/flightlog/clear
//
// Interface of flight_log.cpp (ADR-12).

#pragma once

#include <stddef.h>
#include <stdint.h>

void flightLogNav(int num, const uint8_t* data, size_t size);  // loop task: bytes from Zander (0) or FLARM (1)
void flightLogRadio(const uint8_t* data, size_t size);         // loop task: bytes from the radio

void flightLogBegin();               // status task, after savedLogBegin()
void flightLogTick();                // status task loop, except during a planned restart
void flightLogSupply(float volts);   // from supply.cpp, once per second, plausible readings only
void flightLogSaveNow();             // before a planned restart: save the part of the minute
void flightLogRoutes();
