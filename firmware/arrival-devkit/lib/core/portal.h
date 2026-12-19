// Páginas do portal: login, status, formulários e reinício (CFG-02..04, CFG-09, CFG-11).
// A API em /api/* (JSON, login por cookie) convive com as páginas HTML.
// Não conhece API_DEVICE_KEY nem API_BASE_URL. O adaptador só traduz o request.
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

#include "device_config.h"
#include "measurements.h"
#include "portal_sessions.h"

struct PortalRequest {
    std::string method;  // "GET" ou "POST"
    std::string path;
    std::string user;  // do HTTP Basic; vazio sem login
    std::string password;
    Form form;
    std::string cookie;  // cabeçalho Cookie, usado pela API
    uint32_t nowMs;      // millis() do request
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
    std::string body;  // HTML; JSON em /api/*
    PortalEffect effect;
    std::string ssid;          // só em ConnectWifi
    std::string wifiPassword;  // só em ConnectWifi
    std::string cookie;        // Set-Cookie; vazio = nenhum
};

class Portal {
public:
    // `departure`: mostra hora, fila e a potência do leitor.
    Portal(IConfigStore& store, const DeviceConfig& defaults, bool departure, RandomFill random)
        : store_(store), defaults_(defaults), departure_(departure), sessions_(random) {}

    PortalResponse handle(const PortalRequest& request, const PortalStatus& status);

    // Se o request traz o acesso ativo (e o renova). O adaptador só monta os dados da
    // partida quando há acesso.
    bool hasAccess(const PortalRequest& request);

    // Encerra o acesso parado; chamado no laço do adaptador.
    void expireSessions(uint32_t nowMs) { sessions_.expire(nowMs); }

private:
    PortalResponse api(const PortalRequest& request, const PortalStatus& status);
    PortalResponse save(const ApplyResult& result);
    std::string statusPage(const PortalStatus& status);

    IConfigStore& store_;
    DeviceConfig defaults_;
    bool departure_;
    PortalSessions sessions_;
};
