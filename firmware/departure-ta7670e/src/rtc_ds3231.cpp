#include "rtc_ds3231.h"

#include <Wire.h>

RtcReading RtcDs3231::begin(uint8_t sdaPin, uint8_t sclPin) {
    Wire.begin(sdaPin, sclPin);
    RtcReading reading = {false, false, 0};
    found_ = rtc_.begin(&Wire);
    reading.found = found_;
    if (found_) {
        const DateTime now = rtc_.now();
        reading.oscStopped = rtc_.lostPower() || now.year() < 2026;
        reading.epochUtc = now.unixtime();
    }
    return reading;
}

void RtcDs3231::write(int64_t epochUtc) {
    if (found_) rtc_.adjust(DateTime(static_cast<uint32_t>(epochUtc)));
}
