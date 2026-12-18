// Leituras recentes do R200 e os EPCs distintos de uma janela em torno do corte do feixe
// (RFID-02, RFID-03, RFID-05, CFG-15, CAL-03). Não é thread-safe.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "event_log.h"

static const uint8_t MAX_TRIP_TAGS = 2;  // passageiros por lançamento (RFID-08)
static const size_t EPC_CHARS = 63;  // 62 dígitos hex + '\0'

struct TagList {
    uint8_t count;
    char tags[MAX_TRIP_TAGS][EPC_CHARS];
};

// Uma tag lida há pouco, para a página de medições (CAL-03).
struct TagSeen {
    char epc[EPC_CHARS];
    uint32_t lastMs;  // última leitura
};

class TagWindow {
public:
    static const uint32_t WINDOW_MS = 2000;  // padrão: antes e depois do corte
    static const uint8_t RECENT = 5;

    // windowMs vem do RFID_WINDOW_MS (500 a 5000).
    explicit TagWindow(ILog& log, uint32_t windowMs = WINDOW_MS) : log_(log), windowMs_(windowMs) {}

    uint32_t windowMs() const { return windowMs_; }
    // As últimas 5 tags distintas, da mais recente para a mais antiga; sobrevivem ao prune().
    std::vector<TagSeen> lastTags() const;

    void add(const char* epc, uint32_t atMs);
    // EPCs distintos lidos em [beamMs-windowMs, beamMs+windowMs], na ordem da primeira leitura.
    // Passando de 2, ficam os 2 primeiros e o log registra `rfid: tag overflow`.
    size_t collect(uint32_t beamMs, TagList* out) const;
    // Descarta leituras com mais de 2 * windowMs. Chamar depois de DepartureMachine::tick().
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
    static const uint32_t MERGE_GAP_MS = 1000;  // não pode passar de 2 * windowMs (mínimo 500)

    ILog& log_;
    uint32_t windowMs_;
    TagSeen recent_[RECENT] = {};  // da mais recente para a mais antiga
    uint8_t recentCount_ = 0;
    Span spans_[CAPACITY];
    size_t count_ = 0;
};
