#include "trip_clock.h"

#include <time.h>

const char* const TripClock::ZERO_ISO = "0000-00-00T00:00:00-03:00";

void TripClock::anchor(int64_t epochUtc, uint32_t atMillis) {
    hasTime_ = true;
    anchorEpoch_ = epochUtc;
    anchorMillis_ = atMillis;
}

void TripClock::fromRtc(const RtcReading& reading, uint32_t atMillis) {
    if (!reading.found) {
        log_.log("rtc: not found");
    } else if (reading.oscStopped) {
        log_.log("rtc: time invalid");
    } else {
        anchor(reading.epochUtc, atMillis);
    }
}

void TripClock::fromNtp(int64_t epochUtc, uint32_t atMillis) {
    anchor(epochUtc, atMillis);
    hasNtp_ = true;
}

bool TripClock::rtcWriteDue(uint32_t nowMs) {
    if (!hasNtp_) return false;
    if (rtcWritten_ && nowMs - rtcWrittenMs_ < RTC_WRITE_MS) return false;
    rtcWritten_ = true;
    rtcWrittenMs_ = nowMs;
    return true;
}

int64_t TripClock::toEpoch(uint32_t eventMillis, uint32_t bootId) const {
    if (!hasTime_ || bootId != bootId_) return 0;
    // Com sinal: o evento pode ser anterior à hora obtida (STO-04). Arredonda para baixo.
    const int32_t diffMs = static_cast<int32_t>(eventMillis - anchorMillis_);
    int32_t seconds = diffMs / 1000;
    if (diffMs % 1000 < 0) --seconds;
    return anchorEpoch_ + seconds;
}

void TripClock::formatIso(int64_t epochUtc, char out[26]) {
    // O Brasil não tem horário de verão desde 2019: offset fixo.
    const time_t local = static_cast<time_t>(epochUtc - 3 * 3600);
    struct tm parts;
    gmtime_r(&local, &parts);
    strftime(out, 26, "%Y-%m-%dT%H:%M:%S-03:00", &parts);
}
