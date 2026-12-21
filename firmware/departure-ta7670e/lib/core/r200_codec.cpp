#include "r200_codec.h"

#include <string.h>

namespace {
const uint8_t HEADER = 0xAA;
const uint8_t TAIL = 0xDD;
const uint8_t TYPE_COMMAND = 0x00;
const uint8_t TYPE_RESPONSE = 0x01;
const uint8_t TYPE_NOTICE = 0x02;
const uint8_t CMD_REGION = 0x07;
const uint8_t CMD_POLL = 0x22;
const uint8_t CMD_MULTI_POLL = 0x27;
const uint8_t CMD_STOP = 0x28;
const uint8_t CMD_CHANNELS = 0xA9;
const uint8_t CMD_POWER = 0xB6;
const uint8_t CMD_ERROR = 0xFF;
const size_t OVERHEAD = 7;  // AA Type Cmd PL PL ... Checksum DD

uint8_t checksum(const uint8_t* data, size_t len) {
    uint8_t sum = 0;
    for (size_t i = 0; i < len; ++i) sum += data[i];
    return sum;
}

size_t buildCommand(uint8_t cmd, const uint8_t* param, size_t paramLen, uint8_t* out, size_t cap) {
    const size_t total = paramLen + OVERHEAD;
    if (cap < total) return 0;
    out[0] = HEADER;
    out[1] = TYPE_COMMAND;
    out[2] = cmd;
    out[3] = 0;
    out[4] = static_cast<uint8_t>(paramLen);
    if (paramLen) memcpy(out + 5, param, paramLen);
    out[5 + paramLen] = checksum(out + 1, paramLen + 4);
    out[6 + paramLen] = TAIL;
    return total;
}

// Param da notificação de tag: RSSI(1) PC(2) EPC(n) CRC(2).
bool parseTag(const uint8_t* param, size_t len, char* epc) {
    if (len < 5) return false;
    const size_t bytes = static_cast<size_t>(param[1] >> 3) * 2;  // palavras de 16 bits no PC
    if (bytes == 0 || bytes + 5 > len || bytes * 2 >= R200_EPC_CHARS) return false;
    static const char HEX_DIGITS[] = "0123456789ABCDEF";
    for (size_t i = 0; i < bytes; ++i) {
        epc[2 * i] = HEX_DIGITS[param[3 + i] >> 4];
        epc[2 * i + 1] = HEX_DIGITS[param[3 + i] & 0x0F];
    }
    epc[2 * bytes] = '\0';
    return true;
}
}  // namespace

size_t buildSetRegionUs(uint8_t* out, size_t cap) {
    const uint8_t us = 0x02;
    return buildCommand(CMD_REGION, &us, 1, out, cap);
}

size_t buildSetChannelsBrazil(uint8_t* out, size_t cap) {
    // Centro do canal = 902,25 MHz + índice * 0,5 MHz. Os índices 11 a 25 caem em 907,5-915 MHz.
    const uint8_t LAST_LOW = 10;
    const uint8_t FIRST_HIGH = 26;
    const uint8_t LAST_HIGH = 51;
    const uint8_t COUNT = (LAST_LOW + 1) + (LAST_HIGH - FIRST_HIGH + 1);
    uint8_t param[1 + COUNT];
    size_t len = 0;
    param[len++] = COUNT;
    for (uint8_t ch = 0; ch <= LAST_LOW; ++ch) param[len++] = ch;
    for (uint8_t ch = FIRST_HIGH; ch <= LAST_HIGH; ++ch) param[len++] = ch;
    return buildCommand(CMD_CHANNELS, param, len, out, cap);
}

size_t buildSetPower(uint16_t dbm, uint8_t* out, size_t cap) {
    const uint16_t centi = static_cast<uint16_t>(dbm * 100);
    const uint8_t param[] = {static_cast<uint8_t>(centi >> 8), static_cast<uint8_t>(centi & 0xFF)};
    return buildCommand(CMD_POWER, param, sizeof(param), out, cap);
}

size_t buildMultiPoll(uint16_t count, uint8_t* out, size_t cap) {
    const uint8_t param[] = {CMD_POLL, static_cast<uint8_t>(count >> 8),
                             static_cast<uint8_t>(count & 0xFF)};
    return buildCommand(CMD_MULTI_POLL, param, sizeof(param), out, cap);
}

size_t buildStopPoll(uint8_t* out, size_t cap) {
    return buildCommand(CMD_STOP, nullptr, 0, out, cap);
}

void R200Parser::drop(size_t n) {
    len_ -= n;
    memmove(buf_, buf_ + n, len_);
}

bool R200Parser::feed(uint8_t b, R200Event* out) {
    buf_[len_++] = b;
    // Num quadro inválido só o AA é descartado: o resto pode conter o próximo quadro.
    while (len_ > 0) {
        if (buf_[0] != HEADER) {
            drop(1);
            continue;
        }
        if (len_ < 5) return false;
        const size_t paramLen = (static_cast<size_t>(buf_[3]) << 8) | buf_[4];
        if (paramLen > MAX_PARAM) {
            drop(1);
            continue;
        }
        const size_t total = paramLen + OVERHEAD;
        if (len_ < total) return false;
        if (buf_[total - 1] != TAIL || checksum(buf_ + 1, paramLen + 4) != buf_[total - 2]) {
            drop(1);
            continue;
        }

        const uint8_t type = buf_[1];
        const uint8_t cmd = buf_[2];
        const uint8_t* param = buf_ + 5;
        R200Event event = {R200Event::Ack, {0}, 0, 0};
        bool emit = false;
        if (type == TYPE_NOTICE && cmd == CMD_POLL) {
            event.type = R200Event::TagRead;
            emit = parseTag(param, paramLen, event.epc);
        } else if (type == TYPE_RESPONSE && cmd == CMD_ERROR) {
            event.type = R200Event::Error;
            event.code = paramLen ? param[0] : 0;
            emit = true;
        } else if (type == TYPE_RESPONSE) {
            event.cmd = cmd;
            emit = true;
        }
        drop(total);
        if (emit) {
            *out = event;
            return true;
        }
    }
    return false;
}
