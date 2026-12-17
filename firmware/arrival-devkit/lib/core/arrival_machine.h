// Estados da chegada: Disarmed -> Armed(seq) -> Disarmed (ARR-01..05, LORA-01, LORA-04).
// Não é thread-safe. Quem chama: onDepart/onBeam conforme os eventos, tick() a cada volta.
#pragma once

#include <stdint.h>

#include "event_log.h"
#include "lora_protocol.h"

enum class ArrivalActionType {
    None,
    Ack,          // frame = ACK do DEPART
    SendArrived,  // frame = ARRIVED a enviar; chame stampDelay() antes de cada transmissão
    Orphan,
    Ignored,
    Timeout,
};

struct ArrivalAction {
    ArrivalActionType type;
    Frame frame;
};

class ArrivalMachine {
public:
    ArrivalMachine(uint16_t networkId, uint32_t tripTimeoutMs, uint32_t groupWindowMs, ILog& log)
        : networkId_(networkId),
          tripTimeoutMs_(tripTimeoutMs),
          groupWindowMs_(groupWindowMs),
          log_(log) {}

    ArrivalAction onDepart(uint16_t seq, uint32_t nowMs);
    ArrivalAction onBeam(uint32_t cutAtMs);
    ArrivalAction tick(uint32_t nowMs);
    bool armed() const { return armed_; }

    // delay_ms = tempo entre o último corte aceito e esta transmissão, para a partida
    // calcular end = recepção - delay_ms também nos reenvios (STO-01).
    void stampDelay(Frame* frame, uint32_t nowMs) const { frame->delayMs = nowMs - cutMs_; }

private:
    ArrivalAction timeOut();

    uint16_t networkId_;
    uint32_t tripTimeoutMs_;
    uint32_t groupWindowMs_;
    ILog& log_;

    bool armed_ = false;
    bool hasSeq_ = false;
    uint16_t seq_ = 0;  // último DEPART processado (LORA-04)
    uint32_t armedMs_ = 0;
    bool hasCut_ = false;
    uint32_t cutMs_ = 0;  // último corte que gerou ARRIVED (ARR-04)
};
