#include "sync_orchestrator.h"

#include <string.h>

#include "trip_json.h"

namespace {
bool is2xx(int status) { return status >= 200 && status < 300; }
}  // namespace

bool SyncOrchestrator::due(uint32_t nowMs, bool justEnqueued) const {
    // O mesmo relógio atende SYNC-02 (fila não vazia) e SYNC-12 (heartbeat com a fila vazia).
    return justEnqueued || !attempted_ || nowMs - lastAttemptMs_ >= ROUND_MS;
}

bool SyncOrchestrator::configValid() {
    if (strncmp(baseUrl_, "https://", 8) != 0) {
        log_.log("config: API_BASE_URL must be https");
        return false;
    }
    if (deviceKey_[0] == '\0' || strcmp(deviceKey_, keyPlaceholder_) == 0) {
        log_.log("config: API_DEVICE_KEY missing");
        return false;
    }
    return true;
}

bool SyncOrchestrator::heartbeat(uint32_t nowMs) {
    attempted_ = true;
    lastAttemptMs_ = nowMs;
    const HttpHeaders headers = {{"X-Device-Key", deviceKey_}};
    int status = 0;
    if (!http_.post("/tirolesa/devices/heartbeat", headers, "", &status)) {
        networkFailed_ = true;
        if (monitor_) {
            monitor_->failed(http_.online() ? HbFailure::NoApiResponse : HbFailure::NoWifi, 0, nowMs);
        }
    } else if (is2xx(status)) {
        if (monitor_) monitor_->accepted(nowMs);
        return true;
    } else if (monitor_) {
        monitor_->failed(HbFailure::ApiStatus, status, nowMs);
    }
    log_.log("net: heartbeat failed");
    return false;
}

RoundResult SyncOrchestrator::sendTrips() {
    const HttpHeaders headers = {{"X-Device-Key", deviceKey_},
                                 {"Content-Type", "application/json"}};
    TripRecord record;
    while (queue_.peekOldest(&record)) {
        // Uma fila grande pode levar mais de 5 min: o heartbeat não espera a rodada acabar.
        const uint32_t now = millis_();
        if (now - lastAttemptMs_ >= ROUND_MS && !heartbeat(now)) return RoundResult::HeartbeatFailed;

        char body[TRIP_JSON_MAX];
        if (toBody(record, clock_, body, sizeof(body)) == 0) return RoundResult::Aborted;
        int status = 0;
        if (!http_.post("/tirolesa/trips", headers, body, &status)) {
            networkFailed_ = true;
            log_.log("net: trip send failed");
            return RoundResult::Aborted;
        }
        if (is2xx(status) || status == 409) {
            if (!queue_.removeOldest()) return RoundResult::Aborted;
        } else if (status == 400 || status == 422) {
            log_.log("sync: trip rejected, moved to deadletter");
            if (!queue_.moveOldestToDeadletter()) return RoundResult::Aborted;
        } else {
            // 5xx e status que a spec não cita: a viagem fica na fila.
            log_.log("net: trip send failed");
            return RoundResult::Aborted;
        }
    }
    return RoundResult::Done;
}

RoundResult SyncOrchestrator::runRound(uint32_t nowMs) {
    resetWifi_ = false;
    networkFailed_ = false;
    if (!configValid()) {
        attempted_ = true;
        lastAttemptMs_ = nowMs;
        if (monitor_) monitor_->failed(HbFailure::NotConfigured, 0, nowMs);
        return RoundResult::ConfigRejected;
    }

    RoundResult result = RoundResult::HeartbeatFailed;
    if (heartbeat(nowMs)) {
        if (timeHook_ && !clock_.hasTime() && queue_.size() > 0) timeHook_();
        result = sendTrips();
    }

    if (!networkFailed_) {
        failedRounds_ = 0;
    } else if (++failedRounds_ >= FAILURES_TO_RESET) {
        failedRounds_ = 0;
        resetWifi_ = true;
    }
    return result;
}
