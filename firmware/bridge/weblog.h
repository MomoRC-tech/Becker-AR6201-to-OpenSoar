// Project: web log (firmware plan step 3c, R17). ESP32 only.
//
// Lines from the whole firmware go into two ring buffers in RAM: one for
// Error, Warning and Info, one for Debug, so debug chatter cannot push out
// events. Each line is copied under a short spinlock; nothing blocks and
// nothing goes to a UART. The buffers sit in .noinit RAM, so they survive a
// restart, crash or watchdog reset (not a power cut): the next start continues
// them. log_page.h serves them on /log. Also holds what the status task's page handlers share:
// one text buffer (statusScratch) and one line batch (logTake), so each costs RAM once.
//
// Clock: the bridge has no clock of its own. The log page sends the phone's
// time with every request; the first one sets the ESP32 system time (kept
// across a software restart). Each start has one clock offset (Unix ms minus
// millis()); a line's time is its millis() plus that offset, taken under the
// lock with its sequence number, so times never run against the order. A
// correction re-dates every line of this start. Unknown times are 0.
//
//   LOGE / LOGW / LOGI / LOGD(source, printf format, ...)
//
// Interface of weblog.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#ifndef WEBLOG_H  // a named guard, so the host settings test can stub this module out
#define WEBLOG_H
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <esp_attr.h>
#include <esp_system.h>
#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>

enum LogSource : uint8_t { LOG_WIFI, LOG_PORTS, LOG_RADIO, LOG_SETTINGS, LOG_SYSTEM, LOG_SOURCES };

// One text buffer for every page handler of the status task (log, saved log, monitor). The status
// task serves one request at a time and never calls one handler from inside another, so they share it.
#define STATUS_SCRATCH_BYTES 1400
extern char statusScratch[STATUS_SCRATCH_BYTES];

extern const char* const kLogSource[LOG_SOURCES];

#define LOG_TEXT 100             // characters per line; longer lines are cut
#define LOG_EVENTS 64            // Error, Warning and Info lines kept
#define LOG_DEBUG 16             // Debug lines kept
#define LOG_MAGIC 0x4C4F4733u    // "LOG3"; change it whenever LogStore changes
#define LOG_CLOCK_VALID 1700000000UL  // system time below this (2023) is not set
#define LOG_CLOCK_SLACK_MS 2000       // a phone time this close is not applied

struct LogLine {
    uint32_t seq;  // 1, 2, 3 ... across both rings and restarts; 0 = empty
    uint32_t ms;   // millis() of its start
    uint32_t sec;  // clock time, Unix seconds UTC; 0 = not known
    uint16_t milli;
    uint8_t boot;  // start number, counts up at every start
    char level;    // 'E', 'W', 'I', 'D'
    uint8_t src;   // LogSource
    uint8_t len;
    char text[LOG_TEXT];
};

template <size_t N>
struct LogRing {
    uint32_t head;     // lines written
    uint32_t dropped;  // highest seq overwritten, 0 = none
    LogLine line[N];
};

struct LogStore {
    uint32_t magic;
    uint32_t seq;  // last seq given out
    uint8_t boot;
    LogRing<LOG_EVENTS> ev;
    LogRing<LOG_DEBUG> dbg;
};

extern LogStore logStore;  // kept across a software restart (.noinit, see weblog.cpp)
extern portMUX_TYPE logLock;
extern int64_t logClockOffset;  // Unix ms minus millis() for this start; 0 = time not known

// Lines after `cursor` up to `last`, oldest first, copied into logBatch (a few at a time, so the
// lock is never held while sending or writing). Advances `cursor`; returns the count, LOG_BATCH
// means there may be more. Without debug: only Error, Warning and Info. stopBoot >= 0: stop at
// the first line of that start. Shared batch: the status task only, one user at a time.
#define LOG_BATCH 12
extern LogLine logBatch[LOG_BATCH];
size_t logTake(uint32_t& cursor, uint32_t last, bool withDebug, int stopBoot);

void logMsg(char level, uint8_t src, const char* fmt, ...) __attribute__((format(printf, 3, 4)));

#define LOGE(src, ...) logMsg('E', (src), __VA_ARGS__)
#define LOGW(src, ...) logMsg('W', (src), __VA_ARGS__)
#define LOGI(src, ...) logMsg('I', (src), __VA_ARGS__)
#define LOGD(src, ...) logMsg('D', (src), __VA_ARGS__)

// The upstream debug prints: one Debug line per text line, source System.
// Only the bridge loop task prints through it.
class LogPrint : public Print {
   public:
    size_t write(uint8_t c) override;

   private:
    char line[LOG_TEXT];
    size_t n = 0;
};
extern LogPrint debug;

// The phone's time (Unix ms) from the log page: set the clock if it is not known
// or off by more than LOG_CLOCK_SLACK_MS, and re-date every line of this start.
void logSetClock(uint64_t phoneMs);

const char* resetText(esp_reset_reason_t r);
bool resetIsBad(esp_reset_reason_t r);  // a crash, watchdog or brownout: logged as a warning

// Wi-Fi events from the core's event task.
void logWifiEvent(arduino_event_id_t event, arduino_event_info_t info);

// First thing in setup().
void logStart();

#endif  // WEBLOG_H
