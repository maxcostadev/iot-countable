#include "reader_watchdog.h"

void ReaderWatchdog::start(uint32_t nowMs) {
    step_ = 0;
    sent_ = false;
    heardMs_ = nowMs;
}

ReaderCommand ReaderWatchdog::poll(uint32_t nowMs) {
    if (step_ >= CONFIG_STEPS && nowMs - heardMs_ >= SILENT_MS) {
        log_.log("rfid: reader silent");
        start(nowMs);
    }

    ReaderCommand command = ReaderCommand::None;
    if (step_ < CONFIG_STEPS) {
        if (sent_ && nowMs - sentMs_ < SPACING_MS) return ReaderCommand::None;
        static const ReaderCommand SEQUENCE[CONFIG_STEPS] = {
            ReaderCommand::SetRegion, ReaderCommand::SetChannels, ReaderCommand::SetPower,
            ReaderCommand::MultiPoll};
        command = SEQUENCE[step_++];
    } else if (nowMs - heardMs_ >= IDLE_MS && nowMs - sentMs_ >= IDLE_MS) {
        command = ReaderCommand::MultiPoll;
    } else {
        return ReaderCommand::None;
    }
    sent_ = true;
    sentMs_ = nowMs;
    return command;
}
