// Quando mandar cada comando ao R200 (RFID-01, RFID-07, RFID-11, CAL-04): configuração no boot, leitura
// refeita quando o inventário acaba e reconfiguração quando o leitor emudece.
// Não bloqueia: um comando por poll().
#pragma once

#include <stdint.h>

#include "event_log.h"

enum class ReaderCommand { None, SetRegion, SetChannels, SetPower, MultiPoll };

class ReaderWatchdog {
public:
    static const uint32_t SPACING_MS = 100;  // entre os comandos da configuração
    static const uint32_t IDLE_MS = 500;     // sem quadro: o inventário acabou
    static const uint32_t SILENT_MS = 5000;  // sem quadro: leitor mudo

    explicit ReaderWatchdog(ILog& log) : log_(log) {}

    void start(uint32_t nowMs);
    // Um quadro válido chegou do leitor.
    void onFrame(uint32_t nowMs) {
        heardMs_ = nowMs;
        frameMs_ = nowMs;
        everHeard_ = true;
    }
    // Chegou um quadro válido nos últimos 5000 ms (CAL-04). Falso até o primeiro quadro.
    bool responding(uint32_t nowMs) const { return everHeard_ && nowMs - frameMs_ < SILENT_MS; }
    ReaderCommand poll(uint32_t nowMs);

private:
    static const uint8_t CONFIG_STEPS = 4;

    ILog& log_;
    uint8_t step_ = 0;  // próximo comando da configuração; CONFIG_STEPS = configurado
    bool sent_ = false;
    uint32_t sentMs_ = 0;
    uint32_t heardMs_ = 0;  // também reiniciado por start(): conta o silêncio
    uint32_t frameMs_ = 0;  // só o último quadro real
    bool everHeard_ = false;
};
