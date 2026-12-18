#include "beam_filter.h"

// Diferença com sinal: aguenta a volta do millis() e uma borda mais nova que nowMs.
bool BeamFilter::lasted(uint32_t nowMs) const {
    return static_cast<int32_t>(nowMs - changedMs_) >= static_cast<int32_t>(debounceMs_);
}

// Aplica o efeito do nível atual se ele já durou o bastante.
void BeamFilter::settle(uint32_t nowMs) {
    if (!lasted(nowMs)) return;
    if (!open_) {
        armed_ = true;
    } else if (armed_) {
        armed_ = false;
        pending_ = true;
        openingCounted_ = true;
        cutMs_ = changedMs_;
    }
}

void BeamFilter::onEdge(bool open, uint32_t atMs) {
    if (open == open_) return;
    settle(atMs);  // o nível que termina agora
    if (open_) {
        cuts_[next_] = {atMs - changedMs_, openingCounted_};
        next_ = (next_ + 1) % KEPT;
        if (count_ < KEPT) ++count_;
    } else {
        openingCounted_ = false;
    }
    open_ = open;
    changedMs_ = atMs;
}

bool BeamFilter::poll(uint32_t nowMs, uint32_t* cutAtMs) {
    settle(nowMs);
    if (!pending_) return false;
    pending_ = false;
    *cutAtMs = cutMs_;
    return true;
}

std::vector<BeamCut> BeamFilter::lastCuts() const {
    std::vector<BeamCut> out;
    for (uint8_t i = 1; i <= count_; ++i) out.push_back(cuts_[(next_ + KEPT - i) % KEPT]);
    return out;
}
