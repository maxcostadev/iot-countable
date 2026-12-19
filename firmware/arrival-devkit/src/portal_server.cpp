#include "portal_server.h"

#include <WebServer.h>
#include <WiFi.h>
#include <esp_system.h>
#include <mbedtls/base64.h>

#include <atomic>

#include "boot_hold.h"
#include "wifi_link.h"
#include "wifi_supervisor.h"

void SharedLog::log(const char* message) {
    Serial.printf("[%lu] %s\n", static_cast<unsigned long>(millis()), message);
    xSemaphoreTake(mutex_, portMAX_DELAY);
    events_.log(message);
    xSemaphoreGive(mutex_);
}

std::vector<std::string> SharedLog::snapshot() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    std::vector<std::string> out = events_.snapshot();
    xSemaphoreGive(mutex_);
    return out;
}

namespace {

// A interface compactada, embutida por board_build.embed_files (portal-ui/build.mjs).
extern const uint8_t PAGE_START[] asm("_binary_src_portal_html_gz_start");
extern const uint8_t PAGE_END[] asm("_binary_src_portal_html_gz_end");

const uint32_t SEND_MS = 500;  // tempo para a resposta chegar antes de mexer no Wi-Fi

std::atomic<bool> g_wifiReset(false);

struct PortalContext {
    explicit PortalContext(const PortalServerParams& p)
        : params(p),
          portal(*p.store, p.defaults, p.departure, esp_fill_random),
          server(80) {}

    PortalServerParams params;
    Portal portal;
    WebServer server;
    WifiLink link;
    WifiSupervisor wifi;
    BootHold boot;
};

// "Basic base64(usuario:senha)"; sem cabeçalho válido, os dois ficam vazios.
void readLogin(const String& header, std::string* user, std::string* password) {
    if (!header.startsWith("Basic ")) return;
    const char* encoded = header.c_str() + 6;
    unsigned char text[200];
    size_t len = 0;
    if (mbedtls_base64_decode(text, sizeof(text), &len,
                              reinterpret_cast<const unsigned char*>(encoded),
                              strlen(encoded)) != 0) {
        return;
    }
    const std::string decoded(reinterpret_cast<char*>(text), len);
    const size_t colon = decoded.find(':');
    if (colon == std::string::npos) return;
    *user = decoded.substr(0, colon);
    *password = decoded.substr(colon + 1);
}

// A página não leva nenhum dado da placa: não passa pelo Portal nem pede login.
void sendPage(WebServer& server) {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");  // um firmware novo traz outra página
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<PGM_P>(PAGE_START),
                  PAGE_END - PAGE_START);
}

void handleRequest(PortalContext& ctx) {
    WebServer& server = ctx.server;
    if (server.method() == HTTP_GET && server.uri() == "/") {
        sendPage(server);
        return;
    }

    PortalRequest request;
    if (server.method() == HTTP_GET) request.method = "GET";
    if (server.method() == HTTP_POST) request.method = "POST";
    request.path = server.uri().c_str();
    request.nowMs = millis();
    readLogin(server.header("Authorization"), &request.user, &request.password);
    request.cookie = server.header("Cookie").c_str();
    for (int i = 0; i < server.args(); ++i) {
        request.form[server.argName(i).c_str()] = server.arg(i).c_str();
    }

    PortalStatus status;
    const bool connected = ctx.link.connected();
    if (connected) status.network = WiFi.SSID().c_str();
    status.ip = (connected ? WiFi.localIP() : WiFi.softAPIP()).toString().c_str();
    status.events = ctx.params.log->snapshot();
    status.config = ctx.params.config;
    // fila, ausências e medições só são montadas para quem já entrou
    if (ctx.params.fillStatus && ctx.portal.hasAccess(request)) ctx.params.fillStatus(&status);

    const PortalResponse response = ctx.portal.handle(request, status);
    const bool api = request.path.compare(0, 5, "/api/") == 0;
    // na API o login é a tela da interface: o cabeçalho abriria a janela do navegador
    if (response.status == 401 && !api) {
        server.sendHeader("WWW-Authenticate", "Basic realm=\"tirolesa\"");
    }
    if (!response.cookie.empty()) server.sendHeader("Set-Cookie", response.cookie.c_str());
    server.send(response.status, api ? "application/json" : "text/html; charset=utf-8",
                response.body.c_str());

    if (response.effect == PortalEffect::ConnectWifi) {
        delay(SEND_MS);
        ctx.wifi.setCredentials(response.ssid.c_str(), response.wifiPassword.c_str(), millis());
    } else if (response.effect == PortalEffect::Reboot) {
        delay(SEND_MS);
        ESP.restart();
    }
}

void portalTask(void* arg) {
    PortalContext& ctx = *static_cast<PortalContext*>(arg);
    const DeviceConfig& config = ctx.params.config;

    pinMode(ctx.params.bootPin, INPUT_PULLUP);
    ctx.link.begin(ctx.wifi.apEnabled(), config.deviceId, config.apPassword, *ctx.params.log);
    ctx.wifi.setCredentials(config.ssid, config.wifiPassword, millis());

    static const char* headers[] = {"Authorization", "Cookie"};
    ctx.server.collectHeaders(headers, 2);
    // sem rotas registradas: fora a página, tudo passa pelo Portal, que exige o login
    ctx.server.onNotFound([&ctx]() { handleRequest(ctx); });
    ctx.server.begin();

    for (;;) {
        ctx.server.handleClient();
        ctx.portal.expireSessions(millis());
        if (ctx.boot.poll(digitalRead(ctx.params.bootPin) == LOW, millis())) {
            ctx.params.log->log("portal: config reset by BOOT");
            ctx.params.store->clear();
            delay(SEND_MS);
            ESP.restart();
        }
        if (g_wifiReset.exchange(false)) ctx.wifi.requestReset();
        ctx.link.apply(ctx.wifi.tick(millis(), ctx.link.connected()), ctx.wifi.ssid(),
                       ctx.wifi.password());
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

}  // namespace

void portalServerStart(const PortalServerParams& params) {
    PortalContext* context = new PortalContext(params);  // vive até o reinício
    xTaskCreatePinnedToCore(portalTask, "portal", 8192, context, 1, nullptr, 0);
}

void portalServerRequestWifiReset() { g_wifiReset = true; }
