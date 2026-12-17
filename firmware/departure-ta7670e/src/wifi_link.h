// Rede própria sempre ligada + rede configurada (CFG-01, CFG-12). Executa os comandos do
// WifiSupervisor; Disconnect e Reset só mexem na estação, nunca na rede própria.
// Só a task do portal chama. Igual nas duas placas.
#pragma once

#include <Arduino.h>

#include "event_log.h"
#include "wifi_supervisor.h"

class WifiLink {
public:
    // Sobe a rede `<deviceId>-setup` com a senha apPassword.
    void begin(bool keepAp, const char* deviceId, const char* apPassword, ILog& log);
    void apply(WifiCommand command, const char* ssid, const char* password);
    // true só quando conectado à rede pedida no último Connect.
    bool connected() const;

private:
    String ssid_;
};
