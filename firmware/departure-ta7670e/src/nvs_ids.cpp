#include "nvs_ids.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>

namespace {
const char* const NAMESPACE = "ids";
const char* const KEY_BOOT = "boot";
const char* const KEY_SEQ = "seq";
}  // namespace

bool NvsIds::begin() {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, false)) return false;
    bootId_ = prefs.getUInt(KEY_BOOT, 0) + 1;
    seq_ = prefs.getUInt(KEY_SEQ, 0);
    const bool saved = prefs.putUInt(KEY_BOOT, bootId_) == sizeof(bootId_);
    prefs.end();
    return saved;
}

void NvsIds::newUuid(char out[37]) {
    // Com o Wi-Fi ligado o esp_random usa o ruído do rádio.
    uint8_t b[16];
    esp_fill_random(b, sizeof(b));
    b[6] = (b[6] & 0x0F) | 0x40;  // versão 4
    b[8] = (b[8] & 0x3F) | 0x80;  // variante RFC 4122
    snprintf(out, 37,
             "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x", b[0], b[1],
             b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14],
             b[15]);
}

uint32_t NvsIds::nextSeq() {
    ++seq_;
    // gravado antes de usar: o seq nunca se repete depois de desligar
    Preferences prefs;
    if (prefs.begin(NAMESPACE, false)) {
        prefs.putUInt(KEY_SEQ, seq_);
        prefs.end();
    }
    return seq_;
}
