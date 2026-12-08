// Project: supply voltage (firmware plan step 3d, R18, ADR-07). ESP32 only.
//
// Measures the 12 V input through the divider on SUPPLY_PIN (docs/hardware/power.md),
// sends it to OpenSoar as an OpenVario sentence "$POV,V,12.62*hh" once per second on
// its own TCP port, keeps one point per minute (lowest, mean, highest) for the chart
// on the status page, and writes low-voltage lines to the web log.
//
// Everything here runs in the status task (core 0, low priority): reading the ADC,
// the TCP port and the web routes. The forwarding loop is not touched, and the
// forwarded device ports never carry these sentences.
//
// The minute points sit in .noinit RAM like the web log, so the chart keeps the
// whole time the bridge is on through a restart (not a power cut).
//
// Interface of supply.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <Arduino.h>

#include "planned_restart.h"

// The status task's part of a planned restart (planned_restart.h calls it once): the voltage
// port's apps, then the lifetime counters, so no operating time is lost.
struct StatusRestartSide : RestartSide {
    int closeApps() override;
    void save() override;
};
extern StatusRestartSide statusRestartSide;

void supplyBegin();                 // once, at the start of the status task
void supplyTick();                  // from the status task loop every few milliseconds, except during a planned restart
void supplyRoutes();                // GET /api/supply
void supplyStatusJson(String& out);  // part of /api/status
