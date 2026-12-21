// Quando há rodada e o que ela faz: heartbeat, depois as viagens da mais antiga para a mais nova
// (SYNC-01..09, SYNC-11..13, EDGE-01, HB-03). Só a netTask usa.
#pragma once

#include <stdint.h>

#include <string>
#include <utility>
#include <vector>

#include "event_log.h"
#include "heartbeat_log.h"
#include "trip_clock.h"
#include "trip_queue.h"

typedef std::vector<std::pair<std::string, std::string>> HttpHeaders;

class IHttpsClient {
public:
    virtual ~IHttpsClient() {}
    // POST em API_BASE_URL + path. false = sem resposta (rede, timeout de 10 s ou TLS).
    virtual bool post(const char* path, const HttpHeaders& headers, const char* body,
                      int* status) = 0;
    // false = sem Wi-Fi: separa `sem Wi-Fi` de `sem resposta da API` nas ausências (HB-03).
    virtual bool online() { return true; }
};

enum class RoundResult {
    ConfigRejected,   // URL ou token inválido: nenhum request saiu
    HeartbeatFailed,  // nenhuma viagem foi enviada
    Aborted,          // uma viagem falhou e ficou na fila
    Done,             // fila vazia
};

class SyncOrchestrator {
public:
    static const uint32_t ROUND_MS = 300000;
    static const uint8_t FAILURES_TO_RESET = 5;
    typedef uint32_t (*MillisFn)();
    typedef void (*TimeHook)();

    // Sem a rede configurada, as rodadas começam depois da tentativa de 30 s (SYNC-13, EDGE-01).
    static bool mayStart(bool connected, uint32_t nowMs) { return connected || nowMs >= 30000; }
    // Chamada entre o heartbeat e as viagens quando ainda não há hora: espera o NTP (STO-05).
    void setTimeHook(TimeHook hook) { timeHook_ = hook; }
    // Recebe cada tentativa de heartbeat, aceita ou recusada com o motivo (HB-03).
    void setHeartbeatMonitor(IHeartbeatMonitor* monitor) { monitor_ = monitor; }

    // Os ponteiros devem valer por toda a vida do objeto (constantes do config.h).
    SyncOrchestrator(IHttpsClient& http, TripQueue& queue, const TripClock& clock, ILog& log,
                     const char* baseUrl, const char* deviceKey, const char* keyPlaceholder,
                     MillisFn millisFn)
        : http_(http),
          queue_(queue),
          clock_(clock),
          log_(log),
          baseUrl_(baseUrl),
          deviceKey_(deviceKey),
          keyPlaceholder_(keyPlaceholder),
          millis_(millisFn) {}

    // justEnqueued: uma viagem foi gravada desde a última chamada.
    bool due(uint32_t nowMs, bool justEnqueued) const;
    RoundResult runRound(uint32_t nowMs);
    // true depois da 5ª rodada seguida sem rede; vale até a próxima runRound().
    bool shouldResetWifi() const { return resetWifi_; }

private:
    bool configValid();
    bool heartbeat(uint32_t nowMs);
    RoundResult sendTrips();

    IHttpsClient& http_;
    TripQueue& queue_;
    const TripClock& clock_;
    ILog& log_;
    const char* baseUrl_;
    const char* deviceKey_;
    const char* keyPlaceholder_;
    MillisFn millis_;
    TimeHook timeHook_ = nullptr;
    IHeartbeatMonitor* monitor_ = nullptr;

    bool attempted_ = false;
    uint32_t lastAttemptMs_ = 0;  // última rodada ou heartbeat
    bool networkFailed_ = false;  // na rodada em curso
    uint8_t failedRounds_ = 0;
    bool resetWifi_ = false;
};
