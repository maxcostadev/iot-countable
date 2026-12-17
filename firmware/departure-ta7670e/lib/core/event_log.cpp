#include "event_log.h"

void EventLog::log(const char* message) {
    events_[next_] = message;
    next_ = (next_ + 1) % CAPACITY;
    if (count_ < CAPACITY) ++count_;
}

std::vector<std::string> EventLog::snapshot() const {
    std::vector<std::string> out;
    out.reserve(count_);
    for (size_t i = 0; i < count_; ++i) {
        out.push_back(events_[(next_ + CAPACITY - count_ + i) % CAPACITY]);
    }
    return out;
}
