// Servidor do portal numa task própria no core 0 (CFG-02, CFG-08, CFG-10). A task é a única
// dona do Wi-Fi: atende o WebServer, roda o WifiSupervisor e lê o BOOT. Igual nas duas placas.
#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <string>
#include <vector>

#include "device_config.h"
#include "event_log.h"
#include "portal.h"

// EventLog com mutex, usável de qualquer task (não de ISR). Também escreve na serial,
// com o millis() na frente.
class SharedLog : public ILog {
public:
    SharedLog() : mutex_(xSemaphoreCreateMutex()) {}

    void log(const char* message) override;
    std::vector<std::string> snapshot();

private:
    SemaphoreHandle_t mutex_;
    EventLog events_;
};

struct PortalServerParams {
    DeviceConfig config;    // em uso, carregada no boot
    DeviceConfig defaults;  // do config.h
    bool departure;
    uint8_t bootPin;
    IConfigStore* store;
    SharedLog* log;
    // Só na partida (hora e fila); nullptr na chegada. Roda na task do portal.
    void (*fillStatus)(PortalStatus* status);
};

// Liga a rede própria, conecta à rede configurada e cria a portalTask. Uma vez, no boot.
void portalServerStart(const PortalServerParams& params);

// De qualquer task: desliga e religa a rede configurada (EDGE-01).
void portalServerRequestWifiReset();
