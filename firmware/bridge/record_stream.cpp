// Project: flight log record stream (ADR-13). Definitions of record_stream.h.

#include "record_stream.h"

#include <string.h>

static uint16_t recordCrc(uint16_t crc, const uint8_t* data, size_t len) {  // CRC-16/CCITT-FALSE
    while (len--) {
        crc ^= (uint16_t)(*data++ << 8);
        for (int bit = 0; bit < 8; bit++) crc = (uint16_t)(crc & 0x8000 ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}

bool RecordBatch::add(RecordKind kind, const void* payload, size_t length) {
    if (length > RECORD_PAYLOAD_MAX || length + RECORD_OVERHEAD > capacity_ - size_) return false;
    uint8_t* out = buffer_ + size_;
    out[0] = RECORD_FORMAT;
    out[1] = (uint8_t)kind;
    out[2] = (uint8_t)length;
    if (length) memcpy(out + 3, payload, length);
    const uint16_t crc = recordCrc(0xFFFF, out, 3 + length);
    out[3 + length] = (uint8_t)crc;
    out[4 + length] = (uint8_t)(crc >> 8);
    size_ += length + RECORD_OVERHEAD;
    return true;
}

bool RecordStream::readAt(uint32_t segment, size_t offset, Record& out) {
    uint8_t head[3], tail[2];
    if (storage_.read(segment, offset, head, sizeof(head)) != sizeof(head)) return false;
    const size_t length = head[2];
    if (storage_.read(segment, offset + 3, out.payload, length) != length) return false;
    if (storage_.read(segment, offset + 3 + length, tail, sizeof(tail)) != sizeof(tail)) return false;
    const uint16_t crc = recordCrc(recordCrc(0xFFFF, head, sizeof(head)), out.payload, length);
    if (crc != (uint16_t)(tail[0] | (tail[1] << 8))) return false;
    out.format = head[0];
    out.kind = (RecordKind)head[1];
    out.length = head[2];
    return true;
}

// A power cut can leave half a record at the end of the newest segment. Records appended
// after it would never be read, so that segment is closed; one with no whole record is
// removed, so repeated cuts do not push older segments out.
void RecordStream::begin() {
    Record record;
    while (storage_.segments(oldest_, newest_)) {
        size_t good = 0;
        while (readAt(newest_, good, record)) good += record.length + RECORD_OVERHEAD;
        if (good > 0) {
            used_ = good;
            sealed_ = storage_.size(newest_) != good;
            return;
        }
        if (!storage_.remove(newest_)) {
            used_ = 0;
            sealed_ = true;
            return;
        }
    }
    oldest_ = 1;
    newest_ = 0;
}

bool RecordStream::append(const RecordBatch& batch) {
    const size_t size = batch.size();
    if (size == 0) return true;
    if (size > RECORD_SEGMENT_BYTES) return false;
    if (newest_ < oldest_ || sealed_ || used_ + size > RECORD_SEGMENT_BYTES) {
        newest_++;
        used_ = 0;
        sealed_ = false;
        while (newest_ - oldest_ + 1 > maxSegments_) storage_.remove(oldest_++);  // before the write, to free space
    }
    if (!storage_.append(newest_, batch.data(), size)) {
        sealed_ = storage_.size(newest_) != used_;  // something got through: close this segment
        return false;
    }
    used_ += size;
    return true;
}

void RecordStream::clear() {
    while (oldest_ <= newest_) storage_.remove(oldest_++);  // oldest first: a power cut leaves no gap
    used_ = 0;
    sealed_ = false;
}

bool RecordStream::next(RecordCursor& cursor, Record& out) {
    if (cursor.segment < oldest_) cursor = RecordCursor{oldest_, 0};
    while (cursor.segment <= newest_) {
        if (readAt(cursor.segment, cursor.offset, out)) {
            cursor.offset += out.length + RECORD_OVERHEAD;
            return true;
        }
        if (cursor.segment == newest_) break;
        cursor = RecordCursor{cursor.segment + 1, 0};
    }
    return false;
}
