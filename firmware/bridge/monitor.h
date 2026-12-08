// Project: data monitor (firmware plan step 3b, R16). ESP32 only.
//
// Keeps the latest chunks of data per device, both directions in time order,
// while someone watches /monitor. The forwarding loop only
// copy bytes into a fixed slot under a short spinlock; the web task reads them.
// Nothing is collected when no monitor page has asked for data for 10 s.
// 0.5.21: the slots (7.3 kB since 0.5.33) are taken from the heap on the first poll and given back
// once nobody watches (monTick in the status task).
//
// Interface of monitor.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <stddef.h>
#include <stdint.h>

// The forwarding loop's hook: copies bytes into a slot while someone watches. dir: 0 = from the device, 1 = to it.
void monAdd(int num, uint8_t dir, const uint8_t* data, size_t len);
#define MON(num, dir, data, len) monAdd((num), (dir), (const uint8_t*)(data), (len))

void monTick();         // status task: slots back to the heap once nobody watches
void monitorRoutes();   // GET /monitor and GET /api/monitor
