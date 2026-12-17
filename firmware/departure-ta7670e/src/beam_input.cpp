#include "beam_input.h"

void BeamInput::begin(uint8_t pin) {
    pin_ = pin;
    queue_ = xQueueCreate(QUEUE_EDGES, sizeof(Edge));
    pinMode(pin_, INPUT);
    attachInterruptArg(digitalPinToInterrupt(pin_), onChange, this, CHANGE);
}

void IRAM_ATTR BeamInput::onChange(void* self) {
    BeamInput* input = static_cast<BeamInput*>(self);
    const Edge edge = {digitalRead(input->pin_) == HIGH, millis()};
    BaseType_t woken = pdFALSE;
    if (xQueueSendFromISR(input->queue_, &edge, &woken) != pdTRUE) input->overflow_ = true;
    if (woken) portYIELD_FROM_ISR();
}

bool BeamInput::poll(BeamFilter& filter, uint32_t* cutAtMs) {
    // lido antes de esvaziar a fila: toda borda até aqui já está nela
    const uint32_t now = millis();
    Edge edge;
    while (xQueueReceive(queue_, &edge, 0) == pdTRUE) {
        filter.onEdge(edge.open, edge.atMs);
        if (filter.poll(edge.atMs, cutAtMs)) return true;  // o filtro guarda um só corte
    }
    if (overflow_) {  // bordas perdidas: volta ao nível atual do pino
        overflow_ = false;
        filter.onEdge(digitalRead(pin_) == HIGH, millis());
    }
    return filter.poll(now, cutAtMs);
}
