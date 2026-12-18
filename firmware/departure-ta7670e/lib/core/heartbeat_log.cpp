#include "heartbeat_log.h"

#include <stdio.h>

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

void HeartbeatLog::accepted(uint32_t nowMs) {
    if (Absence* open = openAbsence()) {
        open->open = false;
        open->endMs = nowMs;
        open->endEpoch = clock_.toEpoch(nowMs, bootId_);
        open->durationS = (nowMs - open->startMs) / 1000;
    }
    referenceMs_ = nowMs;
    lastFailed_ = false;
}

void HeartbeatLog::failed(HbFailure reason, int status, uint32_t nowMs) {
    lastFailed_ = true;
    lastFailMs_ = nowMs;
    reason_ = reasonText(reason, status);
    if (Absence* open = openAbsence()) open->reason = reason_;
}

void HeartbeatLog::tick(uint32_t nowMs) {
    if (!openAbsence() && lastFailed_ && nowMs - referenceMs_ >= ABSENCE_MS) {
        Absence absence = {};
        absence.startMs = referenceMs_;
        absence.open = true;
        absence.reason = reason_;
        absences_.push_back(absence);
    }
    if (!clock_.hasTime()) return;
    for (Absence& absence : absences_) {
        if (absence.startEpoch == 0) absence.startEpoch = clock_.toEpoch(absence.startMs, bootId_);
        if (!absence.open && absence.endEpoch == 0) {
            absence.endEpoch = clock_.toEpoch(absence.endMs, bootId_);
        }
    }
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
