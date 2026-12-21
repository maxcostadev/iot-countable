// Reenvio até o ACK(seq): a cada 1500 ms, no máximo 5 tentativas (LORA-02).
// Guarda um quadro por vez; um novo send() substitui o anterior.
#pragma once

#include <stdint.h>

#include "lora_protocol.h"

class ReliableSender {
public:
    static const uint32_t RETRY_MS = 1500;
    static const uint8_t MAX_ATTEMPTS = 5;

    // A primeira transmissão sai no próximo poll().
    void send(const Frame& frame, uint32_t nowMs);
    void onAck(uint16_t seq);
    // true quando há um quadro a transmitir agora.
    bool poll(uint32_t nowMs, Frame* toTransmit);
    // true quando a 5ª tentativa ficou sem ACK por RETRY_MS.
    bool gaveUp() const { return gaveUp_; }

private:
    Frame frame_ = {0, 0, 0, 0};
    uint32_t lastMs_ = 0;
    uint8_t attempts_ = 0;
    bool active_ = false;
    bool gaveUp_ = false;
};
