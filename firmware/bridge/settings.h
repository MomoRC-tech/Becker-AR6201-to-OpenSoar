// Project: settings stored on the ESP32 (firmware plan step 3a, R15). ESP32 only.
//
// The values in config.h are the defaults. The NVS namespace "bridge-state"
// holds settings changed on the settings page, as one record (format 3, key
// "state"). At start-up every stored value is checked; an invalid one falls
// back to its default and is marked, so a bad entry can never stop the bridge.
//
// The table kSettings drives loading, display and the settings page.
// Interface of settings.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "config.h"

enum SettingOrigin : uint8_t { ORIGIN_DEFAULT, ORIGIN_STORED, ORIGIN_INVALID };
enum SettingType : uint8_t { T_PROFILE, T_BAUD, T_FRAME, T_TCP, T_SSID, T_NETPASS, T_APPASS, T_SECONDS, T_IP, T_FLAG, T_CAL, T_NETSSID, T_OFFSET, T_PHONE };  // T_NETSSID: may be empty (no network); T_OFFSET: tenths of a degree; T_PHONE: address or 0 = automatic

// ---- device profiles (WP9) ------------------------------------------------------
// A profile fills in the baud rate and frame of one instrument. It is offered only on
// ports whose wiring fits its electrical interface. "custom" keeps manual values.
// Preset values are the current candidates (config.h comments, sources S22, S23, S108);
// the installed instrument settings are still to be confirmed.

enum PortLink : uint8_t { LINK_RS232_IN, LINK_RS422_BOTH };  // electrical interface of a port

const char* linkText(PortLink l);

struct DeviceProfile {
    const char* id;  // stored value, at most 7 characters
    const char* name;
    PortLink link;
    uint32_t baud;
    const char* frame;
};

#define PROFILE_CUSTOM "custom"
static constexpr size_t kProfileCount = 3;
extern const DeviceProfile kProfiles[kProfileCount];

// Wiring of each port, see kPortLink in settings.cpp.
extern const PortLink kPortLink[NUM_COM];

struct PortSettings {
    char profile[8];  // device profile id or "custom"
    uint32_t baud;
    char frame[4];  // data bits, parity, stop bits, for example "8N1"
    uint16_t tcpPort;
};

struct BridgeSettings {
    PortSettings port[NUM_COM];
    char netSsid[33];      // network to join
    char netPass[64];      // empty = open network
    uint16_t joinSeconds;  // network join time before the hotspot opens
    char hotspotSsid[33];
    char hotspotPass[64];
    uint32_t hotspotIp;    // IPAddress as uint32_t
    uint8_t supplySensor;  // Project (step 3d): 1 = voltage divider fitted on SUPPLY_PIN
    uint16_t supplyCal;    // calibration factor in thousandths, 1000 = 1.000
    uint16_t supplyTcp;    // TCP port of the OpenVario voltage sentences
    int16_t chipTempOffset;  // Project (step 3e): chip sensor reads this much too high, tenths of a degree C; former padding
    uint32_t phoneIp;        // Project (step 4a, 0.5.23): network mode, the phone the bridge dials; 0 = automatic (record format 3)
};

extern BridgeSettings settings;  // active values, fixed after settingsLoad()
extern bool settingsFormatMismatch;

// Trial (confirm or revert): Wi-Fi, hotspot and port changes apply after a restart
// and must be kept on the settings page within SETTINGS_TRIAL_MS, otherwise the
// previous values come back from the saved snapshot.
#define SETTINGS_TRIAL_MS (10UL * 60UL * 1000UL)
#define SETTINGS_TRIAL_BOOTS 3  // starts without Keep before the backup is restored at once
extern bool settingsTrial;  // this start runs on settings that are not yet kept

struct SettingItem {
    const char* key;  // NVS key, at most 15 characters
    SettingType type;
    void* value;
    SettingOrigin origin;
};

static constexpr size_t kSettingCount = 23;
extern SettingItem kSettings[kSettingCount];  // table in settings.cpp: new items go at the end

// ---- serial frame: "8N1" <-> Arduino-ESP32 config code -----------------------

static constexpr uint32_t frameCode(int data, char parity, int stop) {
    return 0x8000010u | (uint32_t(data - 5) << 2) | (stop == 2 ? 0x20u : 0u) |
           (parity == 'E' ? 2u : parity == 'O' ? 3u : 0u);
}
uint32_t settingsFrameCode(int num);

// ---- checks ------------------------------------------------------------------

// Scan order after the current setting and hardware estimate (ZS1 rates first).
static constexpr uint32_t kSerialRates[] = {4800, 19200, 9600, 38400, 57600, 115200, 230400, 2400, 1200};

bool validIp(uint32_t raw);
// A profile fits a port if its interface matches the port's wiring; Custom fits every port.
bool profileFits(const char* id, int portNum);
// Check one value of the given type at v; portNum is -1 for values that belong to no port.
bool validAt(SettingType type, const void* v, int portNum);

// The group a value belongs to when it belongs to no port: "Wi-Fi", "Supply voltage" or "Chip temperature".
bool supplyKey(const SettingItem& s);
bool chipKey(const SettingItem& s);
int portOf(const SettingItem& s);  // port number for per-port keys, -1 otherwise
// A preset whose baud or frame was edited by hand becomes Custom. Returns the ports changed.
int profilesMatchValues(BridgeSettings& b);

// ---- display -------------------------------------------------------------------

bool settingSecret(const SettingItem& s);
// Short name of the value, without the port: "baud", "TCP port", "network" ...
const char* settingName(const SettingItem& s);
const char* settingOriginText(SettingOrigin o);
// Active value as text; secrets are never written out.
void settingValueText(const SettingItem& s, char* out, size_t n);

// ---- defaults and loading ----------------------------------------------------

void fillDefaults(BridgeSettings& out);
size_t valueSize(SettingType t);

// TCP ports in use: the device ports, then the supply voltage port (index NUM_COM).
#define TCP_LISTENERS (NUM_COM + 1)
uint16_t& tcpPortOf(BridgeSettings& b, int i);

// ---- storing (settings page) --------------------------------------------------------

// Further starts that keep a trial running: each start without Keep, also one from
// the Restart button, counts towards SETTINGS_TRIAL_BOOTS.
unsigned settingsTrialStartsLeft();
bool settingsKeep();
bool settingsRevert();
bool settingsReset();
bool settingsSave(const BridgeSettings& cand, bool& trial);
void settingsLoad();
