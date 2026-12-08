// Interface of app_ports.cpp (ADR-12): the app port objects, their queues, the app sessions
// of the loop task and the dial status. What the forwarding loop, the radio port and the
// web-side modules need.
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <stdint.h>

#include "app_queue.h"
#include "app_session.h"
#include "config.h"
#include "planned_restart.h"

#define DIAL_TARGETS MAX_NMEA_CLIENTS  // phones per port, within the app limit
static_assert(DIAL_TARGETS == SESSION_TARGETS, "app_session.h: SESSION_TARGETS");
#define DIAL_SUPPLY NUM_COM  // status page index of the voltage port's dial entries
#define DIAL_PORTS (NUM_COM + 1)

extern HardwareSerial* COM[NUM_COM];
extern WiFiServer* server[NUM_COM];
extern WiFiClient TCPClient[NUM_COM][MAX_NMEA_CLIENTS];
extern uint8_t ioBuf[BUFFERSIZE];  // the loop task's transfer buffer between the UARTs and the apps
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

// The app session of the loop task: Zander, FLARM and Becker (the status task has its own).
extern AppSession loopSession;

bool appKeepalive(WiFiClient& c);
bool dialledSetup(int fd, WiFiClient& session);  // False: the caller closes it.
void lastPhoneLoad();                            // setup: the phone to dial in network mode
void lastPhonePersistTick();                     // status task
void publishDialStatus(const AppSession& session, int first, int count);
void dialJson(String& out, int p);

// Per-app queues: one is taken from the heap only while its app is connected.
extern AppQueue* appQueues[NUM_COM][MAX_NMEA_CLIENTS];
bool openAppQueue(int num, int cln);  // False when the heap has no room for the queue.
void freeAppQueue(int num, int cln);
bool flushAppQueue(WiFiClient& client, int num, int cln, int& errorOut, bool memoryLow = false);
void serviceNavApps(int num);  // Zander and FLARM: send queued data, close dead apps

// Forwarding hot path (once per packet read from a UART): inline, so the loop keeps them
// as before the split.
// Adds data to the app's queue (Becker: plain cut). Returns the number of bytes that did not fit.
inline size_t queueForApp(int num, int cln, const uint8_t* data, size_t size) {
    AppQueue* q = appQueues[num][cln];
    return q ? q->push(data, size, millis()) : size;
}

// Zander and FLARM: an app that falls behind skips whole lines (AppQueue::pushNav).
// Returns the number of bytes dropped.
inline size_t queueNavForApp(int num, int cln, const uint8_t* data, size_t size) {
    AppQueue* q = appQueues[num][cln];
    return q ? q->pushNav(data, size, millis()) : size;
}
