// Project: flight log viewer page (ADR-13, WP11 increment 4). ESP32 only.
//
//   GET /flightlog
//
// One self-contained page (no external files), so a phone can save it and open it
// offline: it reads the two CSV downloads of flight_log.h from the bridge, or the
// saved files when it is not served by the bridge. Views: flights, traffic, what
// happened, timeline; a button clears the log on the bridge.
//
// Interface of flight_page.cpp (ADR-12).

#pragma once

void flightPageRoutes();
