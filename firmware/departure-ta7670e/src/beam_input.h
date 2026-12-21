// Fotocélula num GPIO (BEAM-01): contato aberto = HIGH = feixe cortado.
// A ISR só registra as bordas; o debounce é do BeamFilter. Igual nas duas placas.
#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "beam_filter.h"

class BeamInput {
public:
    // Sem pull-up interno: a fiação leva o pull-up externo de 10 kOhm.
    void begin(uint8_t pin);
    // Repassa as bordas ao filtro e devolve um corte por chamada: chame até dar false.
    bool poll(BeamFilter& filter, uint32_t* cutAtMs);

private:
    struct Edge {
        bool open;
        uint32_t atMs;
    };
    static const UBaseType_t QUEUE_EDGES = 64;
    static void IRAM_ATTR onChange(void* self);

    QueueHandle_t queue_ = nullptr;
    volatile bool overflow_ = false;
    uint8_t pin_ = 0;
};
