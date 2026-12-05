// Project: saved log (firmware plan step 3g). ESP32 only.
//
// Errors, warnings and one line per start, kept through power cuts in a file on
// the flash file system (LittleFS on the 128 kB "spiffs" partition). The web log
// keeps everything in RAM until power off; this file keeps what matters after
// switch-off. At most every 10 s the status task copies new Error and Warning
// lines from the web log and appends them in one write. Lines written just
// before a crash or restart are still in RAM at the next start and are saved then.
//
// File /saved.log, one line each, tab-separated: start number (lifetime record),
// clock time in Unix ms (0 = not known), ms since that start, level, source,
// message. Above SAVED_MAX_BYTES it becomes /saved.old and the older one is
// deleted, so the two files stay below about 64 kB.
//
// Flash writes pause code from flash on both cores (S133): only the status task
// writes, and at most once every 10 s.
//
//   GET  /saved              redirect to /log#saved (the Saved view of the log page, log_page.h)
//   GET  /api/saved          both files as text, oldest line first
//   POST /api/saved/clear    delete both (settings_page.h)
//
// Included by status_page.h after lifetime.h, before settings_page.h.

#pragma once

#ifdef SAVED_LOG

#include <LittleFS.h>
#include <esp_attr.h>
#include <esp_log.h>
#include <esp_system.h>

#define SAVED_FILE "/saved.log"
#define SAVED_OLD "/saved.old"
#define SAVED_MAX_BYTES 32768
#define SAVED_EVERY_MS 10000UL
#define SAVED_MAGIC 0x53564C31u  // "SVL1"

struct SavedMark {  // .noinit: what was saved, kept through a restart (not a power cut)
    uint32_t magic;
    uint32_t seq;  // the last web log line looked at
};
static __NOINIT_ATTR SavedMark savedMark;
static bool savedReady = false;  // file system mounted

static uint32_t savedStartOf(uint8_t boot) {  // lifetime start number of a web log start
    const uint8_t back = (uint8_t)(logStore.boot - boot);
    return life.starts > back ? life.starts - back : 0;
}

static void savedRotate() {
    File f = LittleFS.open(SAVED_FILE, "r");
    const size_t size = f ? f.size() : 0;
    if (f) f.close();
    if (size < SAVED_MAX_BYTES) return;
    LittleFS.remove(SAVED_OLD);
    LittleFS.rename(SAVED_FILE, SAVED_OLD);
}

static void savedPutLine(File& f, uint32_t start, uint64_t unixMs, uint32_t ms, char level, uint8_t src, const char* text,
                         size_t len) {
    char head[64];
    const int n = snprintf(head, sizeof(head), "%lu\t%llu\t%lu\t%c\t%s\t", (unsigned long)start, (unsigned long long)unixMs,
                           (unsigned long)ms, level, kLogSource[src]);
    f.write((const uint8_t*)head, n);
    for (size_t i = 0; i < len; i++) {
        const char c = text[i];
        f.write((uint8_t)(c == '\t' || c == '\n' || c == '\r' ? ' ' : c));
    }
    f.write((uint8_t)'\n');
}

// Append the Error and Warning lines after savedMark.seq. oldOnly: only lines of
// earlier starts, before this start's own line is written.
static void savedFlush(bool oldOnly) {
    uint32_t last, dropped;
    uint8_t boot;
    portENTER_CRITICAL(&logLock);
    last = logStore.seq;
    dropped = logStore.ev.dropped;
    boot = logStore.boot;
    portEXIT_CRITICAL(&logLock);
    if (savedMark.seq > last) savedMark.seq = 0;
    if (savedMark.seq == last) return;

    File f;
    uint32_t cursor = savedMark.seq;
    if (dropped > cursor) {  // lines were overwritten in RAM before this could save them
        savedRotate();
        f = LittleFS.open(SAVED_FILE, "a");
        if (!f) return;
        const char* t = "Some lines were overwritten before they were saved";
        savedPutLine(f, life.starts, 0, millis(), 'W', LOG_SYSTEM, t, strlen(t));
    }
    for (;;) {
        const size_t count = logTake(cursor, last, false, oldOnly ? boot : -1);
        for (size_t i = 0; i < count; i++) {
            const LogLine& l = logBatch[i];
            if (l.level != 'E' && l.level != 'W') continue;
            if (!f) {
                savedRotate();
                f = LittleFS.open(SAVED_FILE, "a");
                if (!f) return;  // try again next time
            }
            const uint64_t unixMs = l.sec ? (uint64_t)l.sec * 1000ULL + l.milli : 0;
            savedPutLine(f, savedStartOf(l.boot), unixMs, l.ms, l.level, l.src, l.text, l.len);
        }
        if (count < LOG_BATCH) break;
    }
    if (f) f.close();
    savedMark.seq = cursor;
}

// Once, in the status task after lifetimeBegin(): mount, save what the last start
// left in RAM, then this start's line.
static void savedLogBegin() {
    if (esp_reset_reason() == ESP_RST_POWERON || savedMark.magic != SAVED_MAGIC) {
        savedMark.magic = SAVED_MAGIC;
        savedMark.seq = 0;
    }
    esp_log_level_set("esp_littlefs", ESP_LOG_NONE);  // an unformatted partition is expected on first use
    bool ok = LittleFS.begin(false, "/littlefs", 4, "spiffs");
    esp_log_level_set("esp_littlefs", ESP_LOG_ERROR);
    if (!ok) {
        LOGI(LOG_SYSTEM, "Saved log: formatting the file system (first use)");
        ok = LittleFS.format() && LittleFS.begin(false, "/littlefs", 4, "spiffs");
    }
    if (!ok) {
        LOGW(LOG_SYSTEM, "Saved log: file system not available, nothing is kept through a power cut");
        return;
    }
    savedReady = true;
    savedFlush(true);
    const esp_reset_reason_t r = esp_reset_reason();
    char t[LOG_TEXT];
    const int n = snprintf(t, sizeof(t), "Start, firmware %s, reset: %s", VERSION, resetText(r));
    savedRotate();
    File f = LittleFS.open(SAVED_FILE, "a");
    if (f) {
        const time_t now = time(nullptr);
        const uint64_t unixMs = now >= (time_t)LOG_CLOCK_VALID ? (uint64_t)now * 1000ULL : 0;
        savedPutLine(f, life.starts, unixMs, millis(), resetIsBad(r) ? 'W' : 'I', LOG_SYSTEM, t, n);
        f.close();
    }
}

// 0.5.10: every append goes through here, so flash writes (which stall the UART receive
// interrupt, S133) stay at most one per SAVED_EVERY_MS, whatever a client requests.
static void savedFlushIfDue() {
    static uint32_t at = 0;
    if (millis() - at < SAVED_EVERY_MS) return;
    at = millis();
    savedFlush(false);
}

// Called from the status task loop every few milliseconds.
static void savedLogTick() {
    if (!savedReady) return;
    savedFlushIfDue();
}

static void savedClear() {
    if (!savedReady) return;
    LittleFS.remove(SAVED_OLD);
    LittleFS.remove(SAVED_FILE);
    LOGI(LOG_SETTINGS, "Saved log cleared");
}

// Part of /api/status.
static void savedJson(String& out) { out += savedReady ? ",\"saved_log\":{\"ready\":true}" : ",\"saved_log\":{\"ready\":false}"; }

static void savedSendFile(const char* path, char* buf, size_t cap) {
    File f = LittleFS.open(path, "r");
    if (!f) return;
    size_t n;
    while ((n = f.read((uint8_t*)buf, cap)) > 0) statusServer.sendContent(buf, n);
    f.close();
}

// /api/saved: "# used <bytes> of <bytes>" first, then the lines, oldest first.
static void savedSend() {
    statusServer.sendHeader("Cache-Control", "no-store");
    if (!savedReady) {
        statusServer.send(503, "text/plain", "# not available\n");
        return;
    }
    savedFlushIfDue();  // lines from the last few seconds may follow on the next request
    char (&buf)[STATUS_SCRATCH_BYTES] = statusScratch;  // shared with the other status-task handlers
    statusServer.setContentLength(CONTENT_LENGTH_UNKNOWN);
    statusServer.send(200, "text/plain; charset=utf-8", "");
    const int n = snprintf(buf, sizeof(buf), "# used %u of %u bytes\n", (unsigned)LittleFS.usedBytes(),
                           (unsigned)LittleFS.totalBytes());
    statusServer.sendContent(buf, n);
    savedSendFile(SAVED_OLD, buf, sizeof(buf));
    savedSendFile(SAVED_FILE, buf, sizeof(buf));
    statusServer.sendContent("");
}

static void savedRoutes() {
    statusServer.on("/saved", HTTP_GET, []() {  // old links and bookmarks: the Saved view of the log page
        statusServer.sendHeader("Location", "/log#saved");
        statusServer.send(302, "text/plain", "");
    });
    statusServer.on("/api/saved", HTTP_GET, savedSend);
}

#else

static inline void savedLogBegin() {}
static inline void savedLogTick() {}
static inline void savedRoutes() {}
static inline void savedJson(String&) {}

#endif
