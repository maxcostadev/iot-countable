#include "departure_machine.h"

namespace {
Action makeAction(ActionType type) {
    Action action = {};
    action.type = type;
    return action;
}
}  // namespace

Action DepartureMachine::onBeam(uint32_t cutAtMs) {
    if (opened_ && cutAtMs - trip_.startMs < groupWindowMs_) {
        return makeAction(ActionType::Grouped);
    }
    if (state_ != State::Idle) {
        log_.log("departure ignored: trip open");
        return makeAction(ActionType::IgnoredTripOpen);
    }
    if (storage_.full()) {
        log_.log("storage full");
        return makeAction(ActionType::IgnoredStorageFull);
    }

    trip_ = TripRecord();
    ids_.newUuid(trip_.id);
    trip_.seq = ids_.nextSeq();
    trip_.bootId = ids_.bootId();
    trip_.startMs = cutAtMs;
    state_ = State::Open;
    opened_ = true;
    tagsCollected_ = false;

    Action action = makeAction(ActionType::OpenTrip);
    action.frame = {networkId_, FRAME_DEPART, static_cast<uint16_t>(trip_.seq), 0};
    return action;
}

// SPEC_DEVIATION: Unknown também devolve o ACK (o design não lista quadro nesse caso).
// Reason: LORA-01 manda responder ACK(seq) a todo ARRIVED com CRC válido.
Action DepartureMachine::onArrived(uint16_t seq, uint32_t delayMs, uint32_t nowMs) {
    Action action = makeAction(ActionType::Unknown);
    action.frame = {networkId_, FRAME_ACK, seq, 0};

    if (state_ == State::Open && seq == static_cast<uint16_t>(trip_.seq)) {
        trip_.endMs = nowMs - delayMs;
        state_ = State::ArrivedPendingTags;
        hasArrived_ = true;
        arrivedSeq_ = seq;
        action.type = ActionType::Pending;
    } else if (hasArrived_ && seq == arrivedSeq_) {
        action.type = ActionType::DuplicateAck;
    }
    return action;
}

Action DepartureMachine::tick(uint32_t nowMs, const TagWindow& window, const TripClock& clock) {
    if (state_ == State::Idle) return makeAction(ActionType::None);

    const uint32_t elapsed = nowMs - trip_.startMs;
    // As tags são colhidas quando a janela fecha: um ARRIVED tardio não as acharia mais.
    if (!tagsCollected_ && elapsed >= window.windowMs()) {
        window.collect(trip_.startMs, &trip_.tags);
        tagsCollected_ = true;
    }

    if (state_ == State::ArrivedPendingTags && tagsCollected_) {
        trip_.startEpoch = clock.toEpoch(trip_.startMs, trip_.bootId);
        trip_.endEpoch = clock.toEpoch(trip_.endMs, trip_.bootId);
        state_ = State::Idle;
        hasLastTrip_ = true;
        lastTripMs_ = trip_.endMs - trip_.startMs;
        if (trip_.tags.count > 0) {
            ++tripsWithTag_;
        } else {
            ++tripsWithoutTag_;
            log_.log("trip without tag");
        }
        Action action = makeAction(ActionType::Complete);
        action.record = trip_;
        return action;
    }
    if (state_ == State::Open && elapsed >= tripTimeoutMs_) {
        state_ = State::Idle;
        log_.log("departure incomplete: trip timeout");
        return makeAction(ActionType::TimedOut);
    }
    return makeAction(ActionType::None);
}
