#include "portal.h"

#include <stdio.h>

#include "portal_json.h"

namespace {

std::string escapeHtml(const std::string& text) {
    std::string out;
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

std::string number(unsigned long value) {
    char text[24];
    snprintf(text, sizeof(text), "%lu", value);
    return text;
}

std::string page(const std::string& content) {
    return "<!DOCTYPE html><html lang=\"pt-br\"><head><meta charset=\"utf-8\">"
           "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
           "<title>Tirolesa</title></head><body>" +
           content + "</body></html>";
}

PortalResponse reply(int status, const std::string& content,
                     PortalEffect effect = PortalEffect::None) {
    return PortalResponse{status, page(content), effect, "", "", ""};
}

std::string input(const char* label, const char* name, const std::string& value) {
    return std::string("<p><label>") + label + "<br><input name=\"" + name + "\" value=\"" +
           escapeHtml(value) + "\"></label></p>";
}

// Senha nunca é preenchida: em branco mantém a atual.
std::string passwordInput(const char* label, const char* name) {
    return std::string("<p><label>") + label + " (em branco mantém)<br><input type=\"password\" "
           "name=\"" + name + "\"></label></p>";
}

std::string form(const char* action, const std::string& fields, const char* button) {
    return std::string("<form method=\"post\" action=\"") + action + "\">" + fields +
           "<p><button>" + button + "</button></p></form>";
}

const char* const NO_MEASURE = "sem medição";

std::string seconds(uint32_t ms) {  // `31,4 s`
    const uint32_t tenths = (ms + 50) / 100;
    return number(tenths / 10) + "," + number(tenths % 10) + " s";
}

std::string age(uint32_t nowMs, uint32_t thenMs) {  // `há 3 s`
    return "há " + number((nowMs - thenMs) / 1000) + " s";
}

std::string measurementsSection(const Measurements& m, bool departure) {
    std::string html = "<h2>Medições</h2>";
    if (departure) {
        html += "<p>Última viagem: " + (m.hasTripDuration ? seconds(m.tripDurationMs) : NO_MEASURE) +
                "</p>";
    }
    html += "<p>Cortes do feixe: ";
    if (m.cuts.empty()) html += NO_MEASURE;
    else {
        html += "</p><ul>";
        for (const MeasuredCut& c : m.cuts) {
            html += "<li>" + number(c.durationMs) + " ms: " + (c.counted ? "contou" : "não contou") +
                    "</li>";
        }
        html += "</ul><p>";
    }
    html += "</p>";
    if (departure) {
        html += "<p>Tags lidas: ";
        if (m.tags.empty()) html += NO_MEASURE;
        else {
            html += "</p><ul>";
            for (const MeasuredTag& t : m.tags) {
                html += "<li>" + escapeHtml(t.epc) + " (" + age(m.nowMs, t.lastMs) + ")</li>";
            }
            html += "</ul><p>";
        }
        html += "</p><p>Leitor: " +
                std::string(m.readerResponding ? "respondendo" : "sem resposta") + "</p>";
    }
    html += "<p>Sinal LoRa: ";
    if (m.hasSignal) {
        char dbm[16];
        snprintf(dbm, sizeof(dbm), "%d", m.signalDbm);
        html += std::string(dbm) + " dBm (" + age(m.nowMs, m.signalMs) + ")";
    } else {
        html += NO_MEASURE;
    }
    return html + "</p>";
}

const char* const BACK = "<p><a href=\"/\">Voltar</a></p>";

PortalResponse json(int status, const std::string& body = "{}") {
    return PortalResponse{status, body, PortalEffect::None, "", "", ""};
}

// Valor de `session` no cabeçalho Cookie; vazio quando não há.
std::string sessionToken(const std::string& cookie) {
    static const std::string NAME = "session=";
    size_t start = 0;
    while ((start = cookie.find_first_not_of(' ', start)) != std::string::npos) {
        size_t end = cookie.find(';', start);
        if (end == std::string::npos) end = cookie.size();
        if (cookie.compare(start, NAME.size(), NAME) == 0) {
            return cookie.substr(start + NAME.size(), end - start - NAME.size());
        }
        start = end + 1;
    }
    return "";
}

std::string field(const Form& form, const char* name) {
    const Form::const_iterator it = form.find(name);
    return it == form.end() ? "" : it->second;
}

}  // namespace

PortalResponse Portal::handle(const PortalRequest& request, const PortalStatus& status) {
    if (request.path.compare(0, 5, "/api/") == 0) return api(request, status);
    if (request.user != status.config.portalUser ||
        request.password != status.config.portalPassword) {
        return reply(401, "<p>Login necessário</p>");
    }
    const bool get = request.method == "GET";
    const bool post = request.method == "POST";
    if (get && request.path == "/") {
        return PortalResponse{200, statusPage(status), PortalEffect::None, "", "", ""};
    }
    if (post && request.path == "/wifi") {
        const ApplyResult result = applyWifi(request.form, loadConfig(store_, defaults_));
        PortalResponse response = save(result);
        if (response.status == 200) {
            response.effect = PortalEffect::ConnectWifi;
            response.ssid = result.next.ssid;
            response.wifiPassword = result.next.wifiPassword;
        }
        return response;
    }
    if (post && request.path == "/params") {
        return save(applyParams(request.form, loadConfig(store_, defaults_), departure_));
    }
    if (post && request.path == "/reboot") {
        return reply(200, "<p>Reiniciando...</p>", PortalEffect::Reboot);
    }
    return reply(404, std::string("<p>Página não encontrada</p>") + BACK);
}

bool Portal::hasAccess(const PortalRequest& request) {
    return sessions_.valid(sessionToken(request.cookie), request.nowMs);
}

PortalResponse Portal::api(const PortalRequest& request, const PortalStatus& status) {
    const bool get = request.method == "GET";
    const bool post = request.method == "POST";
    const std::string& path = request.path;

    if (post && path == "/api/login") {
        if (field(request.form, "user") != status.config.portalUser ||
            field(request.form, "password") != status.config.portalPassword) {
            return json(401, deviceJson(status.config.deviceId));
        }
        PortalResponse response = json(200);
        response.cookie = "session=" + sessions_.open(request.nowMs) +
                          "; Path=/; HttpOnly; SameSite=Strict";
        return response;
    }

    const bool known = (get && (path == "/api/status" || path == "/api/config")) ||
                       (post && (path == "/api/logout" || path == "/api/wifi" ||
                                 path == "/api/params" || path == "/api/reboot"));
    if (!known) return json(404);

    const std::string token = sessionToken(request.cookie);
    if (!sessions_.valid(token, request.nowMs)) {
        return json(401, deviceJson(status.config.deviceId));
    }

    if (path == "/api/logout") {
        sessions_.close(token);
        return json(200);
    }
    if (path == "/api/reboot") {
        PortalResponse response = json(200);
        response.effect = PortalEffect::Reboot;
        return response;
    }

    const DeviceConfig saved = loadConfig(store_, defaults_);
    if (path == "/api/status") {
        PortalStatus current = status;
        current.restartNeeded = restartNeeded(saved, status.config, departure_);
        return json(200, statusJson(current, departure_));
    }
    if (path == "/api/config") return json(200, configJson(saved, status.config, departure_));

    const bool wifi = path == "/api/wifi";
    const ApplyResult result =
        wifi ? applyWifi(request.form, saved) : applyParams(request.form, saved, departure_);
    if (!result.ok) return json(400, fieldJson(result.field));
    if (!store_.save(result.next)) return json(500);
    PortalResponse response = json(200);
    if (wifi) {
        response.effect = PortalEffect::ConnectWifi;
        response.ssid = result.next.ssid;
        response.wifiPassword = result.next.wifiPassword;
    }
    return response;
}

PortalResponse Portal::save(const ApplyResult& result) {
    if (!result.ok) {
        return reply(400, std::string("<p>Nada foi salvo. Campo recusado: ") + result.field +
                              "</p>" + BACK);
    }
    if (!store_.save(result.next)) {
        return reply(500, std::string("<p>Falha ao gravar. Nada foi salvo.</p>") + BACK);
    }
    return reply(200, std::string("<p>Salvo. A rede Wi-Fi conecta agora; os demais valores "
                                  "valem depois de reiniciar.</p>") +
                          BACK);
}

std::string Portal::statusPage(const PortalStatus& status) {
    // formulários mostram o que está gravado, para um novo envio não desfazer o anterior
    const DeviceConfig saved = loadConfig(store_, defaults_);

    std::string html = "<h1>" + escapeHtml(status.config.deviceId) + "</h1><p>Rede: " +
                       (status.network.empty() ? "sem conexão" : escapeHtml(status.network)) +
                       "</p><p>IP: " + escapeHtml(status.ip) + "</p>";
    if (departure_) {
        html += "<p>Hora: " + (status.time.empty() ? "sem hora" : escapeHtml(status.time)) +
                "</p><p>Fila: " + number(status.queueSize) + "</p><p>Viagens com tag: " +
                number(status.tripsWithTag) + "</p><p>Viagens sem tag: " +
                number(status.tripsWithoutTag) + "</p><h2>Ausências</h2>";
        if (status.absences.empty()) html += "<p>Nenhuma ausência registrada</p>";
        else {
            html += "<ul>";
            for (const PortalAbsence& a : status.absences) {
                html += "<li>Início: " + escapeHtml(a.start) + " - Fim: " + escapeHtml(a.end) +
                        " - Duração: " + escapeHtml(a.duration) + " - Motivo: " +
                        escapeHtml(a.reason) + "</li>";
            }
            html += "</ul>";
        }
    }

    html += measurementsSection(status.measurements, departure_);

    html += "<h2>Rede Wi-Fi</h2>" +
            form("/wifi",
                 input("SSID", "ssid", saved.ssid) + passwordInput("Senha", "password"),
                 "Salvar e conectar");

    std::string fields =
        input("Nome da placa", "device_id", saved.deviceId) +
        input("NETWORK_ID", "network_id", number(saved.networkId)) +
        input("Timeout da viagem (ms)", "trip_timeout_ms", number(saved.tripTimeoutMs)) +
        input("Janela de agrupamento (ms)", "group_window_ms", number(saved.groupWindowMs)) +
        input("Debounce do feixe (ms)", "beam_debounce_ms", number(saved.beamDebounceMs));
    if (departure_) {
        fields += input("Potência do leitor (dBm)", "rfid_tx_power_dbm",
                        number(saved.rfidTxPowerDbm));
        fields += input("Janela das tags (ms)", "rfid_window_ms", number(saved.rfidWindowMs));
    }
    fields += input("Usuário do portal", "portal_user", saved.portalUser) +
              passwordInput("Senha do portal", "portal_password") +
              passwordInput("Senha da rede própria", "ap_password");
    html += "<h2>Parâmetros</h2>" + form("/params", fields, "Salvar") +
            form("/reboot", "", "Reiniciar") + "<h2>Eventos</h2><ul>";
    for (const std::string& event : status.events) html += "<li>" + escapeHtml(event) + "</li>";
    html += "</ul>";
    return page(html);
}
