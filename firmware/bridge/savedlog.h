// Project: saved log (firmware plan step 3g). ESP32 only.
//
// Errors, warnings and one line per start, kept through power cuts in a file on
// the flash file system (LittleFS on the "spiffs" partition). The web log
// keeps everything in RAM until power off; this file keeps what matters after
// switch-off. At most every 10 s the status task copies new Error and Warning
// lines from the web log and appends them in one write. Lines written just
// before a crash or restart are still in RAM at the next start and are saved then.
//
// File /saved.log, one line each, tab-separated: start number (lifetime record),
// clock time in Unix ms (0 = not known), ms since that start, level, source,
// message. Above SAVED_MAX_BYTES it becomes /saved.old and the older one is
// deleted, so the two files stay below about 64 kB.
//
// Flash writes pause code from flash on both cores (S133): only the status task
// writes, and at most once every 10 s.
//
//   GET  /saved              redirect to /log#saved (the Saved view of the log page, log_page.h)
//   GET  /api/saved          both files as text, oldest line first
//   POST /api/saved/clear    delete both (settings_page.h)
//
// Interface of savedlog.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <Arduino.h>

void savedLogBegin();         // once, in the status task after lifetimeBegin()
void savedLogTick();          // from the status task loop every few milliseconds
void savedClear();            // settings page: delete both files
bool savedFsReady();          // the file system is mounted (flight_log.cpp uses it too)
void savedJson(String& out);  // part of /api/status
void savedRoutes();           // GET /saved and GET /api/saved
