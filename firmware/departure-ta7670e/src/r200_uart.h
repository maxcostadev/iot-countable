// Leitor UHF R200 na Serial2 (RFID-01, RFID-07). Os EPCs vão para o TagWindow.
// Use de uma só task (a tripTask).
#pragma once

#include <Arduino.h>

#include "event_log.h"
#include "r200_codec.h"
#include "reader_watchdog.h"
#include "tag_window.h"

class R200Uart {
public:
    explicit R200Uart(ILog& log) : log_(log), watchdog_(log) {}

    void begin(uint8_t rxPin, uint8_t txPin, uint8_t powerDbm, uint32_t nowMs);
    // Sem bloquear: lê o que chegou e manda no máximo um comando.
    void poll(uint32_t nowMs, TagWindow& window);
    // Chegou um quadro válido nos últimos 5000 ms (CAL-04).
    bool responding(uint32_t nowMs) const { return watchdog_.responding(nowMs); }

private:
    void send(ReaderCommand command);

    ILog& log_;
    ReaderWatchdog watchdog_;
    R200Parser parser_;
    uint8_t powerDbm_ = 0;
};
