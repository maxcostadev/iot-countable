#include "net_client.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <string.h>
#include <sys/time.h>

namespace {
const int64_t EPOCH_2026 = 1767225600;  // antes disso o SNTP ainda não respondeu
const uint16_t TIMEOUT_MS = 10000;
// Faixa dos erros X.509 do mbedtls: certificado que não confere ou CA ilegível.
const int X509_ERROR_FIRST = -0x2FFF;
const int X509_ERROR_LAST = -0x2000;
}  // namespace

void ntpBegin() { configTime(0, 0, "pool.ntp.br"); }

bool ntpRead(int64_t* epochUtc, uint32_t* atMillis) {
    struct timeval now;
    gettimeofday(&now, nullptr);
    if (now.tv_sec < EPOCH_2026) return false;
    *epochUtc = now.tv_sec;
    *atMillis = millis() - static_cast<uint32_t>(now.tv_usec / 1000);
    return true;
}

bool HttpsClient::post(const char* path, const HttpHeaders& headers, const char* body,
                       int* status) {
    // o walk mede o DEPART com a rodada em curso: o começo dela aparece no serial
    log_.log(strstr(path, "heartbeat") ? "net: heartbeat" : "net: trip");

    WiFiClientSecure client;
    client.setCACert(rootCa_);
    client.setHandshakeTimeout(TIMEOUT_MS / 1000);
    HTTPClient http;
    http.setConnectTimeout(TIMEOUT_MS);
    http.setTimeout(TIMEOUT_MS);
    if (!http.begin(client, String(baseUrl_) + path)) return false;
    for (const auto& header : headers) {
        http.addHeader(header.first.c_str(), header.second.c_str());
    }
    // o HTTPClient não manda Content-Length para corpo vazio
    if (body[0] == '\0') http.addHeader("Content-Length", "0");

    const int code = http.POST(String(body));
    if (code <= 0) {
        char reason[64];
        const int tls = client.lastError(reason, sizeof(reason));
        if (tls >= X509_ERROR_FIRST && tls <= X509_ERROR_LAST) log_.log("tls: verify failed");
        http.end();
        return false;
    }
    http.end();
    *status = code;
    return true;
}
