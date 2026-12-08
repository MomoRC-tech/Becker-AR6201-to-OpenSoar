// Project: settings page (firmware plan step 3a, R15). ESP32 only.
//
// GET  /settings          the page
// POST /api/settings      check and save, then restart
// POST /api/keep          keep settings that are on trial
// POST /api/reset         forget all stored settings, then restart
// POST /api/restart       restart with the stored settings
// POST /api/chip-temp/calibrate set the chip temperature offset, then restart
// POST /api/lifetime/reset start a new lifetime record (lifetime.h)
// POST /api/saved/clear   delete the saved log (savedlog.h)
//
// No login (owner decision, 0.5.17): anyone on the bridge's Wi-Fi can change settings;
// firmware uploads (OTA) keep their password. The active values come from the public /api/settings, which never sends passwords.
//
// Interface of settings_page.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <stdint.h>

#include "planned_restart.h"

// Planned restart (planned_restart.h, ADR-11): the handshake object between the two tasks.
extern PlannedRestart plannedRestart;

void restartSoon();         // status task (web handlers): the answer reaches the phone, then a planned restart
void settingsTrialCheck();  // called from the status task loop: a trial that was not kept in time goes back
void settingsRoutes();      // GET /settings and the POST routes
