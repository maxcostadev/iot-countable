#include "reliable_sender.h"

void ReliableSender::send(const Frame& frame, uint32_t nowMs) {
    frame_ = frame;
    lastMs_ = nowMs;
    attempts_ = 0;
    active_ = true;
    gaveUp_ = false;
}

void ReliableSender::onAck(uint16_t seq) {
    if (seq == frame_.seq) active_ = false;
}

bool ReliableSender::poll(uint32_t nowMs, Frame* toTransmit) {
    if (!active_) return false;
    // subtração sem sinal: continua certa quando o millis() dá a volta
    if (attempts_ > 0 && nowMs - lastMs_ < RETRY_MS) return false;
    if (attempts_ == MAX_ATTEMPTS) {
        active_ = false;
        gaveUp_ = true;
        return false;
    }
    ++attempts_;
    lastMs_ = nowMs;
    *toTransmit = frame_;
    return true;
}
