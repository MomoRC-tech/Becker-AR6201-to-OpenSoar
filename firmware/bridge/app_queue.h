/*********************************************************************************
 * app_queue.h: per-app NMEA queue (Project, step 5; module since 0.5.34, ADR-09)
 *
 * Apps are sent to without waiting. The core's write() waits up to 10 s for an
 * app that does not read and holds up every port meanwhile (S119). Each app has a
 * small queue for data its socket cannot take yet (send buffer or segment queue
 * full while the phone's acknowledgements are on their way); the loop sends it
 * on the next passes.
 *
 * No sockets, globals or millis() in here: the caller passes the time. app_ports.cpp
 * owns the queues, sends their data, closes stalled apps and logs.
 * Host test: tools/host_app_queue/app_queue_test.cpp.
*********************************************************************************/

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define APP_QUEUE 2048      // bytes per app, about 1 s at 19200 baud
#define NAV_RESYNC_MAX 512  // skip at most this many bytes looking for a line end (NMEA sentences are up to 82)

// Plain struct: app_ports.cpp takes it from the heap with malloc() only while its app is
// connected (0.5.15, S186), so reset() starts it.
struct AppQueue {
    uint16_t len;
    uint16_t skipped;     // Zander and FLARM: bytes dropped since data stopped fitting; 0 = in step
    uint32_t progressAt;  // last time the app took data, or its queue was empty
    uint8_t data[APP_QUEUE];

    void reset(uint32_t now) {
        len = 0;
        skipped = 0;
        progressAt = now;
    }

    // Adds data. Returns the number of bytes that did not fit (cut, mid-line or not: Becker).
    size_t push(const uint8_t* in, size_t size, uint32_t now) {
        if (len == 0) progressAt = now;
        const size_t room = APP_QUEUE - len;
        const size_t n = size < room ? size : room;
        memcpy(data + len, in, n);
        len += n;
        return size - n;
    }

    // Zander and FLARM (0.5.10): like push(), but an app that falls behind skips whole
    // lines, so it never gets the start of one sentence joined to the end of another. When
    // data stops fitting, the queue is cut back to its last line end and incoming data is
    // dropped up to the next line end. Data without line ends (no NMEA) is cut as before.
    // Returns the number of bytes dropped.
    size_t pushNav(const uint8_t* in, size_t size, uint32_t now) {
        size_t dropped = 0;
        if (skipped > 0) {
            const uint8_t* end = static_cast<const uint8_t*>(memchr(in, '\n', size));
            if (!end && skipped + size < NAV_RESYNC_MAX) {
                skipped += size;
                return size;
            }
            const size_t skip = end ? (size_t)(end + 1 - in) : 0;  // no line end in sight: give up waiting
            skipped = 0;
            in += skip;
            size -= skip;
            dropped = skip;
        }
        if (size == 0) return dropped;
        const size_t rest = push(in, size, now);
        if (rest == 0) return dropped;
        const uint8_t* keep = lastLineEnd();
        if (!keep) return dropped + rest;  // no line structure: plain cut
        const size_t cut = len - (size_t)(keep - data);
        len -= cut;
        skipped = 1;
        return dropped + rest + cut;
    }

    // The socket took `sent` bytes from the front of data[0..len).
    void consume(size_t sent, uint32_t now) {
        memmove(data, data + sent, len - sent);
        len -= sent;
        progressAt = now;
    }

    // The app took no data for `ms` (or its queue has been empty that long).
    bool idle(uint32_t now, uint32_t ms) const { return now - progressAt >= ms; }

    // Data is waiting and the app took none of it for `ms`: a dead connection.
    bool stalled(uint32_t now, uint32_t ms) const { return len > 0 && idle(now, ms); }

private:
    const uint8_t* lastLineEnd() const {
        for (size_t i = len; i > 0; i--)
            if (data[i - 1] == '\n') return data + i;
        return nullptr;
    }
};
