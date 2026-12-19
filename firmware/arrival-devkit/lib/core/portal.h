// API do portal em /api/*: login por cookie, status, ajustes e reinício (CFG-02..04, CFG-09,
// CFG-11), sempre em JSON. A página em `/` não leva dado nenhum e é entregue pelo adaptador.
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
    Form form;
    std::string cookie;  // cabeçalho Cookie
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
    std::string body;  // JSON
    PortalEffect effect;
    std::string ssid;          // só em ConnectWifi
    std::string wifiPassword;  // só em ConnectWifi
    std::string cookie;        // Set-Cookie; vazio = nenhum
};

// Corpo `application/x-www-form-urlencoded` -> campos (`+` é espaço, `%XX` é um byte).
// Um `%` sem dois dígitos hexadecimais fica como está.
Form parseForm(const std::string& body);

class Portal {
public:
    // `departure`: responde hora, fila e os ajustes do leitor.
    Portal(IConfigStore& store, const DeviceConfig& defaults, bool departure, RandomFill random)
        : store_(store), defaults_(defaults), departure_(departure), sessions_(random) {}

    PortalResponse handle(const PortalRequest& request, const PortalStatus& status);

    // Se o request traz o acesso ativo (e o renova). O adaptador só monta os dados da
    // partida quando há acesso.
    bool hasAccess(const PortalRequest& request);

    // Encerra o acesso parado; chamado no laço do adaptador.
    void expireSessions(uint32_t nowMs) { sessions_.expire(nowMs); }

private:
    IConfigStore& store_;
    DeviceConfig defaults_;
    bool departure_;
    PortalSessions sessions_;
};
