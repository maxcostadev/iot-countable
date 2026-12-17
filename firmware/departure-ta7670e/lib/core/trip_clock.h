// Hora da partida: DS3231 no boot ou NTP, conversão millis -> epoch -> ISO-8601 -03:00
// (STO-02, STO-04, STO-05, CLK-01..03, EDGE-04). Não é thread-safe.
#pragma once

#include <stdint.h>

#include "event_log.h"

struct RtcReading {
    bool found;       // o DS3231 respondeu no I2C
    bool oscStopped;  // flag OSF: a hora do chip não vale
    int64_t epochUtc;
};

class TripClock {
public:
    static const uint32_t RTC_WRITE_MS = 3600000;
    static const char* const ZERO_ISO;

    // bootId = boot em curso: só os millis dele podem ser convertidos.
    TripClock(ILog& log, uint32_t bootId) : log_(log), bootId_(bootId) {}

    void fromRtc(const RtcReading& reading, uint32_t atMillis);
    void fromNtp(int64_t epochUtc, uint32_t atMillis);
    // true na primeira hora NTP e depois a cada 3600000 ms; quem recebe true grava no DS3231.
    bool rtcWriteDue(uint32_t nowMs);

    bool hasTime() const { return hasTime_; }
    // Epoch do instante `eventMillis`, ou 0 sem hora válida ou se o evento é de outro boot.
    int64_t toEpoch(uint32_t eventMillis, uint32_t bootId) const;
    static void formatIso(int64_t epochUtc, char out[26]);

private:
    void anchor(int64_t epochUtc, uint32_t atMillis);

    ILog& log_;
    uint32_t bootId_;
    bool hasTime_ = false;
    int64_t anchorEpoch_ = 0;
    uint32_t anchorMillis_ = 0;
    bool hasNtp_ = false;
    bool rtcWritten_ = false;
    uint32_t rtcWrittenMs_ = 0;
};
