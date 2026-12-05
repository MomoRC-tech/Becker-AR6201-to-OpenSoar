// Bridge Wi-Fi settings record, read only by the BLE Stage 1a test sketch.
#pragma once

#include <IPAddress.h>
#include <cstdint>

// Record layout of firmware/bridge/settings.h, format 3 (0.5.23 and later): NVS
// namespace "bridge-state", blob "state". Override bit i = item i of kSettings.

struct BridgePort {
    char profile[8];
    uint32_t baud;
    char frame[4];
    uint16_t tcpPort;
};
struct BridgeValues {
    BridgePort port[3];
    char netSsid[33];
    char netPass[64];
    uint16_t joinSeconds;
    char hotspotSsid[33];
    char hotspotPass[64];
    uint32_t hotspotIp;
    uint8_t supplySensor;
    uint16_t supplyCal;
    uint16_t supplyTcp;
    int16_t chipTempOffset;
    uint32_t phoneIp;
};
struct BridgeSnapshot {
    uint32_t overrides;
    BridgeValues values;
};
struct BridgeState {
    uint32_t version;
    uint8_t trial;
    uint8_t boots;
    uint16_t reserved;
    BridgeSnapshot active;
    BridgeSnapshot previous;
};
static_assert(sizeof(BridgeValues) == 276 && sizeof(BridgeState) == 568, "bridge settings record layout");
enum { BIT_NS = 12, BIT_NP, BIT_NJ, BIT_HS, BIT_HP, BIT_HA };

struct WifiSettings {
    char netSsid[33] = "";
    char netPass[64] = "";
    uint16_t joinSeconds = 15;
    char hotspotSsid[33] = "WiFi-BridgeTom";
    char hotspotPass[64] = "BridgeTom-setup";
    uint32_t hotspotIp = (uint32_t)IPAddress(10, 10, 10, 10);
};
