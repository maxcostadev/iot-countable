// Ausências de heartbeat: períodos de 5 min ou mais sem heartbeat aceito, com a última tentativa
// em falha, e as linhas em texto para a página da partida (HB-01..05, HB-09, HB-10, EDGE-02).
// Fica em /hb.json (as 50 mais recentes), então sobrevive ao interruptor (HB-07, HB-08).
// Com `lock`, cada chamada pública o usa: a netTask escreve e a portalTask lê.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "event_log.h"
#include "file_store.h"
#include "trip_clock.h"
#include "trip_queue.h"  // ILock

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

    static const size_t MAX_ABSENCES = 50;

    // Sem `store` o registro vive só na memória.
    HeartbeatLog(ILog& log, const TripClock& clock, uint32_t bootId, IFileStore* store = nullptr,
                 ILock* lock = nullptr)
        : log_(log), clock_(clock), bootId_(bootId), store_(store), lock_(lock) {}

    // Uma vez no boot, depois de TripQueue::begin() (que monta o sistema de arquivos).
    // Uma ausência que ficou aberta é encerrada no instante da última falha gravada (HB-08).
    void begin();

    void accepted(uint32_t nowMs) override;
    void failed(HbFailure reason, int status, uint32_t nowMs) override;
    // Abre a ausência aos 300000 ms e converte as horas quando a hora válida chega.
    // Chamar a cada volta do loop da netTask.
    void tick(uint32_t nowMs);
    // Da mais recente para a mais antiga.
    std::vector<AbsenceRow> rows(uint32_t nowMs) const;

private:
    struct Absence {
        bool thisBoot;            // false: lida do arquivo, só tem epoch e duração
        uint32_t startMs, endMs;  // millis do boot em curso
        int64_t startEpoch, endEpoch;  // 0 = sem hora
        uint32_t durationS;
        bool open;
        std::string reason;
    };

    class Guard {
    public:
        explicit Guard(ILock* lock) : lock_(lock) {
            if (lock_) lock_->lock();
        }
        ~Guard() {
            if (lock_) lock_->unlock();
        }

    private:
        ILock* lock_;
    };

    std::string timeText(int64_t epoch) const;
    Absence* openAbsence();
    void persist();

    ILog& log_;
    const TripClock& clock_;
    uint32_t bootId_;
    IFileStore* store_;
    ILock* lock_;
    std::vector<Absence> absences_;  // da mais antiga para a mais nova
    uint32_t referenceMs_ = 0;       // último heartbeat aceito, ou o boot
    bool lastFailed_ = false;
    uint32_t lastFailMs_ = 0;
    std::string reason_;
};
