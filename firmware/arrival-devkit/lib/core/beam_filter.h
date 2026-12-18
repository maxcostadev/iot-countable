// Filtro do feixe (BEAM-02, BEAM-03): um corte por abertura que durou >= debounceMs.
// Só rearma depois de o contato ficar fechado por >= debounceMs.
// Guarda um corte pendente: chame poll() depois de cada onEdge() para não perder cortes.
#pragma once

#include <stdint.h>

#include <vector>

// Uma abertura do contato já fechada (CAL-02).
struct BeamCut {
    uint32_t durationMs;
    bool counted;  // virou corte; false = menor que debounceMs ou repique
};

class BeamFilter {
public:
    explicit BeamFilter(uint32_t debounceMs) : debounceMs_(debounceMs) {}

    // open = true: contato aberto, feixe cortado.
    void onEdge(bool open, uint32_t atMs);
    // true quando há um corte; cutAtMs recebe o instante da abertura.
    bool poll(uint32_t nowMs, uint32_t* cutAtMs);
    // As últimas 5 aberturas fechadas, da mais recente para a mais antiga, inclusive as que
    // não contaram (CAL-02).
    std::vector<BeamCut> lastCuts() const;

private:
    bool lasted(uint32_t nowMs) const;
    void settle(uint32_t nowMs);

    static const uint8_t KEPT = 5;

    uint32_t debounceMs_;
    uint32_t changedMs_ = 0;
    uint32_t cutMs_ = 0;
    bool open_ = false;
    bool armed_ = true;
    bool pending_ = false;
    bool openingCounted_ = false;
    BeamCut cuts_[KEPT] = {};  // anel; a próxima gravação vai em next_
    uint8_t next_ = 0;
    uint8_t count_ = 0;
};
