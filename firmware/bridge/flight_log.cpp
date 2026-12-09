// Project: flight log (ADR-13). ESP32 only. Definitions of flight_log.h.

#include "flight_log.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <stdlib.h>

#include "chiptemp.h"
#include "config.h"
#include "flight_data.h"
#include "flight_page.h"
#include "lifetime.h"
#include "record_stream.h"
#include "savedlog.h"
#include "status_page.h"
#include "weblog.h"

static_assert(NUM_COM == LOG_PORT_COUNT && RADIO_COM == 2, "flight_data.h: port columns of the CSV");

#define FLIGHT_DIR "/flog"
#ifdef BENCH_ROTATION
#define FLIGHT_SEGMENTS_MAX 4                   // bench-rotation build: 8 kB, rotates within minutes
#else
#define FLIGHT_SEGMENTS_MAX 36                  // 288 kB (ADR-13)
#endif
#define FLIGHT_RESERVED_BYTES (96UL * 1024UL)   // left for the saved log and the file system itself
#define FLIGHT_MINUTE_MS 60000UL
#define FLIGHT_RADIO_SETTLE_MS 3000UL           // a channel is logged once it stayed this long

// ---- loop task -> status task ------------------------------------------------------

static portMUX_TYPE flightLock = portMUX_INITIALIZER_UNLOCKED;
static GpsFix latestFix;
static bool fixNew = false;
static RadioChannels latestRadio;
static bool radioSeen = false;

// The FLARM reader is fed by the loop task and read by the status task.
static FlarmReader flarmReader;
static FlightTracker flightTracker;
static SemaphoreHandle_t flarmLock = nullptr;  // null until flightLogBegin()

void flightLogNav(int num, const uint8_t* data, size_t size) {
    static NmeaReader reader[2];  // one per port: their sentences interleave
    if (num == 1 && flarmLock && xSemaphoreTake(flarmLock, pdMS_TO_TICKS(20)) == pdTRUE) {
        flarmReader.feed(data, size, millis());
        xSemaphoreGive(flarmLock);
    }
    if (num < 0 || num > 1 || !reader[num].feed(data, size)) return;
    portENTER_CRITICAL(&flightLock);
    latestFix = reader[num].fix();
    fixNew = true;
    portEXIT_CRITICAL(&flightLock);
}

void flightLogRadio(const uint8_t* data, size_t size) {
    static RadioReader reader;
    RadioChannels channels;
    for (size_t i = 0; i < size; i++) {
        if (!reader.feed(data[i], channels)) continue;
        portENTER_CRITICAL(&flightLock);
        latestRadio = channels;
        radioSeen = true;
        portEXIT_CRITICAL(&flightLock);
    }
}

// ---- segment files -----------------------------------------------------------------

class LittleFsSegments : public RecordStorage {
public:
    bool segments(uint32_t& oldest, uint32_t& newest) override {
        closeReader();
        File dir = LittleFS.open(FLIGHT_DIR);
        bool any = false;
        for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
            const uint32_t n = strtoul(f.name(), nullptr, 10);
            if (!n) continue;
            if (!any || n < oldest) oldest = n;
            if (!any || n > newest) newest = n;
            any = true;
        }
        return any;
    }
    size_t size(uint32_t segment) override { return open(segment) ? reader_.size() : 0; }
    size_t read(uint32_t segment, size_t offset, uint8_t* out, size_t len) override {
        if (len == 0 || !open(segment) || !reader_.seek(offset)) return 0;
        return reader_.read(out, len);
    }
    bool append(uint32_t segment, const uint8_t* data, size_t len) override {
        closeReader();
        File f = LittleFS.open(path(segment), "a");
        if (!f) return false;
        const size_t n = f.write(data, len);
        f.close();
        return n == len;
    }
    bool remove(uint32_t segment) override {
        closeReader();
        return LittleFS.remove(path(segment));
    }
    void closeReader() {
        if (reader_) reader_.close();
        readerSegment_ = 0;
    }

private:
    const char* path(uint32_t segment) {
        snprintf(path_, sizeof(path_), FLIGHT_DIR "/%lu", (unsigned long)segment);
        return path_;
    }
    bool open(uint32_t segment) {  // kept open while one segment is read
        if (reader_ && readerSegment_ == segment) return true;
        closeReader();
        if (!LittleFS.exists(path(segment))) return false;
        reader_ = LittleFS.open(path(segment), "r");
        readerSegment_ = reader_ ? segment : 0;
        return (bool)reader_;
    }

    File reader_;
    uint32_t readerSegment_ = 0;
    char path_[24];
};

// ---- status task -------------------------------------------------------------------

static LittleFsSegments flightFiles;
static RecordStream* flightStream = nullptr;  // null: no file system
static uint8_t batchBytes[1024];
static RecordBatch batch(batchBytes, sizeof(batchBytes));
static MinuteSum minute;
static uint32_t minuteAt = 0;
static uint32_t utcOffset = 0;  // UTC minus seconds since this start, 0 = no GPS time yet
static uint8_t version[3] = {0, 0, 0};
static bool flightStopped = false;  // saved for a planned restart: nothing more

static uint32_t upSeconds() { return (uint32_t)(esp_timer_get_time() / 1000000); }

static Stamp stampNow() {
    const uint32_t up = upSeconds();
    return {(uint16_t)life.starts, up, utcOffset ? utcOffset + up : 0, {version[0], version[1], version[2]}};
}

static void flightWrite() {
    if (batch.size() && !flightStream->append(batch)) {
        static bool warned = false;
        if (!warned) LOGW(LOG_SYSTEM, "Flight log: write failed");
        warned = true;
    }
    flightFiles.closeReader();
    batch.clear();
}

static void flightAdd(RecordKind kind, const uint8_t* payload, size_t length) {
    if (batch.add(kind, payload, length)) return;
    flightWrite();  // full before the minute ended
    batch.add(kind, payload, length);
}

static void samplePorts() {
    for (int num = 0; num < NUM_COM; num++) {
        const PortStats& p = portStats[num];
        minute.port(num, p.fromDevice.load(std::memory_order_relaxed), p.uartErrors.load(std::memory_order_relaxed),
                    p.tcpClients.load(std::memory_order_relaxed));
    }
}

static void sampleWifi() {
    if (WiFi.getMode() & WIFI_MODE_AP) {
        wifi_sta_list_t list = {};
        if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) return;
        int weakest = 0;
        for (int i = 0; i < list.num; i++)
            if (!weakest || list.sta[i].rssi < weakest) weakest = list.sta[i].rssi;
        minute.wifi(list.num, weakest);
    } else {
        minute.wifi(-1, (int)WiFi.RSSI());  // network mode: the bridge's own signal, phones not known
    }
}

static void radioTick(uint32_t now) {
    static RadioChannels seen = {}, logged = {};
    static uint32_t seenAt = 0;
    portENTER_CRITICAL(&flightLock);
    const RadioChannels c = latestRadio;
    const bool any = radioSeen;
    portEXIT_CRITICAL(&flightLock);
    if (!any) return;
    if (c.activeKhz != seen.activeKhz || c.standbyKhz != seen.standbyKhz) {
        seen = c;
        seenAt = now;
        return;
    }
    if (now - seenAt < FLIGHT_RADIO_SETTLE_MS) return;
    if (seen.activeKhz == logged.activeKhz && seen.standbyKhz == logged.standbyKhz) return;
    logged = seen;
    uint8_t p[RECORD_PAYLOAD_MAX];
    flightAdd(RecordKind::Event, p, packRadio(stampNow(), seen, p));
}

// Events the FLARM reader found, and the no-track count of a flight that ended.
static void flarmEvents(uint32_t now, bool endOfFlight) {
    FlarmEvent e;
    uint16_t noTrack = 0;
    uint8_t p[RECORD_PAYLOAD_MAX];
    while (true) {
        bool got = false;
        if (xSemaphoreTake(flarmLock, pdMS_TO_TICKS(20)) == pdTRUE) {
            flarmReader.settle(now);
            got = flarmReader.nextEvent(e);
            if (endOfFlight && !got) {
                noTrack = flarmReader.noTrackCount();
                flarmReader.resetNoTrack();
            }
            xSemaphoreGive(flarmLock);
        } else {
            return;  // try again at the next tick
        }
        if (!got) break;
        flightAdd(RecordKind::Event, p, packFlarmEvent(stampNow(), e, p));
    }
    if (noTrack) flightAdd(RecordKind::Event, p, packNoTrack(stampNow(), noTrack, p));
}

static void closeMinute() {
    samplePorts();
    MinuteData data;
    minute.take(data);
    if (xSemaphoreTake(flarmLock, pdMS_TO_TICKS(20)) == pdTRUE) {
        flarmReader.takeMinute(data.flarm);
        xSemaphoreGive(flarmLock);
    }
    uint8_t p[RECORD_PAYLOAD_MAX];
    flightAdd(RecordKind::Minute, p, packMinute(stampNow(), data, p));
    flightWrite();
}

void flightLogBegin() {
    if (!savedFsReady()) return;  // the saved log says why
    LittleFS.mkdir(FLIGHT_DIR);
    const size_t total = LittleFS.totalBytes();
    uint32_t segments = total > FLIGHT_RESERVED_BYTES ? (total - FLIGHT_RESERVED_BYTES) / RECORD_SEGMENT_BYTES : 0;
    if (segments < 2) segments = 2;
    if (segments > FLIGHT_SEGMENTS_MAX) segments = FLIGHT_SEGMENTS_MAX;
    flarmLock = xSemaphoreCreateMutex();
    if (!flarmLock) return;
    flightStream = new RecordStream(flightFiles, segments);
    flightStream->begin();
    flightFiles.closeReader();

    unsigned v[3] = {0, 0, 0};
    sscanf(VERSION, "%u.%u.%u", &v[0], &v[1], &v[2]);
    for (int i = 0; i < 3; i++) version[i] = (uint8_t)v[i];
    uint8_t p[RECORD_PAYLOAD_MAX];
    flightAdd(RecordKind::Event, p, packStart(stampNow(), resetText(esp_reset_reason()), p));  // written with the first minute
    minuteAt = millis();
    LOGI(LOG_SYSTEM, "Flight log: up to %lu kB", (unsigned long)(segments * RECORD_SEGMENT_BYTES / 1024));
}

void flightLogTick() {
    if (!flightStream || flightStopped) return;
    static uint32_t fastAt = 0, secondAt = 0;
    const uint32_t now = millis();
    if (now - fastAt < 200) return;
    fastAt = now;

    portENTER_CRITICAL(&flightLock);
    const GpsFix fix = latestFix;
    const bool isNew = fixNew;
    fixNew = false;
    portEXIT_CRITICAL(&flightLock);
    bool endOfFlight = false;
    if (isNew) {
        utcOffset = fix.utc - upSeconds();
        minute.gps(fix);
        const FlightChange change = flightTracker.update(fix.speed, upSeconds());
        if (change != FLIGHT_NONE) {
            uint8_t p[RECORD_PAYLOAD_MAX];
            flightAdd(RecordKind::Event, p, packFlight(stampNow(), change, p));
            if (change == FLIGHT_TAKEOFF && xSemaphoreTake(flarmLock, pdMS_TO_TICKS(20)) == pdTRUE) {
                flarmReader.resetNoTrack();  // the count is per flight
                xSemaphoreGive(flarmLock);
            }
            endOfFlight = change == FLIGHT_LANDING;
        }
    }
    minute.heap(heap_caps_get_free_size(MALLOC_CAP_8BIT));
    samplePorts();
    radioTick(now);
    flarmEvents(now, endOfFlight);

    if (now - secondAt >= 1000) {
        secondAt = now;
        sampleWifi();
        const float chip = chipTempNow();
        if (!isnan(chip)) minute.chip(chip);
    }
    if (now - minuteAt >= FLIGHT_MINUTE_MS) {
        minuteAt += FLIGHT_MINUTE_MS;
        if (now - minuteAt >= FLIGHT_MINUTE_MS) minuteAt = now;  // the task was held up: start afresh
        closeMinute();
    }
}

void flightLogSupply(float volts) { minute.supplySecond(volts, SUPPLY_LOW_V); }

void flightLogSaveNow() {
    if (!flightStream || flightStopped) return;
    flarmEvents(millis(), true);  // a flight cut short by the restart keeps its count
    closeMinute();
    flightStopped = true;
}

// ---- web ---------------------------------------------------------------------------

// Converts while sending; no CSV is stored. A full log takes a while, so the heartbeat
// is kept up for the loop task's watch.
static void sendCsv(RecordKind kind, const char* disposition) {
    if (!flightStream) {
        statusServer.send(503, "text/plain", "not available\n");
        return;
    }
    statusServer.sendHeader("Cache-Control", "no-store");
    statusServer.sendHeader("Content-Disposition", disposition);
    statusServer.setContentLength(CONTENT_LENGTH_UNKNOWN);
    statusServer.send(200, "text/csv; charset=utf-8", "");

    char (&buf)[STATUS_SCRATCH_BYTES] = statusScratch;  // shared with the other status-task handlers
    size_t used = strlcpy(buf, csvHeader(kind), sizeof(buf));
    static Record record;  // static: spares the task's stack
    static char row[256];
    RecordCursor cursor;
    while (flightStream->next(cursor, record)) {
        const size_t n = csvRow(record, kind, row, sizeof(row));
        if (!n) continue;
        if (used + n > sizeof(buf)) {
            statusServer.sendContent(buf, used);
            used = 0;
            statusBeat.store(millis() | 1u, std::memory_order_relaxed);
            if (!statusServer.client().connected()) break;
        }
        memcpy(buf + used, row, n);
        used += n;
    }
    flightFiles.closeReader();
    if (used) statusServer.sendContent(buf, used);
    statusServer.sendContent("");
}

void flightLogRoutes() {
    flightPageRoutes();  // GET /flightlog, the viewer
    statusServer.on("/api/flightlog/minutes.csv", HTTP_GET,
                    []() { sendCsv(RecordKind::Minute, "attachment; filename=\"flight-minutes.csv\""); });
    statusServer.on("/api/flightlog/events.csv", HTTP_GET,
                    []() { sendCsv(RecordKind::Event, "attachment; filename=\"flight-events.csv\""); });
    statusServer.on("/api/flightlog/clear", HTTP_POST, []() {
        if (flightStream) {
            flightStream->clear();
            batch.clear();
            LOGI(LOG_SETTINGS, "Flight log cleared");
        }
        statusServer.send(200, "application/json", "{\"ok\":true}");
    });
}
