// Project: bench build without OTA password (BENCH_OPEN), for unattended bench tests.
// Built by `python tools/build_bridge.py bench-open`; never for the aircraft.
//
// OTA upload needs no password, and the firmware version ends in "-BENCH". The
// build also serves /api/heapdiag and /api/coredump and aborts (core dump) when the
// status task hangs, where a normal build restarts. The build counts its own operating minutes in
// NVS, across restarts and power cuts. After BENCH_REVERT_MIN it boots the other app
// slot (the image that ran before the upload) and restarts, so a forgotten bench
// build does not stay installed. An OTA upload in the meantime stops the countdown.
//
// Interface of bench.cpp (ADR-12): what bridge.ino and the status page call.
#pragma once

#include "config.h"

#ifdef BENCH_OPEN

#include "status_page.h"

void benchBegin();                    // once at start-up, after the web log is ready
void benchLoop(bool otaStarted);      // from loop()
void benchRoutes(BridgeWebServer& srv);  // the bench-only web routes of the status task

#else

void benchForget();  // normal builds: forget a bench build's countdown

#endif
