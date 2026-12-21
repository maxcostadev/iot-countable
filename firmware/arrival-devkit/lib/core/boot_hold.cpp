#include "boot_hold.h"

bool BootHold::poll(bool pressed, uint32_t nowMs) {
    if (!pressed) {
        pressed_ = false;
        fired_ = false;
        return false;
    }
    if (!pressed_) {
        pressed_ = true;
        sinceMs_ = nowMs;
    }
    // subtração sem sinal: continua certa quando o millis() dá a volta
    if (fired_ || nowMs - sinceMs_ < HOLD_MS) return false;
    fired_ = true;
    return true;
}
