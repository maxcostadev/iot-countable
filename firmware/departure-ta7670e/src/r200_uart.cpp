#include "r200_uart.h"

namespace {
// Cabe o que o leitor manda enquanto o rádio LoRa bloqueia a task (~300 ms a 115200).
const size_t RX_BUFFER = 4096;
const uint16_t POLL_COUNT = 0xFFFF;
const uint8_t ERROR_INVALID_COMMAND = 0x17;
const uint8_t ACK_CHANNELS = 0xA9;
}  // namespace

void R200Uart::begin(uint8_t rxPin, uint8_t txPin, uint8_t powerDbm, uint32_t nowMs) {
    powerDbm_ = powerDbm;
    Serial2.setRxBufferSize(RX_BUFFER);  // só vale antes do begin
    Serial2.begin(115200, SERIAL_8N1, rxPin, txPin);
    watchdog_.start(nowMs);
}

void R200Uart::poll(uint32_t nowMs, TagWindow& window) {
    R200Event event;
    for (int pending = Serial2.available(); pending > 0; --pending) {
        if (!parser_.feed(static_cast<uint8_t>(Serial2.read()), &event)) continue;
        watchdog_.onFrame(nowMs);
        if (event.type == R200Event::TagRead) {
            window.add(event.epc, nowMs);
        } else if (event.type == R200Event::Error && event.code == ERROR_INVALID_COMMAND) {
            log_.log("rfid: invalid command");
        } else if (event.type == R200Event::Ack && event.cmd == ACK_CHANNELS) {
            log_.log("rfid: channels set");
        }
    }
    send(watchdog_.poll(nowMs));
}

void R200Uart::send(ReaderCommand command) {
    uint8_t frame[R200_COMMAND_MAX_BYTES];
    size_t len = 0;
    switch (command) {
        case ReaderCommand::None: return;
        case ReaderCommand::SetRegion: len = buildSetRegionUs(frame, sizeof(frame)); break;
        case ReaderCommand::SetChannels: len = buildSetChannelsBrazil(frame, sizeof(frame)); break;
        case ReaderCommand::SetPower: len = buildSetPower(powerDbm_, frame, sizeof(frame)); break;
        case ReaderCommand::MultiPoll: len = buildMultiPoll(POLL_COUNT, frame, sizeof(frame)); break;
    }
    Serial2.write(frame, len);
}
