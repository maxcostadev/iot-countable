// DS3231 (ZS-042) no I2C: hora no boot e gravação do NTP (CLK-01..03, EDGE-04).
// begin() no setup; depois só a netTask chama write().
#pragma once

#include <Arduino.h>
#include <RTClib.h>

#include "trip_clock.h"

class RtcDs3231 {
public:
    // Devolve o que o chip disse; hora antes de 2026 vale como OSF (CLK-03).
    RtcReading begin(uint8_t sdaPin, uint8_t sclPin);
    // Grava a hora UTC e limpa o OSF. Sem o chip, não faz nada.
    void write(int64_t epochUtc);

private:
    RTC_DS3231 rtc_;
    bool found_ = false;
};
