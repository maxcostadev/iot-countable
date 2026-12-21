#include "portal_server.h"

#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_system.h>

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

const size_t MAX_BODY = 1024;  // os formulários do portal têm poucas centenas de bytes

struct PortalContext {
    explicit PortalContext(const PortalServerParams& p)
        : params(p),
          portal(*p.store, p.defaults, p.departure, esp_fill_random),
          mutex(xSemaphoreCreateMutex()) {}

    PortalServerParams params;
    Portal portal;
    // o servidor HTTP tem a própria task: o mutex cobre o Portal e o Wi-Fi, que a portalTask usa
    SemaphoreHandle_t mutex;
    WifiLink link;
    WifiSupervisor wifi;
    BootHold boot;
};

// A página não leva nenhum dado da placa: não passa pelo Portal nem pede login.
esp_err_t sendPage(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");  // um firmware novo traz outra página
    return httpd_resp_send(req, reinterpret_cast<const char*>(PAGE_START), PAGE_END - PAGE_START);
}

const char* statusLine(int status) {
    switch (status) {
        case 200: return "200 OK";
        case 400: return "400 Bad Request";
        case 401: return "401 Unauthorized";
        case 404: return "404 Not Found";
        default: return "500 Internal Server Error";
    }
}

// false quando o corpo é grande demais ou a conexão falhou no meio.
bool readBody(httpd_req_t* req, std::string* body) {
    if (req->content_len > MAX_BODY) return false;
    body->resize(req->content_len);
    size_t got = 0;
    while (got < body->size()) {
        const int n = httpd_req_recv(req, &(*body)[got], body->size() - got);
        if (n <= 0) return false;
        got += static_cast<size_t>(n);
    }
    return true;
}

std::string header(httpd_req_t* req, const char* name) {
    char value[256];
    if (httpd_req_get_hdr_value_str(req, name, value, sizeof(value)) != ESP_OK) return "";
    return value;
}

esp_err_t handleRequest(httpd_req_t* req) {
    PortalContext& ctx = *static_cast<PortalContext*>(req->user_ctx);
    const std::string uri(req->uri);
    const std::string path = uri.substr(0, uri.find('?'));
    if (req->method == HTTP_GET && path == "/") return sendPage(req);

    PortalRequest request;
    if (req->method == HTTP_GET) request.method = "GET";
    if (req->method == HTTP_POST) request.method = "POST";
    request.path = path;
    request.cookie = header(req, "Cookie");
    std::string body;
    if (!readBody(req, &body)) return ESP_FAIL;  // fecha a conexão
    request.form = parseForm(body);

    xSemaphoreTake(ctx.mutex, portMAX_DELAY);
    request.nowMs = millis();
    PortalStatus status;
    const bool connected = ctx.link.connected();
    if (connected) status.network = WiFi.SSID().c_str();
    status.ip = (connected ? WiFi.localIP() : WiFi.softAPIP()).toString().c_str();
    status.events = ctx.params.log->snapshot();
    status.config = ctx.params.config;
    // fila, ausências e medições só são montadas para quem já entrou
    if (ctx.params.fillStatus && ctx.portal.hasAccess(request)) ctx.params.fillStatus(&status);
    const PortalResponse response = ctx.portal.handle(request, status);
    xSemaphoreGive(ctx.mutex);

    httpd_resp_set_status(req, statusLine(response.status));
    httpd_resp_set_type(req, "application/json");
    // o servidor guarda só o ponteiro: `response` vive até o envio
    if (!response.cookie.empty()) httpd_resp_set_hdr(req, "Set-Cookie", response.cookie.c_str());
    const esp_err_t sent = httpd_resp_send(req, response.body.data(), response.body.size());

    if (response.effect == PortalEffect::ConnectWifi) {
        delay(SEND_MS);
        xSemaphoreTake(ctx.mutex, portMAX_DELAY);
        ctx.wifi.setCredentials(response.ssid.c_str(), response.wifiPassword.c_str(), millis());
        xSemaphoreGive(ctx.mutex);
    } else if (response.effect == PortalEffect::Reboot) {
        delay(SEND_MS);
        ESP.restart();
    }
    return sent;
}

// Atende várias conexões: uma conexão vazia do navegador não segura as outras.
void startServer(PortalContext& ctx) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.core_id = 0;
    config.task_priority = 1;
    config.stack_size = 8192;
    config.lru_purge_enable = true;  // cheio, fecha a conexão parada há mais tempo
    config.uri_match_fn = httpd_uri_match_wildcard;
    httpd_handle_t server = nullptr;
    if (httpd_start(&server, &config) != ESP_OK) {
        ctx.params.log->log("portal: server failed");
        return;
    }
    // uma rota por método: fora a página, tudo passa pelo Portal, que exige o login
    for (const httpd_method_t method : {HTTP_GET, HTTP_POST}) {
        httpd_uri_t route = {};
        route.uri = "/*";
        route.method = method;
        route.handler = handleRequest;
        route.user_ctx = &ctx;
        httpd_register_uri_handler(server, &route);
    }
}

void portalTask(void* arg) {
    PortalContext& ctx = *static_cast<PortalContext*>(arg);
    const DeviceConfig& config = ctx.params.config;

    pinMode(ctx.params.bootPin, INPUT_PULLUP);
    ctx.link.begin(ctx.wifi.apEnabled(), config.deviceId, config.apPassword, *ctx.params.log);
    ctx.wifi.setCredentials(config.ssid, config.wifiPassword, millis());
    startServer(ctx);

    for (;;) {
        if (ctx.boot.poll(digitalRead(ctx.params.bootPin) == LOW, millis())) {
            ctx.params.log->log("portal: config reset by BOOT");
            ctx.params.store->clear();
            delay(SEND_MS);
            ESP.restart();
        }
        xSemaphoreTake(ctx.mutex, portMAX_DELAY);
        ctx.portal.expireSessions(millis());
        if (g_wifiReset.exchange(false)) ctx.wifi.requestReset();
        ctx.link.apply(ctx.wifi.tick(millis(), ctx.link.connected()), ctx.wifi.ssid(),
                       ctx.wifi.password());
        xSemaphoreGive(ctx.mutex);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

}  // namespace

void portalServerStart(const PortalServerParams& params) {
    PortalContext* context = new PortalContext(params);  // vive até o reinício
    xTaskCreatePinnedToCore(portalTask, "portal", 8192, context, 1, nullptr, 0);
}

void portalServerRequestWifiReset() { g_wifiReset = true; }
