// Project: ESP32 chip temperature (firmware plan step 3e). ESP32 only.
//
// Reads the internal temperature sensor once per second and shows the mean of the
// last 10 s on the status page, in /api/status and in the web log. Nothing else
// happens: a hot bridge keeps forwarding, because losing FLARM and radio data in
// flight is worse than running warm.
//
// On the classic ESP32 the sensor is undocumented (S131). It measures the chip,
// not the air in the housing, with an offset that differs from chip to chip, so the
// value is a trend, not an air temperature. A chip whose sensor does not work
// returns 128 (degrees Fahrenheit) at every read; that shows as "no reading".
//
// The stored offset (setting "ct", calibrated on the settings page) is subtracted from
// every shown, logged and recorded value; without one, each value is marked uncorrected.
// The high-temperature warning stays on the raw reading (CHIP_TEMP_WARN_C).
//
// One single reading at setup entry, before Wi-Fi heats the chip: the reference for
// the calibration. The status task separately maintains the live average.
//
// Interface of chiptemp.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <Arduino.h>
#include <stdint.h>

struct ChipTempSample {
    uint32_t ms;
    uint8_t raw;  // zero means no usable reading
};

extern ChipTempSample chipBootSample;  // the reading at setup entry, before Wi-Fi (chiptemp.cpp)

void chipTempCaptureBoot();      // first thing in setup(), before Wi-Fi heats the chip
void chipTempTick();             // from the status task loop every few milliseconds
void chipTempJson(String& out);  // part of /api/status
float chipTempNow();             // degrees Celsius with the offset, NAN = no reading
// For the Debug line every 60 s: "; chip 47 °C", "; chip 85 °C raw" without an offset
// (short: the line is near LOG_TEXT already), or empty without a reading.
const char* chipTempText();
