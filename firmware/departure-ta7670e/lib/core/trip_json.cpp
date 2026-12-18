#include "trip_json.h"

#include <ArduinoJson.h>
#include <string.h>

namespace {
size_t writeJson(const JsonDocument& doc, char* out, size_t cap) {
    if (doc.overflowed() || measureJson(doc) >= cap) return 0;
    return serializeJson(doc, out, cap);
}

void addTags(JsonDocument& doc, const TagList& tags) {
    JsonArray array = doc["tags"].to<JsonArray>();
    for (uint8_t i = 0; i < tags.count; ++i) array.add(tags.tags[i]);
}

void isoField(int64_t stored, uint32_t eventMillis, uint32_t bootId, const TripClock& clock,
              char out[26]) {
    const int64_t epoch = stored != 0 ? stored : clock.toEpoch(eventMillis, bootId);
    if (epoch != 0) {
        TripClock::formatIso(epoch, out);
    } else {
        memcpy(out, TripClock::ZERO_ISO, 26);
    }
}
}  // namespace

size_t toBody(const TripRecord& record, const TripClock& clock, char* out, size_t cap) {
    char start[26];
    char end[26];
    isoField(record.startEpoch, record.startMs, record.bootId, clock, start);
    isoField(record.endEpoch, record.endMs, record.bootId, clock, end);

    JsonDocument doc;
    doc["id"] = record.id;
    doc["start"] = start;
    doc["end"] = end;
    doc["passengers"] = record.tags.count;  // os EPCs ficam só no registro local
    return writeJson(doc, out, cap);
}

size_t toStored(const TripRecord& record, char* out, size_t cap) {
    JsonDocument doc;
    doc["id"] = record.id;
    doc["seq"] = record.seq;
    doc["boot"] = record.bootId;
    doc["sms"] = record.startMs;
    doc["ems"] = record.endMs;
    doc["se"] = record.startEpoch;
    doc["ee"] = record.endEpoch;
    addTags(doc, record.tags);
    return writeJson(doc, out, cap);
}

bool fromStored(const char* json, TripRecord* out) {
    JsonDocument doc;
    if (deserializeJson(doc, json)) return false;
    const char* id = doc["id"];
    JsonArrayConst tags = doc["tags"];
    if (!id || strlen(id) != 36 || tags.isNull() || tags.size() > MAX_TRIP_TAGS) return false;
    if (!doc["seq"].is<uint32_t>() || !doc["boot"].is<uint32_t>() || !doc["sms"].is<uint32_t>() ||
        !doc["ems"].is<uint32_t>() || !doc["se"].is<int64_t>() || !doc["ee"].is<int64_t>()) {
        return false;
    }

    TripRecord record = {};
    memcpy(record.id, id, 37);
    record.seq = doc["seq"];
    record.bootId = doc["boot"];
    record.startMs = doc["sms"];
    record.endMs = doc["ems"];
    record.startEpoch = doc["se"];
    record.endEpoch = doc["ee"];
    for (JsonVariantConst tag : tags) {
        const char* epc = tag;
        if (!epc || strlen(epc) >= EPC_CHARS) return false;
        memcpy(record.tags.tags[record.tags.count++], epc, strlen(epc) + 1);
    }
    *out = record;
    return true;
}
