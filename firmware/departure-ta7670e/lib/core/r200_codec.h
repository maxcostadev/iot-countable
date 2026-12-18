// Protocolo serial do leitor UHF R200 (RFID-01, RFID-04, RFID-07, RFID-11).
// Quadro: AA | Type | Cmd | PL_MSB | PL_LSB | Param[PL] | Checksum | DD
// Checksum = byte baixo da soma de Type até o último byte de Param.
#pragma once

#include <stddef.h>
#include <stdint.h>

static const size_t R200_COMMAND_MAX_BYTES = 45;  // a lista de canais
static const size_t R200_EPC_CHARS = 63;  // 62 dígitos hex + '\0'

// Os build* devolvem o número de bytes escritos, ou 0 se não cabe em `cap`.
size_t buildSetRegionUs(uint8_t* out, size_t cap);
// Canais da região US que ficam fora de 907,5-915 MHz; mandar depois da região.
size_t buildSetChannelsBrazil(uint8_t* out, size_t cap);
size_t buildSetPower(uint16_t dbm, uint8_t* out, size_t cap);
size_t buildMultiPoll(uint16_t count, uint8_t* out, size_t cap);
size_t buildStopPoll(uint8_t* out, size_t cap);

struct R200Event {
    enum Type { TagRead, Ack, Error };
    Type type;
    char epc[R200_EPC_CHARS];  // TagRead: hex maiúsculo
    uint8_t cmd;               // Ack: comando respondido
    uint8_t code;              // Error: 0x15 sem tag, 0x17 comando inválido
};

class R200Parser {
public:
    // true quando `b` completa um quadro que gera um evento. Lixo, checksum errado
    // e EPC que não cabe em R200Event::epc são descartados.
    bool feed(uint8_t b, R200Event* out);

private:
    static const size_t MAX_PARAM = 128;

    void drop(size_t n);

    uint8_t buf_[MAX_PARAM + 8];
    size_t len_ = 0;
};
