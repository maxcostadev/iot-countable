// Ra-01 SX1278 em 433 MHz, SF10, BW 125 kHz, sync 0x34, CRC (LORA-06).
// Recepção por polling, sem interrupção no DIO0. Use de uma só task. Igual nas duas placas.
#pragma once

#include <Arduino.h>

#include "event_log.h"
#include "lora_protocol.h"

struct LoraPins {
    uint8_t sck, miso, mosi, nss, rst, dio0;
};

class LoraRadio {
public:
    // false (e `lora: begin failed` no log) quando o rádio não responde.
    bool begin(const LoraPins& pins, ILog& log);
    // true quando chegou um quadro válido desta rede (LORA-05).
    bool poll(uint16_t networkId, Frame* out);
    // Síncrono: volta quando o pacote saiu (centenas de ms em SF10).
    void transmit(const Frame& frame);

private:
    bool ready_ = false;
};
