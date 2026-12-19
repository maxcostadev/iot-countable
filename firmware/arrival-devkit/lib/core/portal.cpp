#include "portal.h"

#include "portal_json.h"

namespace {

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

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string decode(const std::string& text) {
    std::string out;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '+') {
            out += ' ';
        } else if (text[i] == '%' && i + 2 < text.size() && hexValue(text[i + 1]) >= 0 &&
                   hexValue(text[i + 2]) >= 0) {
            out += static_cast<char>(hexValue(text[i + 1]) * 16 + hexValue(text[i + 2]));
            i += 2;
        } else {
            out += text[i];
        }
    }
    return out;
}

}  // namespace

Form parseForm(const std::string& body) {
    Form form;
    size_t start = 0;
    while (start < body.size()) {
        size_t end = body.find('&', start);
        if (end == std::string::npos) end = body.size();
        const std::string pair = body.substr(start, end - start);
        const size_t equals = pair.find('=');
        if (!pair.empty()) {
            form[decode(pair.substr(0, equals))] =
                equals == std::string::npos ? "" : decode(pair.substr(equals + 1));
        }
        start = end + 1;
    }
    return form;
}

bool Portal::hasAccess(const PortalRequest& request) {
    return sessions_.valid(sessionToken(request.cookie), request.nowMs);
}

PortalResponse Portal::handle(const PortalRequest& request, const PortalStatus& status) {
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
