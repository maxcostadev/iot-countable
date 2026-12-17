// Leituras recentes do R200 e os EPCs distintos de uma janela em torno do corte do feixe
// (RFID-02, RFID-03, RFID-05). Não é thread-safe.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "event_log.h"

static const uint8_t MAX_TRIP_TAGS = 2;  // passageiros por lançamento (RFID-08)
static const size_t EPC_CHARS = 63;  // 62 dígitos hex + '\0'

struct TagList {
    uint8_t count;
    char tags[MAX_TRIP_TAGS][EPC_CHARS];
};

class TagWindow {
public:
    static const uint32_t WINDOW_MS = 2000;  // antes e depois do corte

    explicit TagWindow(ILog& log) : log_(log) {}

    void add(const char* epc, uint32_t atMs);
    // EPCs distintos lidos em [beamMs-2000, beamMs+2000], na ordem da primeira leitura.
    // Passando de 2, ficam os 2 primeiros e o log registra `rfid: tag overflow`.
    size_t collect(uint32_t beamMs, TagList* out) const;
    // Descarta leituras com mais de 4000 ms. Chamar depois de DepartureMachine::tick().
    void prune(uint32_t nowMs);

private:
    // SPEC_DEVIATION: cada posição do anel é uma sequência de leituras do mesmo EPC, não uma leitura.
    // Reason: o R200 lê a mesma tag dezenas de vezes por segundo; 64 leituras cobririam menos de 1 s
    // e apagariam o começo da janela de 4 s. Com intervalos de até 1 s o resultado é o mesmo.
    struct Span {
        char epc[EPC_CHARS];
        uint32_t firstMs, lastMs;
    };
    static const size_t CAPACITY = 64;
    static const uint32_t MERGE_GAP_MS = 1000;  // não pode passar de 2 * WINDOW_MS

    ILog& log_;
    Span spans_[CAPACITY];
    size_t count_ = 0;
};
