#include "portal_json.h"

#include <ArduinoJson.h>

namespace {

std::string serialize(const JsonDocument& doc) {
    std::string out;
    serializeJson(doc, out);
    return out;
}

uint32_t ageSeconds(uint32_t nowMs, uint32_t thenMs) { return (nowMs - thenMs) / 1000; }

}  // namespace

std::string deviceJson(const std::string& device) {
    JsonDocument doc;
    doc["device"] = device;
    return serialize(doc);
}

std::string fieldJson(const std::string& field) {
    JsonDocument doc;
    doc["field"] = field;
    return serialize(doc);
}

std::string statusJson(const PortalStatus& status, bool departure) {
    const Measurements& m = status.measurements;
    JsonDocument doc;
    doc["device"] = status.config.deviceId;
    doc["departure"] = departure;
    doc["network"] = status.network;
    doc["ip"] = status.ip;
    doc["apName"] = std::string(status.config.deviceId) + "-setup";
    doc["restartNeeded"] = status.restartNeeded;
    doc["debounceMs"] = status.config.beamDebounceMs;  // o que o feixe usa agora

    JsonArray cuts = doc["cuts"].to<JsonArray>();
    for (const MeasuredCut& c : m.cuts) {
        JsonObject cut = cuts.add<JsonObject>();
        cut["ms"] = c.durationMs;
        cut["counted"] = c.counted;
    }
    if (m.hasSignal) {
        doc["signal"]["dbm"] = m.signalDbm;
        doc["signal"]["ageS"] = ageSeconds(m.nowMs, m.signalMs);
    } else {
        doc["signal"] = nullptr;
    }
    JsonArray events = doc["events"].to<JsonArray>();
    // o EventLog guarda do mais antigo para o mais novo
    for (auto it = status.events.rbegin(); it != status.events.rend(); ++it) events.add(*it);

    if (!departure) return serialize(doc);

    doc["time"] = status.time;
    doc["queue"] = status.queueSize;
    doc["tagged"] = status.tripsWithTag;
    doc["untagged"] = status.tripsWithoutTag;
    if (m.hasTripDuration) doc["lastTripMs"] = m.tripDurationMs;
    else doc["lastTripMs"] = nullptr;
    doc["reader"] = m.readerResponding;
    JsonArray tags = doc["tags"].to<JsonArray>();
    for (const MeasuredTag& t : m.tags) {
        JsonObject tag = tags.add<JsonObject>();
        tag["epc"] = t.epc;
        tag["ageS"] = ageSeconds(m.nowMs, t.lastMs);
    }
    JsonArray absences = doc["absences"].to<JsonArray>();
    for (const PortalAbsence& a : status.absences) {
        JsonObject absence = absences.add<JsonObject>();
        absence["start"] = a.start;
        absence["end"] = a.end;
        absence["duration"] = a.duration;
        absence["reason"] = a.reason;
        absence["open"] = a.end == "em andamento";  // texto do HeartbeatLog
    }
    return serialize(doc);
}

std::string configJson(const DeviceConfig& saved, const DeviceConfig& inUse, bool departure) {
    JsonDocument doc;
    doc["restartNeeded"] = restartNeeded(saved, inUse, departure);
    JsonObject values = doc["values"].to<JsonObject>();
    values["ssid"] = saved.ssid;
    values["device_id"] = saved.deviceId;
    values["network_id"] = std::to_string(saved.networkId);
    values["trip_timeout_ms"] = std::to_string(saved.tripTimeoutMs);
    values["group_window_ms"] = std::to_string(saved.groupWindowMs);
    values["beam_debounce_ms"] = std::to_string(saved.beamDebounceMs);
    if (departure) {
        values["rfid_tx_power_dbm"] = std::to_string(saved.rfidTxPowerDbm);
        values["rfid_window_ms"] = std::to_string(saved.rfidWindowMs);
    }
    values["portal_user"] = saved.portalUser;
    return serialize(doc);
}
