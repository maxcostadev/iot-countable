// Quando conectar, desistir, tentar de novo e religar o Wi-Fi (CFG-01, CFG-04, CFG-12, EDGE-01).
// Tentativa de 30 s; sem conexão, nova tentativa 5 min depois. A rede própria nunca desliga.
#pragma once

#include <stdint.h>

#include <string>

// Connect: conectar com ssid()/password(). Disconnect: parar de tentar.
// Reset: desligar o Wi-Fi da rede configurada; o Connect vem no tick seguinte.
enum class WifiCommand { None, Connect, Disconnect, Reset };

class WifiSupervisor {
public:
    static const uint32_t ATTEMPT_MS = 30000;
    static const uint32_t RETRY_MS = 300000;

    // ssid vazio = sem rede configurada. Conecta no próximo tick().
    void setCredentials(const char* ssid, const char* password, uint32_t nowMs);
    WifiCommand tick(uint32_t nowMs, bool connected);
    void requestReset() { resetRequested_ = true; }
    bool apEnabled() const { return true; }

    const char* ssid() const { return ssid_.c_str(); }
    const char* password() const { return password_.c_str(); }

private:
    enum class State { Idle, ConnectNow, Connecting, Connected, Waiting };

    WifiCommand connect(uint32_t nowMs);

    std::string ssid_;
    std::string password_;
    State state_ = State::Idle;
    uint32_t sinceMs_ = 0;
    bool resetRequested_ = false;
};
