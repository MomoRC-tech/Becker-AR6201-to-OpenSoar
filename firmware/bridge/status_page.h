// Project: read-only status page on port 80 and /api/status as JSON
// (firmware plan step 3, R10, R14). ESP32 only.
//
// The forwarding loop only adds to atomic counters (STAT_* macros). A web
// server in its own low-priority task on core 0 reads them; the Arduino loop
// runs on core 1, so serving the page cannot hold up forwarding.
//
// Interface of status_page.cpp (ADR-12): types, constants and declarations; the definitions are in the .cpp.

#pragma once

#include <WebServer.h>
#include <atomic>
#include <stdint.h>

#include "config.h"

struct PortStats {
    std::atomic<uint32_t> fromDevice{0};   // bytes UART -> network
    std::atomic<uint32_t> toDevice{0};     // bytes network -> UART
    std::atomic<uint32_t> lastRxMs{0};     // millis() of the last byte from the device, 0 = none yet
    std::atomic<uint32_t> tcpClients{0};   // connected TCP clients
    std::atomic<uint32_t> uartErrors{0};   // receive buffer full, FIFO overflow, framing, parity, break
    std::atomic<uint32_t> shortWrites{0};  // TCP writes that took fewer bytes than offered
    std::atomic<uint8_t> lastError{0};     // hardwareSerial_error_t of the last receive error (web log)
    std::atomic<uint32_t> rxBuffer{0};     // size of the UART receive buffer
    std::atomic<uint32_t> rxPeak{0};       // most bytes found waiting in it since the start
};
extern PortStats portStats[NUM_COM];

#define STAT(num, field, n) portStats[num].field.fetch_add((n), std::memory_order_relaxed)
#define STAT_RX(num) portStats[num].lastRxMs.store(millis() | 1u, std::memory_order_relaxed)
#define STAT_CLIENTS(num, n) portStats[num].tcpClients.store((n), std::memory_order_relaxed)
#define STAT_BUFFER(num, n) portStats[num].rxBuffer.store((n), std::memory_order_relaxed)
#define STAT_PEAK(num, n) statPeak((num), (n))
inline void statPeak(int num, uint32_t n) {  // only the forwarding loop writes it
    if (n > portStats[num].rxPeak.load(std::memory_order_relaxed)) portStats[num].rxPeak.store(n, std::memory_order_relaxed);
}

extern const char* const kPortName[NUM_COM];

// The web server of the status task (see status_page.cpp for why it differs from the core's).
class BridgeWebServer : public WebServer {
public:
    using WebServer::WebServer;

protected:
    size_t _currentClientWrite(const char* b, size_t l) override;
    size_t _currentClientWrite_P(PGM_P b, size_t l) override;

private:
    size_t writeOrDrop(const char* b, size_t l);

public:
    void sendContent(const char* content, size_t length);
    void sendContent(const String& content);
    void dropIdleClient();
};
extern BridgeWebServer statusServer;

// Heartbeat of the status task; the loop task watches this value (statusWatchTick in bridge.ino).
extern std::atomic<uint32_t> statusBeat;

void jsonString(String& out, const char* s);  // quoted and escaped JSON string
void statusAttachUart(int num);                // before COM[num]->begin(): count UART receive errors
void statusBegin();                            // at the end of setup(), once Wi-Fi is up
