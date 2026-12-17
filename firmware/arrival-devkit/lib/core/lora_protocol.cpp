#include "lora_protocol.h"

namespace {

const size_t SHORT_BYTES = 7;  // DEPART e ACK

uint16_t crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(data[i] << 8);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                                 : static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

size_t frameBytes(uint8_t type) {
    if (type == FRAME_DEPART || type == FRAME_ACK) return SHORT_BYTES;
    if (type == FRAME_ARRIVED) return FRAME_MAX_BYTES;
    return 0;
}

void put(uint8_t* out, uint32_t value, size_t bytes) {
    for (size_t i = 0; i < bytes; ++i) out[i] = static_cast<uint8_t>(value >> (8 * i));
}

uint32_t get(const uint8_t* data, size_t bytes) {
    uint32_t value = 0;
    for (size_t i = 0; i < bytes; ++i) value |= static_cast<uint32_t>(data[i]) << (8 * i);
    return value;
}

}  // namespace

size_t encode(const Frame& frame, uint8_t* out, size_t cap) {
    const size_t len = frameBytes(frame.type);
    if (len == 0 || cap < len) return 0;
    put(out, frame.networkId, 2);
    out[2] = frame.type;
    put(out + 3, frame.seq, 2);
    if (frame.type == FRAME_ARRIVED) put(out + 5, frame.delayMs, 4);
    put(out + len - 2, crc16(out, len - 2), 2);
    return len;
}

DecodeResult decode(const uint8_t* data, size_t len, uint16_t networkId, Frame* out) {
    if (len != SHORT_BYTES && len != FRAME_MAX_BYTES) return DecodeResult::Malformed;
    if (get(data + len - 2, 2) != crc16(data, len - 2)) return DecodeResult::BadCrc;
    if (get(data, 2) != networkId) return DecodeResult::WrongNetwork;
    if (frameBytes(data[2]) != len) return DecodeResult::Malformed;

    out->networkId = networkId;
    out->type = data[2];
    out->seq = static_cast<uint16_t>(get(data + 3, 2));
    out->delayMs = data[2] == FRAME_ARRIVED ? get(data + 5, 4) : 0;
    return DecodeResult::Ok;
}
