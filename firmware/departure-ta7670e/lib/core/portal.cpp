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

}  // namespace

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
