// Ausências de heartbeat: períodos de 5 min ou mais sem heartbeat aceito, com a última tentativa
// em falha, e as linhas em texto para a página da partida (HB-01..05, HB-09, HB-10, EDGE-02).
// Não é thread-safe: quem usa de mais de uma task protege com mutex.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "event_log.h"
#include "trip_clock.h"

enum class HbFailure {
    NoWifi,         // `sem Wi-Fi`
    NoApiResponse,  // `sem resposta da API`
    ApiStatus,      // `API respondeu <status>`
    NotConfigured,  // `API não configurada`
};

// Quem avisa cada tentativa de heartbeat (o SyncOrchestrator).
class IHeartbeatMonitor {
public:
    virtual ~IHeartbeatMonitor() {}
    virtual void accepted(uint32_t nowMs) = 0;
    virtual void failed(HbFailure reason, int status, uint32_t nowMs) = 0;
};

// Uma ausência pronta para a página, tudo em texto.
// start/end: `AAAA-MM-DD HH:MM:SS` (hora local), `sem hora` ou, no fim, `em andamento`.
// duration: `45 s`, `10 min 0 s` ou `1 h 2 min 5 s`.
struct AbsenceRow {
    std::string start, end, duration, reason;
};

class HeartbeatLog : public IHeartbeatMonitor {
public:
    static const uint32_t ABSENCE_MS = 300000;

    HeartbeatLog(ILog& log, const TripClock& clock, uint32_t bootId)
        : log_(log), clock_(clock), bootId_(bootId) {}

    void accepted(uint32_t nowMs) override;
    void failed(HbFailure reason, int status, uint32_t nowMs) override;
    // Abre a ausência aos 300000 ms e converte as horas quando a hora válida chega.
    // Chamar a cada volta do loop da netTask.
    void tick(uint32_t nowMs);
    // Da mais recente para a mais antiga.
    std::vector<AbsenceRow> rows(uint32_t nowMs) const;

private:
    struct Absence {
        uint32_t startMs, endMs;  // millis do boot em curso
        int64_t startEpoch, endEpoch;  // 0 = sem hora
        uint32_t durationS;
        bool open;
        std::string reason;
    };

    std::string timeText(int64_t epoch) const;
    Absence* openAbsence();

    ILog& log_;
    const TripClock& clock_;
    uint32_t bootId_;
    std::vector<Absence> absences_;  // da mais antiga para a mais nova
    uint32_t referenceMs_ = 0;       // último heartbeat aceito, ou o boot
    bool lastFailed_ = false;
    uint32_t lastFailMs_ = 0;
    std::string reason_;
};
