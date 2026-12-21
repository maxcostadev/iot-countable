// NTP (pool.ntp.br) e HTTPS com a CA raiz do config.h (SYNC-09). Só a netTask usa, e só
// depois de o Wi-Fi ter conectado.
#pragma once

#include <Arduino.h>
#include <WiFi.h>

#include "event_log.h"
#include "sync_orchestrator.h"

// Liga o SNTP, em UTC. Uma vez.
void ntpBegin();
// false enquanto não há hora. atMillis = millis() do instante em que o segundo epochUtc começou.
bool ntpRead(int64_t* epochUtc, uint32_t* atMillis);

class HttpsClient : public IHttpsClient {
public:
    // Os ponteiros devem valer por toda a vida do objeto (constantes do config.h).
    HttpsClient(const char* baseUrl, const char* rootCa, ILog& log)
        : baseUrl_(baseUrl), rootCa_(rootCa), log_(log) {}

    bool post(const char* path, const HttpHeaders& headers, const char* body,
              int* status) override;
    // Estado real do Wi-Fi: separa `sem Wi-Fi` de `sem resposta da API` (HB-03).
    bool online() override { return WiFi.status() == WL_CONNECTED; }

private:
    const char* baseUrl_;
    const char* rootCa_;
    ILog& log_;
};
