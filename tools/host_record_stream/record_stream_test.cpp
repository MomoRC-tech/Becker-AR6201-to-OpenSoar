// Host test of the flight log's record stream (firmware/bridge/record_stream.h, ADR-13).
//
// From the repository root (under WSL on Windows):
// g++ -std=c++17 -fsanitize=address,undefined tools/host_record_stream/record_stream_test.cpp firmware/bridge/record_stream.cpp -o /tmp/bridge-record-stream-test
// /tmp/bridge-record-stream-test
//
// Drives only the module's interface over a fake segment store in memory, which can lose
// power part way through a write. The real store (LittleFS) is not part of this test.

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#ifdef NDEBUG
#error "Build the host record stream test with assertions enabled"
#endif

#include "../../firmware/bridge/record_stream.h"

typedef std::vector<uint8_t> Bytes;

struct FakeStorage : RecordStorage {
    std::map<uint32_t, Bytes> files;
    size_t writeLimit = SIZE_MAX;  // bytes the next append still gets to flash
    bool segments(uint32_t& oldest, uint32_t& newest) override {
        if (files.empty()) return false;
        oldest = files.begin()->first;
        newest = files.rbegin()->first;
        return true;
    }
    size_t size(uint32_t segment) override { return files.count(segment) ? files[segment].size() : 0; }
    size_t read(uint32_t segment, size_t offset, uint8_t* out, size_t len) override {
        const size_t have = size(segment);
        if (offset >= have) return 0;
        const size_t n = std::min(len, have - offset);
        std::copy_n(files[segment].begin() + offset, n, out);
        return n;
    }
    bool append(uint32_t segment, const uint8_t* data, size_t len) override {
        const size_t n = std::min(len, writeLimit);
        if (n > 0) files[segment].insert(files[segment].end(), data, data + n);
        return n == len;
    }
    bool removable = true;
    bool remove(uint32_t segment) override { return removable && files.erase(segment) > 0; }
};

// Appends one record per text, all in one write.
static bool put(RecordStream& stream, const std::vector<std::string>& texts) {
    static uint8_t buf[RECORD_SEGMENT_BYTES];
    RecordBatch batch(buf, sizeof(buf));
    for (const std::string& t : texts) assert(batch.add(RecordKind::Event, t.data(), t.size()));
    return stream.append(batch);
}

static std::vector<std::string> all(RecordStream& stream) {
    std::vector<std::string> out;
    RecordCursor cursor;
    Record r;
    while (stream.next(cursor, r)) out.emplace_back(reinterpret_cast<const char*>(r.payload), r.length);
    return out;
}

typedef std::vector<std::string> Texts;

// ---- cases -----------------------------------------------------------------------

// Format 1 on flash: format, kind, length, payload, CRC-16/CCITT-FALSE low byte first.
static void layoutAndOrder() {
    FakeStorage flash;
    RecordStream stream(flash, 4);
    stream.begin();
    assert(all(stream).empty());
    assert(put(stream, {"hi"}));
    assert((flash.files.at(1) == Bytes{1, 2, 2, 'h', 'i', 0x59, 0x47}));
    assert(put(stream, {"second", ""}));
    assert((all(stream) == Texts{"hi", "second", ""}));
    RecordCursor cursor;
    Record r;
    assert(stream.next(cursor, r));
    assert(r.format == RECORD_FORMAT && r.kind == RecordKind::Event && r.length == 2);
}

// A 200-byte record that carries its number.
static std::string numbered(int i) {
    std::string t = std::to_string(i);
    t.resize(200, '.');
    return t;
}

// 39 such records (205 bytes on flash) fit an 8 kB segment. Over the limit
// of 3 segments the oldest goes; a record is never split; a slow reader moves on.
static void rotation() {
    FakeStorage flash;
    RecordStream stream(flash, 3);
    stream.begin();
    assert(put(stream, {numbered(0)}));
    RecordCursor slow;
    Record r;
    assert(stream.next(slow, r));
    for (int i = 1; i < 130; i++) assert(put(stream, {numbered(i)}));
    assert(flash.files.size() == 3 && flash.files.begin()->first == 2);
    for (const auto& f : flash.files) assert(f.second.size() <= RECORD_SEGMENT_BYTES);
    const Texts kept = all(stream);
    assert(kept.size() == 91 && kept.front() == numbered(39) && kept.back() == numbered(129));
    assert(stream.next(slow, r) && std::string(r.payload, r.payload + r.length) == numbered(39));
}

// A reader at the end gets what is appended later.
static void readerFollows() {
    FakeStorage flash;
    RecordStream stream(flash, 3);
    stream.begin();
    assert(put(stream, {"a"}));
    RecordCursor cursor;
    Record r;
    assert(stream.next(cursor, r) && !stream.next(cursor, r));
    assert(put(stream, {"b"}));
    assert(stream.next(cursor, r) && r.payload[0] == 'b');
}

// Clearing removes everything; the log starts again, and an old reader sees only new records.
static void clearing() {
    FakeStorage flash;
    RecordStream stream(flash, 3);
    stream.begin();
    for (int i = 0; i < 60; i++) assert(put(stream, {numbered(i)}));
    RecordCursor cursor;
    Record r;
    assert(stream.next(cursor, r));
    stream.clear();
    assert(flash.files.empty() && all(stream).empty() && !stream.next(cursor, r));
    assert(put(stream, {"new"}));
    assert(stream.next(cursor, r) && r.length == 3);
    assert((all(stream) == Texts{"new"}));
}

// What does not fit is refused and changes nothing; an empty batch writes nothing.
static void limits() {
    FakeStorage flash;
    RecordStream stream(flash, 3);
    stream.begin();
    uint8_t small[16];
    RecordBatch batch(small, sizeof(small));
    assert(stream.append(batch) && flash.files.empty());
    const std::string longest(RECORD_PAYLOAD_MAX + 1, 'x');
    assert(!batch.add(RecordKind::Event, longest.data(), longest.size()));
    assert(batch.add(RecordKind::Minute, "12345", 5));
    assert(!batch.add(RecordKind::Minute, "12", 2));
    assert(batch.size() == 10);
    static uint8_t big[2 * RECORD_SEGMENT_BYTES];
    RecordBatch tooBig(big, sizeof(big));
    for (int i = 0; i < 41; i++) assert(tooBig.add(RecordKind::Event, numbered(i).data(), 200));
    assert(!stream.append(tooBig) && flash.files.empty());
}

// Power cut after every possible number of bytes of a write: what was committed before
// stays, whole records of the cut write may stay, and appending works after the restart.
static void powerCutDuringWrite() {
    const size_t cutWrite = (5 + 5) + (6 + 5);  // "third" and "fourth"
    for (size_t cut = 0; cut < cutWrite; cut++) {
        FakeStorage flash;
        RecordStream before(flash, 4);
        before.begin();
        assert(put(before, {"first", "second"}));
        flash.writeLimit = cut;
        assert(!put(before, {"third", "fourth"}));
        flash.writeLimit = SIZE_MAX;
        RecordStream after(flash, 4);
        after.begin();
        Texts want = {"first", "second"};
        if (cut >= 10) want.push_back("third");
        assert(all(after) == want);
        assert(put(after, {"later"}));
        want.push_back("later");
        assert(all(after) == want);
    }
}

// The same cut in the first write of a new segment, again and again: the half record is
// dropped, so repeated cuts do not push older records out.
static void repeatedCutsKeepTheLog() {
    FakeStorage flash;
    {
        RecordStream stream(flash, 3);
        stream.begin();
        for (int i = 0; i < 39 * 3; i++) assert(put(stream, {numbered(i)}));
    }
    for (int boot = 0; boot < 10; boot++) {
        RecordStream stream(flash, 3);
        stream.begin();
        flash.writeLimit = 7;
        assert(!put(stream, {numbered(1000)}));
        flash.writeLimit = SIZE_MAX;
    }
    RecordStream stream(flash, 3);
    stream.begin();
    const Texts kept = all(stream);
    assert(kept.size() == 78 && kept.front() == numbered(39));  // one segment made room, once
}

// The store fails while the bridge keeps running (for example a full file system).
// A write that left nothing behind is retried in place; a half-written one is closed off.
static void failedWriteWhileRunning() {
    FakeStorage flash;
    RecordStream stream(flash, 3);
    stream.begin();
    for (int i = 0; i < 39 * 3; i++) assert(put(stream, {numbered(i)}));
    flash.writeLimit = 0;
    for (int minute = 0; minute < 10; minute++) assert(!put(stream, {numbered(1000)}));
    flash.writeLimit = SIZE_MAX;
    assert(all(stream).size() == 78);
    assert(put(stream, {"a"}));
    flash.writeLimit = 3;
    assert(!put(stream, {"lost"}));
    flash.writeLimit = SIZE_MAX;
    assert(put(stream, {"b"}));
    const Texts kept = all(stream);
    assert(kept[kept.size() - 2] == "a" && kept.back() == "b");
}

// A damaged byte hides the rest of its segment only.
static void damagedRecord() {
    FakeStorage flash;
    RecordStream stream(flash, 3);
    stream.begin();
    for (int i = 0; i < 45; i++) assert(put(stream, {numbered(i)}));
    flash.files[1][205 * 10 + 50] ^= 0x01;  // in record 10
    const Texts kept = all(stream);
    assert(kept.size() == 16 && kept[9] == numbered(9) && kept[10] == numbered(39));
}

// A store that cannot delete the damaged segment must not hang the start.
static void removeFails() {
    FakeStorage flash;
    flash.files[1] = Bytes{1, 2, 200};  // half a record
    flash.removable = false;
    RecordStream stream(flash, 3);
    stream.begin();
    assert(put(stream, {"after"}));
    assert((all(stream) == Texts{"after"}) && flash.files.size() == 2);
}

int main() {
    layoutAndOrder();
    rotation();
    readerFollows();
    clearing();
    limits();
    powerCutDuringWrite();
    repeatedCutsKeepTheLog();
    failedWriteWhileRunning();
    damagedRecord();
    removeFails();
    printf("record stream host test: 10 cases passed\n");
    return 0;
}
