#include "wifi_supervisor.h"

void WifiSupervisor::setCredentials(const char* ssid, const char* password, uint32_t nowMs) {
    ssid_ = ssid;
    password_ = password;
    state_ = ssid_.empty() ? State::Idle : State::ConnectNow;
    sinceMs_ = nowMs;
}

WifiCommand WifiSupervisor::connect(uint32_t nowMs) {
    state_ = State::Connecting;
    sinceMs_ = nowMs;
    return WifiCommand::Connect;
}

WifiCommand WifiSupervisor::tick(uint32_t nowMs, bool connected) {
    if (resetRequested_) {
        resetRequested_ = false;
        if (state_ != State::Idle) state_ = State::ConnectNow;
        return WifiCommand::Reset;
    }
    // subtrações sem sinal: continuam certas quando o millis() dá a volta
    switch (state_) {
        case State::Idle:
            break;
        case State::ConnectNow:
            return connect(nowMs);  // `connected` aqui ainda é da rede anterior
        case State::Connecting:
            if (connected) {
                state_ = State::Connected;
            } else if (nowMs - sinceMs_ >= ATTEMPT_MS) {
                state_ = State::Waiting;
                sinceMs_ = nowMs;
                return WifiCommand::Disconnect;
            }
            break;
        case State::Connected:
            if (!connected) return connect(nowMs);
            break;
        case State::Waiting:
            if (connected) {
                state_ = State::Connected;
            } else if (nowMs - sinceMs_ >= RETRY_MS) {
                return connect(nowMs);
            }
            break;
    }
    return WifiCommand::None;
}
