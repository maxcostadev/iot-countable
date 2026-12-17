// Filtro do feixe (BEAM-02, BEAM-03): um corte por abertura que durou >= debounceMs.
// Só rearma depois de o contato ficar fechado por >= debounceMs.
// Guarda um corte pendente: chame poll() depois de cada onEdge() para não perder cortes.
#pragma once

#include <stdint.h>

class BeamFilter {
public:
    explicit BeamFilter(uint32_t debounceMs) : debounceMs_(debounceMs) {}

    // open = true: contato aberto, feixe cortado.
    void onEdge(bool open, uint32_t atMs);
    // true quando há um corte; cutAtMs recebe o instante da abertura.
    bool poll(uint32_t nowMs, uint32_t* cutAtMs);

private:
    bool lasted(uint32_t nowMs) const;
    void settle(uint32_t nowMs);

    uint32_t debounceMs_;
    uint32_t changedMs_ = 0;
    uint32_t cutMs_ = 0;
    bool open_ = false;
    bool armed_ = true;
    bool pending_ = false;
};
