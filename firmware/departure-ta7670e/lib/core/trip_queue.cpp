#include "trip_queue.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>

#include "trip_json.h"

namespace {
const size_t NAME_LEN = 15;  // 10 dígitos + ".json"

std::string path(const char* dir, uint32_t seq) {
    char out[32];
    snprintf(out, sizeof(out), "%s/%010lu.json", dir, static_cast<unsigned long>(seq));
    return out;
}

bool isTripFile(const std::string& name) {
    return name.size() == NAME_LEN && name.compare(10, 5, ".json") == 0 &&
           name.find_first_not_of("0123456789") == 10;
}
}  // namespace

bool TripQueue::begin() {
    Guard guard(lock_);
    if (!store_.mount()) {
        if (!store_.format()) return false;
        log_.log("storage formatted");
        if (!store_.mount()) return false;
    }

    std::vector<std::string> names;
    if (!store_.list("/q", &names)) return false;
    seqs_.clear();
    unstamped_.clear();
    for (const std::string& name : names) {
        if (isTripFile(name)) {
            seqs_.push_back(static_cast<uint32_t>(strtoul(name.c_str(), nullptr, 10)));
        } else {
            store_.remove(("/q/" + name).c_str());  // .tmp de uma gravação interrompida
        }
    }
    std::sort(seqs_.begin(), seqs_.end());
    return true;
}

bool TripQueue::push(const TripRecord& record) {
    Guard guard(lock_);
    if (!write(record)) {
        log_.log("storage: write failed");
        return false;
    }
    auto at = std::lower_bound(seqs_.begin(), seqs_.end(), record.seq);
    if (at == seqs_.end() || *at != record.seq) seqs_.insert(at, record.seq);
    if (record.startEpoch == 0 || record.endEpoch == 0) unstamped_.push_back(record.seq);
    return true;
}

bool TripQueue::write(const TripRecord& record) {
    char json[TRIP_JSON_MAX];
    const size_t len = toStored(record, json, sizeof(json));
    if (len == 0) return false;

    const std::string target = path("/q", record.seq);
    const std::string tmp = target + ".tmp";
    if (!store_.write(tmp.c_str(), json, len) || !store_.rename(tmp.c_str(), target.c_str())) {
        store_.remove(tmp.c_str());
        return false;
    }
    return true;
}

size_t TripQueue::persistEpochs(const TripClock& clock) {
    Guard guard(lock_);
    if (!clock.hasTime()) return 0;
    size_t written = 0;
    std::vector<uint32_t> retry;
    for (uint32_t seq : unstamped_) {
        if (!std::binary_search(seqs_.begin(), seqs_.end(), seq)) continue;  // já saiu da fila
        std::string json;
        TripRecord record;
        if (!store_.read(path("/q", seq).c_str(), &json) || !fromStored(json.c_str(), &record)) {
            continue;  // peekOldest() trata o arquivo ilegível
        }
        const int64_t start = clock.toEpoch(record.startMs, record.bootId);
        const int64_t end = clock.toEpoch(record.endMs, record.bootId);
        if (start == 0 || end == 0) continue;  // outro boot
        if (record.startEpoch == 0) record.startEpoch = start;
        if (record.endEpoch == 0) record.endEpoch = end;
        if (write(record)) {
            ++written;
        } else {
            retry.push_back(seq);
        }
    }
    unstamped_.swap(retry);
    return written;
}

bool TripQueue::peekOldest(TripRecord* out) {
    Guard guard(lock_);
    while (!seqs_.empty()) {
        std::string json;
        if (!store_.read(path("/q", seqs_.front()).c_str(), &json)) return false;
        if (fromStored(json.c_str(), out)) return true;
        log_.log("storage: corrupt record moved to deadletter");
        if (!deadletterOldest()) return false;
    }
    return false;
}

bool TripQueue::removeOldest() {
    Guard guard(lock_);
    if (seqs_.empty() || !store_.remove(path("/q", seqs_.front()).c_str())) return false;
    seqs_.erase(seqs_.begin());
    return true;
}

bool TripQueue::moveOldestToDeadletter() {
    Guard guard(lock_);
    return deadletterOldest();
}

bool TripQueue::deadletterOldest() {
    if (seqs_.empty()) return false;
    const uint32_t seq = seqs_.front();
    if (!store_.rename(path("/q", seq).c_str(), path("/dl", seq).c_str())) return false;
    seqs_.erase(seqs_.begin());
    return true;
}

size_t TripQueue::size() {
    Guard guard(lock_);
    return seqs_.size();
}

bool TripQueue::full() {
    Guard guard(lock_);
    return seqs_.size() >= maxTrips_ || store_.freeBytes() < MIN_FREE_BYTES;
}
