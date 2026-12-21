#include "arrival_machine.h"

ArrivalAction ArrivalMachine::onDepart(uint16_t seq, uint32_t nowMs) {
    if (!hasSeq_ || seq != seq_) {
        hasSeq_ = true;
        seq_ = seq;
        armed_ = true;
        armedMs_ = nowMs;
    }
    return {ArrivalActionType::Ack, {networkId_, FRAME_ACK, seq, 0}};
}

ArrivalAction ArrivalMachine::onBeam(uint32_t cutAtMs) {
    // subtrações sem sinal: continuam certas quando o millis() dá a volta
    if (hasCut_ && cutAtMs - cutMs_ < groupWindowMs_) return {ArrivalActionType::Ignored, {}};
    // com sinal: o feixe pode ter aberto um pouco antes de o DEPART chegar
    if (armed_ && static_cast<int32_t>(cutAtMs - armedMs_) >=
                      static_cast<int32_t>(tripTimeoutMs_)) {
        timeOut();
    }
    if (!armed_) {
        log_.log("orphan arrival");
        return {ArrivalActionType::Orphan, {}};
    }
    armed_ = false;
    hasCut_ = true;
    cutMs_ = cutAtMs;
    return {ArrivalActionType::SendArrived, {networkId_, FRAME_ARRIVED, seq_, 0}};
}

ArrivalAction ArrivalMachine::tick(uint32_t nowMs) {
    if (armed_ && nowMs - armedMs_ >= tripTimeoutMs_) return timeOut();
    return {ArrivalActionType::None, {}};
}

ArrivalAction ArrivalMachine::timeOut() {
    armed_ = false;
    log_.log("arrival timeout");
    return {ArrivalActionType::Timeout, {}};
}
