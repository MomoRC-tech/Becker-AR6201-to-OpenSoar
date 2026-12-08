// Interface of the app ports and dial status (ADR-12): what the web-side modules need from
// bridge.ino. Minimal: the definitions are still in bridge.ino until increment c moves them
// into app_ports.cpp (and radio_port.cpp, nav_scan.cpp).
#pragma once

#include <Arduino.h>
#include <WiFiClient.h>
#include <stdint.h>

#include "app_session.h"
#include "config.h"
#include "planned_restart.h"

#define DIAL_TARGETS MAX_NMEA_CLIENTS  // phones per port, within the app limit
static_assert(DIAL_TARGETS == SESSION_TARGETS, "app_session.h: SESSION_TARGETS");
#define DIAL_SUPPLY NUM_COM  // status page index of the voltage port's dial entries
#define DIAL_PORTS (NUM_COM + 1)

extern HardwareSerial* COM[NUM_COM];
extern SessionShared appSessions;  // what crosses the loop task and the status task

// The network of the app sessions (app_session.h): lwIP sockets and the Wi-Fi functions.
struct BridgeNet : SessionNet {
    bool hotspot() override;
    bool joined() override;
    uint32_t ownIp() override;
    uint32_t gatewayIp() override;
    uint32_t hotspotIp() override;
    uint32_t hotspotMask() override;
    uint32_t phoneSetting() override;
    int stations(uint32_t* ips, int max) override;
    int connectStart(uint32_t ip, uint16_t port, int& error) override;
    ConnectState connectPoll(int fd, int& error) override;
    void connectClose(int fd) override;
    void log(char level, const char* line) override;
};
extern BridgeNet bridgeNet;

// The loop task's part of a planned restart (planned_restart.h calls it once).
struct NavRestartSide : RestartSide {
    int closeApps() override;
};
extern NavRestartSide navRestartSide;

bool appKeepalive(WiFiClient& c);
bool dialledSetup(int fd, WiFiClient& session);  // False: the caller closes it.
void lastPhonePersistTick();                     // status task
void publishDialStatus(const AppSession& session, int first, int count);
void dialJson(String& out, int p);
