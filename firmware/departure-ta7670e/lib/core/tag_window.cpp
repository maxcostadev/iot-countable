#include "tag_window.h"

#include <stdio.h>
#include <string.h>

void TagWindow::add(const char* epc, uint32_t atMs) {
    // a tag lida agora vai para o começo de recent_, sem repetir o EPC
    uint8_t at = 0;
    while (at < recentCount_ && strcmp(recent_[at].epc, epc) != 0) ++at;
    if (at == recentCount_) {
        if (recentCount_ < RECENT) ++recentCount_;
        at = recentCount_ - 1;
    }
    for (; at > 0; --at) recent_[at] = recent_[at - 1];
    snprintf(recent_[0].epc, EPC_CHARS, "%s", epc);
    recent_[0].lastMs = atMs;

    for (size_t i = 0; i < count_; ++i) {
        Span& span = spans_[i];
        if (atMs - span.lastMs <= MERGE_GAP_MS && strcmp(span.epc, epc) == 0) {
            span.lastMs = atMs;
            return;
        }
    }
    size_t slot = count_;
    if (count_ < CAPACITY) {
        ++count_;
    } else {
        slot = 0;  // anel cheio: sai a sequência lida há mais tempo
        for (size_t i = 1; i < count_; ++i) {
            if (atMs - spans_[i].lastMs > atMs - spans_[slot].lastMs) slot = i;
        }
    }
    snprintf(spans_[slot].epc, EPC_CHARS, "%s", epc);
    spans_[slot].firstMs = atMs;
    spans_[slot].lastMs = atMs;
}

size_t TagWindow::collect(uint32_t beamMs, TagList* out) const {
    const uint32_t lo = beamMs - windowMs_;
    const uint32_t hi = beamMs + windowMs_;

    // Sequências que tocam a janela, ordenadas pela primeira leitura dentro dela.
    // As diferenças com sinal valem através da volta do millis().
    size_t order[CAPACITY];
    int32_t offset[CAPACITY];
    size_t found = 0;
    for (size_t i = 0; i < count_; ++i) {
        const Span& span = spans_[i];
        if (static_cast<int32_t>(span.lastMs - lo) < 0 ||
            static_cast<int32_t>(hi - span.firstMs) < 0) {
            continue;
        }
        const int32_t first = static_cast<int32_t>(span.firstMs - lo);
        const int32_t start = first > 0 ? first : 0;
        size_t at = found++;
        for (; at > 0 && offset[at - 1] > start; --at) {
            offset[at] = offset[at - 1];
            order[at] = order[at - 1];
        }
        offset[at] = start;
        order[at] = i;
    }

    out->count = 0;
    bool overflow = false;
    for (size_t i = 0; i < found; ++i) {
        const char* epc = spans_[order[i]].epc;
        bool seen = false;
        for (uint8_t t = 0; t < out->count && !seen; ++t) seen = strcmp(out->tags[t], epc) == 0;
        if (seen) continue;
        if (out->count == MAX_TRIP_TAGS) {
            overflow = true;
            continue;
        }
        snprintf(out->tags[out->count++], EPC_CHARS, "%s", epc);
    }
    if (overflow) log_.log("rfid: tag overflow");
    return out->count;
}

void TagWindow::prune(uint32_t nowMs) {
    size_t kept = 0;
    for (size_t i = 0; i < count_; ++i) {
        if (nowMs - spans_[i].lastMs > 2 * windowMs_) continue;
        if (kept != i) spans_[kept] = spans_[i];
        ++kept;
    }
    count_ = kept;
}

std::vector<TagSeen> TagWindow::lastTags() const {
    return std::vector<TagSeen>(recent_, recent_ + recentCount_);
}
