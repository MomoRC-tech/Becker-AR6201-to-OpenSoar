// Project: web log page (firmware plan step 3c, R17). ESP32 only.
//
// GET /log                  the page: a Live view and, when the saved log is available, a
//                           Saved view (the lines kept through power cuts, savedlog.h);
//                           /log#saved opens the Saved view, GET /saved redirects there
// GET /api/log?since=<seq>  newer lines as JSON, oldest first
// (the Saved view reads /api/saved from savedlog.h and the saved_log flag of /api/status)
//
// weblog.h keeps the lines. logTick() runs once per second in the status task
// and turns counters into lines (apps, data arriving, receive errors, short
// writes, memory), so the forwarding loop never formats text for them.
//
// Interface of log_page.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

void logTick();    // from the status task loop: once per second, turns counters into log lines
void logRoutes();  // GET /log and GET /api/log
