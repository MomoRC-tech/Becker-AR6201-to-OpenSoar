// The bridge loop owns the UART. The settings task submits commands and reads snapshots.
// Interface of nav_scan.cpp (ADR-12): what the web side and the loop need.
#pragma once

#include <atomic>
#include <stdint.h>

#include "nav_sentences.h"

#define NAV_DETECTION

enum class NavState { Idle, Listening, Measuring, Found, Quiet, Undecoded, Cancelled };
struct NavResult {
    unsigned id = 0;
    int port = -1;
    NavState state = NavState::Idle;
    uint32_t baud = 0;
    char frame[4] = "";
    NavEvidence counts;
};

extern std::atomic<int> navPort;
extern std::atomic<bool> navCancel, navRxError;

NavResult navSnapshot();

// Called only from the single HTTP task. Publish the port last, when the request is ready.
unsigned navStart(int port);

// From the loop task, once per pass while navPort names the port: the scan reads that UART.
void navScanTick(int port);
