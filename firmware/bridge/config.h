/*********************************************************************************
 * config.h: build-time settings of the Wi-Fi bridge firmware
 *
 * Pins, baud rates, ports, features and the public default logins. Lines
 * marked "Project:" are this project's settings.
 * Project: baud rates, frames, ports, the network and the hotspot set here
 * are defaults; valid values stored on the ESP32 override them (settings.h).
*********************************************************************************/
#ifndef CONFIG_H
#define CONFIG_H

#include <WiFi.h>

// Project: public default logins, the same in every build and listed in
// docs/manual/user-manual.md#logins. No network is built in: set it on the
// settings page (stored on the ESP32); until then the hotspot opens at once.
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define HOTSPOT_PASSWORD "BridgeTom-setup"  // at least 8 characters (WPA2); changeable on the settings page
#define OTA_PASSWORD "BridgeTom-ota"        // OTA upload (the settings page has no login since 0.5.17)
// Project: development phase, owner decision 2026-12-07: OTA uploads need no
// password, so agents can upload unattended. Remove this line before the
// aircraft build (docs/project/open-items.md, software item 15).
#define OTA_OPEN_DEV

// Project: tools/build_bridge.py bench-open writes bridge_variant.h (ignored by Git).
#if __has_include("bridge_variant.h")
#include "bridge_variant.h"
#endif
// BENCH_OPEN (bench.h): OTA without password; boots the previous image after
// BENCH_REVERT_MIN operating minutes, counted across restarts. Bench only.
#ifdef BENCH_OPEN
#define BENCH_REVERT_MIN (8UL * 60UL)
#define BENCH_SUFFIX "-BENCH"
#else
#define BENCH_SUFFIX ""
#endif

#define SSID     WIFI_SSID      // SSID to join (or broadcast)
#define PASSWD   WIFI_PASSWORD  // wiFi password
#define HOSTNAME "wifi-bridgetom"  // hostname for DHCP, OTA and mDNS (HOSTNAME.local, 0.5.30) (Project: as the OTA loader)

#define HOTSPOT_SSID "WiFi-BridgeTom"  // Project: fallback hotspot (ADR-05)
#define HOTSPOT_CHANNEL 11  // Project: 2.4 GHz hotspot channel; 1 (the ESP32 default) shared airtime with the bench home network
#define JOIN_TIMEOUT_MS 15000         // Project: network join time

#define BUFFERSIZE 1024
#define UART_RX_BUFFER_MIN 2048  // Project: UART receive buffer per port (ESP32), holds
#define UART_RX_BUFFER_MAX 4096  // incoming bytes while the loop waits on a UART write;
                                 // about 1 s at the port's baud rate within these limits

#define VERSION "0.5.48-ESP32" BENCH_SUFFIX

#define MAX_NMEA_CLIENTS 4     // max TCP clients
#define APP_STALL_CLOSE_MS 60000UL  // Project: close a Zander/FLARM app that took no data for this long; until then it skips data (step 5)
// Project: the bridge joins the network, then opens the hotspot, and serves TCP only (upstream
// Wi-Fi modes and UDP are removed). Always built in: OTA, the status page with /api/status,
// the web log (step 3c), supply voltage (3d), chip temperature (3e), lifetime record (3f) and
// saved log (3g); their build switches are removed (owner, 2026-12-08).
#define PORT_NAMES {"Zander", "FLARM", "Becker"}  // Project: COM 0, 1, 2 on the status page
#define PORT_PROFILES {"zs1", "flarm", "ar6201"}  // Project: default device profile per COM (settings.h); baud and frame must match UART_BAUDn and SERIAL_PARAMn

#define STATIC_IP IPAddress( 10,  10,  10, 10)  // Project: static IP of the hotspot
#define NETMASK   IPAddress(255, 255, 255, 0)  // netmask of the hotspot

#define NUM_COM   3    // Zander, FLARM, Becker

/**************************  COM Port 0 *******************************/
#define UART_BAUD0 4800           // Baudrate UART0: Zander ZS1, installed in the DG200 at 4800 (S325); 19200 is only the S22 candidate
#define SERIAL_PARAM0 SERIAL_8N1  // Data/Parity/Stop UART0
#define SERIAL0_TXPIN 33          // transmit Pin UART0
#define SERIAL0_RXPIN 32          // receive Pin UART0
#define SERIAL0_TCP_PORT 10110    // TCP Port UART0
/*************************  COM Port 1 *******************************/
#define UART_BAUD1 19200            // Baudrate UART1: FLARM, candidate (S23), installed setting unknown
#define SERIAL_PARAM1 SERIAL_8N1    // Data/Parity/Stop UART1
#define SERIAL1_TXPIN 27            // transmit Pin UART1
#define SERIAL1_RXPIN 26            // receive Pin UART1
#define SERIAL1_TCP_PORT 2000       // TCP Port UART1
/*************************  COM Port 2 *******************************/
#define UART_BAUD2 9600             // Baudrate UART2         (ESP32 only): Becker, best lead (S108), installed setting unknown
#define SERIAL_PARAM2 SERIAL_8N1    // Data/Parity/Stop UART2 (ESP32 only)
#define SERIAL2_TXPIN 17            // transmit Pin UART2     (ESP32 only)
#define SERIAL2_RXPIN 16            // receive Pin UART2      (ESP32 only)
#define SERIAL2_TCP_PORT 4352       // TCP Port UART2         (ESP32 only)
/*************************  Supply voltage (Project, step 3d) *********/
#define SUPPLY_PIN 34               // ADC1 input; ADC2 is used by Wi-Fi (S121)
#define SUPPLY_DIVIDER 11.0f        // (R-V1 100 kOhm + R-V2 10 kOhm) / R-V2 (docs/hardware/power.md)
#define SUPPLY_SENSOR_FITTED 1      // default of the "sensor fitted" setting; set it off on a board without the divider
#define SUPPLY_TCP_PORT 4353        // OpenVario sentences $POV,V once per second (ADR-07)
#define SUPPLY_MIN_V 5.0f           // plausible range; outside it nothing is sent
#define SUPPLY_MAX_V 30.0f
#define SUPPLY_LOW_V 11.5f          // web log warning after SUPPLY_LOW_MS below this
#define SUPPLY_OK_V 12.0f           // and Info when it is back above this
#define SUPPLY_LOW_MS 10000UL
#define SUPPLY_HISTORY_MIN 720      // chart: one point per minute, 12 hours
/*************************  Chip temperature (Project, step 3e) ******/
#define CHIP_TEMP_WARN_C 100        // web log warning after CHIP_TEMP_WARN_MS at or above this (chip, not air); owner: covers the sensor offset
#define CHIP_TEMP_OK_C 95           // and Info when it is back below this
#define CHIP_TEMP_WARN_MS 60000UL

/**************************  DO NOT EDIT BELOW HERE **************************/
// Project: build-time checks for the Wi-Fi mode and the radio port rules
#if defined(MODE_STA) || defined(MODE_AP)
#error "MODE_STA and MODE_AP are removed; the bridge always joins the network, then opens the hotspot."
#endif
#define RADIO_COM 2  // Becker radio on UART2
#ifdef PROTOCOL_UDP
#error "UDP is removed from this firmware; the bridge serves TCP only."
#endif

// Project: `debug` writes Debug lines to the web log (weblog.h); the upstream DEBUG serial
// output is removed, UART0 serves the Zander

#endif  // CONFIG_H
