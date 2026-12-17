// Log de eventos: interface ILog e um EventLog que guarda os últimos 20 (CFG-09).
// Não é thread-safe: quem usa de mais de uma task protege com mutex.
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

class ILog {
public:
    virtual ~ILog() {}
    virtual void log(const char* message) = 0;
};

class EventLog : public ILog {
public:
    static const size_t CAPACITY = 20;

    void log(const char* message) override;
    // Cópia dos eventos, do mais antigo para o mais novo.
    std::vector<std::string> snapshot() const;

private:
    std::string events_[CAPACITY];
    size_t next_ = 0;
    size_t count_ = 0;
};
