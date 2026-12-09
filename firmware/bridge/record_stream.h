/*********************************************************************************
 * record_stream.h: the flight log's record stream (ADR-13, WP11 increment 1)
 *
 * One stream of checksummed records in segments of at most 8 kB. The caller
 * collects records in a RecordBatch and appends it in one write; when the stream
 * has more than its number of segments, the oldest one is deleted.
 *
 * On flash: format, kind, payload length, payload, CRC-16/CCITT-FALSE (low byte
 * first). Reading a segment stops at its first bad record.
 *
 * No Arduino, file system, globals or millis() in here: the caller supplies the
 * segment store. Host test: tools/host_record_stream/record_stream_test.cpp.
*********************************************************************************/

#pragma once

#include <stddef.h>
#include <stdint.h>

#if __has_include("bridge_variant.h")  // bench builds only, see tools/build_bridge.py
#include "bridge_variant.h"
#endif
#ifdef BENCH_ROTATION
#define RECORD_SEGMENT_BYTES 2048  // bench-rotation build: segments fill in minutes, to check rotation on the device
#else
#define RECORD_SEGMENT_BYTES 8192
#endif
#define RECORD_FORMAT 1
#define RECORD_PAYLOAD_MAX 255
#define RECORD_OVERHEAD 5  // format, kind, length, CRC

enum class RecordKind : uint8_t { Minute = 1, Event = 2 };

struct Record {
    uint8_t format;
    RecordKind kind;
    uint8_t length;
    uint8_t payload[RECORD_PAYLOAD_MAX];
};

// Files with consecutive numbers; the oldest is removed first.
struct RecordStorage {
    virtual bool segments(uint32_t& oldest, uint32_t& newest) = 0;  // false: none
    virtual size_t size(uint32_t segment) = 0;                      // 0: no such segment
    virtual size_t read(uint32_t segment, size_t offset, uint8_t* out, size_t len) = 0;
    virtual bool append(uint32_t segment, const uint8_t* data, size_t len) = 0;  // creates the segment
    virtual bool remove(uint32_t segment) = 0;
};

// Records for one write, in the caller's buffer.
class RecordBatch {
public:
    RecordBatch(uint8_t* buffer, size_t capacity) : buffer_(buffer), capacity_(capacity) {}
    bool add(RecordKind kind, const void* payload, size_t length);  // false: does not fit, nothing added
    const uint8_t* data() const { return buffer_; }
    size_t size() const { return size_; }
    void clear() { size_ = 0; }

private:
    uint8_t* buffer_;
    size_t capacity_;
    size_t size_ = 0;
};

struct RecordCursor {  // a reader's place; a new one starts at the oldest record
    uint32_t segment = 0;
    size_t offset = 0;
};

class RecordStream {
public:
    RecordStream(RecordStorage& storage, uint32_t maxSegments) : storage_(storage), maxSegments_(maxSegments) {}
    void begin();  // once, before anything else
    // false: not written (more than a segment, or the store failed)
    bool append(const RecordBatch& batch);
    void clear();
    bool next(RecordCursor& cursor, Record& out);  // false: no further record

private:
    bool readAt(uint32_t segment, size_t offset, Record& out);

    RecordStorage& storage_;
    const uint32_t maxSegments_;
    uint32_t oldest_ = 1;
    uint32_t newest_ = 0;  // newest_ < oldest_: no segment
    size_t used_ = 0;      // bytes in the newest segment
    bool sealed_ = false;  // its end is damaged: append to a new one
};
