// Estados da viagem na partida: Idle -> Open -> ArrivedPendingTags -> (Complete | TimedOut).
// (DEP-01..06, LORA-01, LORA-03, STO-01, STO-06, RFID-02, RFID-06, RFID-10, CFG-14). Não é thread-safe.
// Quem chama: onBeam/onArrived conforme os eventos, e tick() a cada volta do loop,
// antes de TagWindow::prune().
#pragma once

#include <stdint.h>

#include "event_log.h"
#include "lora_protocol.h"
#include "tag_window.h"
#include "trip_clock.h"
#include "trip_record.h"

class IdSource {
public:
    virtual ~IdSource() {}
    virtual void newUuid(char out[37]) = 0;  // UUID v4
    virtual uint32_t nextSeq() = 0;          // persistido, sempre crescente
    virtual uint32_t bootId() = 0;
};

class IStorageGauge {
public:
    virtual ~IStorageGauge() {}
    virtual bool full() = 0;
};

enum class ActionType {
    None,
    OpenTrip,           // frame = DEPART a enviar
    Grouped,
    IgnoredTripOpen,
    IgnoredStorageFull,
    Pending,            // frame = ACK
    DuplicateAck,       // frame = ACK
    Unknown,            // frame = ACK (LORA-01): seq sem viagem aberta
    Complete,           // record = viagem a gravar na fila
    TimedOut,
};

struct Action {
    ActionType type;
    Frame frame;
    TripRecord record;
};

class DepartureMachine {
public:
    DepartureMachine(uint16_t networkId, uint32_t tripTimeoutMs, uint32_t groupWindowMs,
                     IdSource& ids, IStorageGauge& storage, ILog& log)
        : networkId_(networkId),
          tripTimeoutMs_(tripTimeoutMs),
          groupWindowMs_(groupWindowMs),
          ids_(ids),
          storage_(storage),
          log_(log) {}

    Action onBeam(uint32_t cutAtMs);
    Action onArrived(uint16_t seq, uint32_t delayMs, uint32_t nowMs);
    Action tick(uint32_t nowMs, const TagWindow& window, const TripClock& clock);

    // Viagens concluídas desde o boot, por tipo (CFG-14). Timeout não conta.
    uint32_t tripsWithTag() const { return tripsWithTag_; }
    uint32_t tripsWithoutTag() const { return tripsWithoutTag_; }

    // Duração da última viagem concluída (CAL-01). Timeout não muda o valor.
    bool hasLastTrip() const { return hasLastTrip_; }
    uint32_t lastTripMs() const { return lastTripMs_; }

private:
    enum class State { Idle, Open, ArrivedPendingTags };

    uint16_t networkId_;
    uint32_t tripTimeoutMs_;
    uint32_t groupWindowMs_;
    IdSource& ids_;
    IStorageGauge& storage_;
    ILog& log_;

    State state_ = State::Idle;
    TripRecord trip_ = {};  // viagem aberta; depois de fechada, guarda startMs para o agrupamento
    bool opened_ = false;
    bool tagsCollected_ = false;
    bool hasArrived_ = false;
    uint16_t arrivedSeq_ = 0;  // último ARRIVED processado (LORA-03)
    uint32_t tripsWithTag_ = 0;
    uint32_t tripsWithoutTag_ = 0;
    bool hasLastTrip_ = false;
    uint32_t lastTripMs_ = 0;
};
