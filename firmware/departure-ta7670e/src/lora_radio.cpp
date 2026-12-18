#include "lora_radio.h"

#include <LoRa.h>
#include <SPI.h>

bool LoraRadio::begin(const LoraPins& pins, ILog& log) {
    // antes do LoRa.begin, que chama SPI.begin() sem pinos
    SPI.begin(pins.sck, pins.miso, pins.mosi, pins.nss);
    LoRa.setPins(pins.nss, pins.rst, pins.dio0);
    ready_ = LoRa.begin(433E6) == 1;
    if (!ready_) {
        log.log("lora: begin failed");
        return false;
    }
    LoRa.setSpreadingFactor(10);
    LoRa.setSignalBandwidth(125E3);
    LoRa.setSyncWord(0x34);
    LoRa.enableCrc();
    log.log("lora: begin ok");
    return true;
}

bool LoraRadio::poll(uint16_t networkId, Frame* out) {
    if (!ready_) return false;
    const int size = LoRa.parsePacket();
    if (size <= 0) return false;
    uint8_t data[FRAME_MAX_BYTES];
    size_t len = 0;
    while (LoRa.available() && len < sizeof(data)) data[len++] = static_cast<uint8_t>(LoRa.read());
    // maior que o maior quadro: não é nosso
    if (static_cast<size_t>(size) > sizeof(data)) return false;
    if (decode(data, len, networkId, out) != DecodeResult::Ok) return false;
    lastRssi_ = LoRa.packetRssi();
    lastSignalMs_ = millis();
    hasSignal_ = true;
    return true;
}

void LoraRadio::transmit(const Frame& frame) {
    if (!ready_) return;
    uint8_t data[FRAME_MAX_BYTES];
    const size_t len = encode(frame, data, sizeof(data));
    if (len == 0) return;
    LoRa.beginPacket();
    LoRa.write(data, len);
    LoRa.endPacket();  // o próximo parsePacket() volta a ouvir
}
