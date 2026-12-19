// Páginas do portal: login, status, formulários e reinício (CFG-02..04, CFG-09, CFG-11).
// Não conhece API_DEVICE_KEY nem API_BASE_URL. O adaptador só traduz o request.
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

#include "device_config.h"
#include "measurements.h"

struct PortalRequest {
    std::string method;  // "GET" ou "POST"
    std::string path;
    std::string user;  // do HTTP Basic; vazio sem login
    std::string password;
    Form form;
};

// Uma ausência de heartbeat já em texto (HB-04); a partida a monta do HeartbeatLog.
struct PortalAbsence {
    std::string start, end, duration, reason;
};

struct PortalStatus {
    std::string network;  // SSID conectado; vazio sem conexão
    std::string ip;
    std::vector<std::string> events;  // EventLog::snapshot()
    bool restartNeeded = false;       // gravado diferente do em uso (UI-27)
    DeviceConfig config;              // em uso, carregada no boot
    std::string time;                 // só na partida; vazio sem hora
    size_t queueSize = 0;             // só na partida
    size_t tripsWithTag = 0;          // só na partida: concluídas desde o boot (CFG-14)
    size_t tripsWithoutTag = 0;       // só na partida
    Measurements measurements;            // CAL-01..06; a chegada só usa cortes e sinal
    std::vector<PortalAbsence> absences;  // só na partida; da mais recente para a mais antiga
};

enum class PortalEffect { None, ConnectWifi, Reboot };

struct PortalResponse {
    int status;
    std::string body;  // HTML
    PortalEffect effect;
    std::string ssid;          // só em ConnectWifi
    std::string wifiPassword;  // só em ConnectWifi
};

class Portal {
public:
    // `departure`: mostra hora, fila e a potência do leitor.
    Portal(IConfigStore& store, const DeviceConfig& defaults, bool departure)
        : store_(store), defaults_(defaults), departure_(departure) {}

    PortalResponse handle(const PortalRequest& request, const PortalStatus& status);

private:
    PortalResponse save(const ApplyResult& result);
    std::string statusPage(const PortalStatus& status);

    IConfigStore& store_;
    DeviceConfig defaults_;
    bool departure_;
};
