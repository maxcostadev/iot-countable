// Quadros LoRa trocados entre partida e chegada (LORA-05).
// Bytes, little-endian: networkId(2) type(1) seq(2) [delayMs(4), só ARRIVED] crc16(2).
// CRC16-CCITT (polinômio 0x1021, init 0xFFFF) sobre todos os bytes anteriores.
#pragma once

#include <stddef.h>
#include <stdint.h>

enum FrameType : uint8_t { FRAME_DEPART = 1, FRAME_ARRIVED = 2, FRAME_ACK = 3 };

struct Frame {
    uint16_t networkId;
    uint8_t type;  // FrameType
    uint16_t seq;
    uint32_t delayMs;  // só ARRIVED
};

static const size_t FRAME_MAX_BYTES = 11;

enum class DecodeResult { Ok, BadCrc, WrongNetwork, Malformed };

// Devolve o número de bytes escritos, ou 0 se o tipo é desconhecido ou não cabe em `cap`.
size_t encode(const Frame& frame, uint8_t* out, size_t cap);

// `out` só é preenchido quando o resultado é Ok.
DecodeResult decode(const uint8_t* data, size_t len, uint16_t networkId, Frame* out);
