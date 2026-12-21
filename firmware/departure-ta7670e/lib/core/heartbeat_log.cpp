#include "heartbeat_log.h"

#include <stdio.h>

#include <ArduinoJson.h>

namespace {
std::string durationText(uint32_t seconds) {
    char out[32];
    if (seconds >= 3600) {
        snprintf(out, sizeof(out), "%lu h %lu min %lu s", static_cast<unsigned long>(seconds / 3600),
                 static_cast<unsigned long>(seconds % 3600 / 60), static_cast<unsigned long>(seconds % 60));
    } else if (seconds >= 60) {
        snprintf(out, sizeof(out), "%lu min %lu s", static_cast<unsigned long>(seconds / 60),
                 static_cast<unsigned long>(seconds % 60));
    } else {
        snprintf(out, sizeof(out), "%lu s", static_cast<unsigned long>(seconds));
    }
    return out;
}

const char* const HB_FILE = "/hb.json";
const char* const HB_TMP = "/hb.json.tmp";

std::string reasonText(HbFailure reason, int status) {
    switch (reason) {
        case HbFailure::NoWifi: return "sem Wi-Fi";
        case HbFailure::NoApiResponse: return "sem resposta da API";
        case HbFailure::ApiStatus: return "API respondeu " + std::to_string(status);
        case HbFailure::NotConfigured: return "API não configurada";
    }
    return "";
}
}  // namespace

HeartbeatLog::Absence* HeartbeatLog::openAbsence() {
    if (!absences_.empty() && absences_.back().open) return &absences_.back();
    return nullptr;
}

void HeartbeatLog::begin() {
    Guard guard(lock_);
    if (!store_) return;
    std::string text;
    if (!store_->read(HB_FILE, &text)) return;
    JsonDocument doc;
    if (deserializeJson(doc, text) || !doc.is<JsonArray>()) {
        log_.log("heartbeat log: unreadable file ignored");
        return;
    }
    bool closed = false;
    for (JsonObjectConst item : doc.as<JsonArrayConst>()) {
        Absence absence = {};
        absence.startEpoch = item["se"] | static_cast<int64_t>(0);
        absence.endEpoch = item["ee"] | static_cast<int64_t>(0);
        absence.durationS = item["d"] | 0u;
        absence.reason = item["r"] | "";
        if (item["o"] | false) closed = true;  // ficou aberta: vale a última falha gravada
        absences_.push_back(absence);
    }
    while (absences_.size() > MAX_ABSENCES) absences_.erase(absences_.begin());
    if (closed) persist();
}

void HeartbeatLog::persist() {
    if (!store_) return;
    JsonDocument doc;
    JsonArray array = doc.to<JsonArray>();
    for (const Absence& absence : absences_) {
        JsonObject item = array.add<JsonObject>();
        int64_t endEpoch = absence.endEpoch;
        uint32_t durationS = absence.durationS;
        if (absence.open) {  // até a última falha, para o HB-08
            endEpoch = clock_.toEpoch(lastFailMs_, bootId_);
            durationS = (lastFailMs_ - absence.startMs) / 1000;
        }
        item["se"] = absence.startEpoch;
        item["ee"] = endEpoch;
        item["d"] = durationS;
        item["o"] = absence.open;
        item["r"] = absence.reason;
    }
    std::string text;
    serializeJson(doc, text);
    if (!store_->write(HB_TMP, text.data(), text.size()) || !store_->rename(HB_TMP, HB_FILE)) {
        store_->remove(HB_TMP);
        log_.log("heartbeat log: write failed");
    }
}

void HeartbeatLog::accepted(uint32_t nowMs) {
    Guard guard(lock_);
    if (Absence* open = openAbsence()) {
        open->open = false;
        open->endMs = nowMs;
        open->endEpoch = clock_.toEpoch(nowMs, bootId_);
        open->durationS = (nowMs - open->startMs) / 1000;
        persist();
    }
    referenceMs_ = nowMs;
    lastFailed_ = false;
}

void HeartbeatLog::failed(HbFailure reason, int status, uint32_t nowMs) {
    Guard guard(lock_);
    lastFailed_ = true;
    lastFailMs_ = nowMs;
    reason_ = reasonText(reason, status);
    if (Absence* open = openAbsence()) {
        open->reason = reason_;
        persist();
    }
}

void HeartbeatLog::tick(uint32_t nowMs) {
    Guard guard(lock_);
    bool changed = false;
    if (!openAbsence() && lastFailed_ && nowMs - referenceMs_ >= ABSENCE_MS) {
        Absence absence = {};
        absence.thisBoot = true;
        absence.startMs = referenceMs_;
        absence.open = true;
        absence.reason = reason_;
        absences_.push_back(absence);
        if (absences_.size() > MAX_ABSENCES) absences_.erase(absences_.begin());
        changed = true;
    }
    if (clock_.hasTime()) {
        for (Absence& absence : absences_) {
            if (!absence.thisBoot) continue;
            if (absence.startEpoch == 0) {
                absence.startEpoch = clock_.toEpoch(absence.startMs, bootId_);
                changed = changed || absence.startEpoch != 0;
            }
            if (!absence.open && absence.endEpoch == 0) {
                absence.endEpoch = clock_.toEpoch(absence.endMs, bootId_);
                changed = changed || absence.endEpoch != 0;
            }
        }
    }
    if (changed) persist();
}

std::string HeartbeatLog::timeText(int64_t epoch) const {
    if (epoch == 0) return "sem hora";
    char iso[26];
    TripClock::formatIso(epoch, iso);
    iso[10] = ' ';
    iso[19] = '\0';  // sem o -03:00
    return iso;
}

std::vector<AbsenceRow> HeartbeatLog::rows(uint32_t nowMs) const {
    Guard guard(lock_);
    std::vector<AbsenceRow> out;
    for (auto it = absences_.rbegin(); it != absences_.rend(); ++it) {
        AbsenceRow row;
        row.start = timeText(it->startEpoch);
        row.end = it->open ? "em andamento" : timeText(it->endEpoch);
        row.duration = durationText(it->open ? (nowMs - it->startMs) / 1000 : it->durationS);
        row.reason = it->reason;
        out.push_back(row);
    }
    return out;
}
