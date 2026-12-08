// Project: lifetime record (firmware plan step 3f). ESP32 only.
//
// Keeps a few values through power cuts, in NVS (namespace "lifetime", one blob):
// starts, operating time, the highest chip temperature and the lowest supply
// voltage, each with the operating time and, if the clock is known, the date it
// happened. Settings reset does not touch it; it has its own reset.
//
// Flash writes are rare and run in the status task: one at every start, then every
// 10 min, and at most once a minute while a new extreme is being set. While the
// flash is written, both cores pause code from flash and the UART interrupt waits
// (S133), so the forwarding loop must never write here.
//
// Interface of lifetime.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <Arduino.h>
#include <stdint.h>

struct LifeRecord {
    uint32_t version;
    uint32_t starts;
    uint32_t upS;          // operating seconds
    uint32_t sinceUnix;    // when the record was reset; 0 = not known
    int16_t maxChipDeci;   // tenths of a degree C; LIFE_NONE_T = none
    uint16_t minSupplyCv;  // centivolts; 0 = none
    uint32_t maxChipUpS, maxChipUnix;
    uint32_t minSupplyUpS, minSupplyUnix;
};

extern LifeRecord life;  // the values now; operating time counted up to lifeUpAt (lifetime.cpp)

void lifetimeBegin();         // once, at the start of the status task
void lifetimeChip(float c);   // from chiptemp.cpp, with each 1 min mean from 2 min after the start
void lifetimeSupply(float v);  // from supply.cpp, once per second; NAN = no plausible reading
void lifetimeTick();          // from the status task loop every few milliseconds
void lifetimeSaveNow();       // before a restart by the firmware, so no operating time is lost
void lifetimeReset();         // settings page: start a new record
void lifetimeJson(String& out);  // part of /api/status
