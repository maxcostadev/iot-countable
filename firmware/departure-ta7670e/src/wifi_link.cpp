#include "wifi_link.h"

#include <WiFi.h>

void WifiLink::begin(bool keepAp, const char* deviceId, const char* apPassword, ILog& log) {
    WiFi.persistent(false);  // a rede configurada fica só no namespace `portal`
    WiFi.mode(keepAp ? WIFI_AP_STA : WIFI_STA);
    WiFi.setAutoReconnect(false);  // quem decide as tentativas é o WifiSupervisor
    if (!keepAp) return;
    const String name = String(deviceId) + "-setup";
    log.log(WiFi.softAP(name.c_str(), apPassword) ? "wifi: ap on" : "wifi: ap failed");
}

void WifiLink::apply(WifiCommand command, const char* ssid, const char* password) {
    switch (command) {
        case WifiCommand::None:
            break;
        case WifiCommand::Connect:
            ssid_ = ssid;
            WiFi.begin(ssid, password);
            break;
        case WifiCommand::Disconnect:
            WiFi.disconnect(false);
            break;
        case WifiCommand::Reset:
            WiFi.disconnect(true);  // desliga a estação; o begin() seguinte religa
            break;
    }
}

bool WifiLink::connected() const {
    // o status demora a mudar depois de trocar de rede: confere também o SSID
    return WiFi.status() == WL_CONNECTED && WiFi.SSID() == ssid_;
}
