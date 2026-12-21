// Botão BOOT pressionado por 10 s, uma vez por pressionamento (CFG-08).
#pragma once

#include <stdint.h>

class BootHold {
public:
    static const uint32_t HOLD_MS = 10000;

    // true uma vez, quando o botão completa HOLD_MS pressionado.
    bool poll(bool pressed, uint32_t nowMs);

private:
    uint32_t sinceMs_ = 0;
    bool pressed_ = false;
    bool fired_ = false;
};
