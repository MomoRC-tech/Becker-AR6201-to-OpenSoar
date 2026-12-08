// Interface of radio_port.cpp (ADR-12): the Becker radio port, owned by one app at a time.
// What app_ports.cpp (the session adapter), the Wi-Fi events and the loop need.
#pragma once

#include <WiFi.h>

void radioStationDisconnected(WiFiEvent_t, WiFiEventInfo_t info);  // Wi-Fi event task: marks a departed owner

void closeRadioOwner(WiFiClient& owner);
bool radioOwnerReady();
bool adoptRadioOwner(WiFiClient& candidate);

void serviceRadioPort();  // loop task, once per pass
