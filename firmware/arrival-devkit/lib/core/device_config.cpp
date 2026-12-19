#include "device_config.h"

#include <string.h>

namespace {

const std::string* find(const Form& form, const char* name) {
    const Form::const_iterator it = form.find(name);
    return it == form.end() ? nullptr : &it->second;
}

// false quando o texto não cabe nos limites ou tem um byte nulo.
bool setText(const std::string& value, size_t min, size_t max, char* out) {
    if (value.size() < min || value.size() > max) return false;
    if (value.find('\0') != std::string::npos) return false;
    memcpy(out, value.c_str(), value.size() + 1);
    return true;
}

bool setNumber(const std::string& value, uint32_t min, uint32_t max, uint32_t* out) {
    if (value.empty()) return false;
    uint32_t n = 0;
    for (char c : value) {
        if (c < '0' || c > '9') return false;
        n = n * 10 + static_cast<uint32_t>(c - '0');
        if (n > max) return false;  // max é pequeno: não há estouro
    }
    if (n < min) return false;
    *out = n;
    return true;
}

bool isDeviceId(const std::string& value) {
    return value.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos;
}

ApplyResult rejected(const char* field, const DeviceConfig& saved) {
    return ApplyResult{false, field, saved};
}

}  // namespace

DeviceConfig loadConfig(IConfigStore& store, const DeviceConfig& defaults) {
    DeviceConfig stored;
    return store.load(&stored) ? stored : defaults;
}

ApplyResult applyParams(const Form& form, const DeviceConfig& saved, bool hasRfid) {
    DeviceConfig next = saved;
    const std::string* value;
    uint32_t number = 0;

    if ((value = find(form, "device_id"))) {
        if (!isDeviceId(*value) || !setText(*value, 1, 24, next.deviceId)) {
            return rejected("device_id", saved);
        }
    }
    if ((value = find(form, "network_id"))) {
        if (!setNumber(*value, 1, 65535, &number)) return rejected("network_id", saved);
        next.networkId = static_cast<uint16_t>(number);
    }
    if ((value = find(form, "trip_timeout_ms"))) {
        if (!setNumber(*value, 5000, 600000, &next.tripTimeoutMs)) {
            return rejected("trip_timeout_ms", saved);
        }
    }
    if ((value = find(form, "group_window_ms"))) {
        if (!setNumber(*value, 500, 10000, &next.groupWindowMs)) {
            return rejected("group_window_ms", saved);
        }
    }
    if ((value = find(form, "beam_debounce_ms"))) {
        if (!setNumber(*value, 5, 500, &next.beamDebounceMs)) {
            return rejected("beam_debounce_ms", saved);
        }
    }
    if (hasRfid && (value = find(form, "rfid_tx_power_dbm"))) {
        if (!setNumber(*value, 15, 26, &number)) return rejected("rfid_tx_power_dbm", saved);
        next.rfidTxPowerDbm = static_cast<uint8_t>(number);
    }
    if (hasRfid && (value = find(form, "rfid_window_ms"))) {
        if (!setNumber(*value, 500, 5000, &next.rfidWindowMs)) {
            return rejected("rfid_window_ms", saved);
        }
    }
    if ((value = find(form, "portal_user"))) {
        // sem ':' desde o login HTTP Basic, que cortava o usuário ali; a regra continua.
        if (value->find(':') != std::string::npos || !setText(*value, 1, 32, next.portalUser)) {
            return rejected("portal_user", saved);
        }
    }
    if ((value = find(form, "portal_password")) && !value->empty()) {
        if (!setText(*value, 8, 63, next.portalPassword)) {
            return rejected("portal_password", saved);
        }
    }
    if ((value = find(form, "ap_password")) && !value->empty()) {
        if (!setText(*value, 8, 63, next.apPassword)) return rejected("ap_password", saved);
    }
    return ApplyResult{true, "", next};
}

ApplyResult applyWifi(const Form& form, const DeviceConfig& saved) {
    DeviceConfig next = saved;
    const std::string* value = find(form, "ssid");
    if (!value || !setText(*value, 1, 32, next.ssid)) return rejected("ssid", saved);
    if ((value = find(form, "password")) && !value->empty()) {
        if (!setText(*value, 8, 63, next.wifiPassword)) return rejected("password", saved);
    }
    return ApplyResult{true, "", next};
}

bool restartNeeded(const DeviceConfig& saved, const DeviceConfig& inUse, bool hasRfid) {
    if (hasRfid && (saved.rfidTxPowerDbm != inUse.rfidTxPowerDbm ||
                    saved.rfidWindowMs != inUse.rfidWindowMs)) {
        return true;
    }
    return strcmp(saved.deviceId, inUse.deviceId) != 0 || saved.networkId != inUse.networkId ||
           saved.tripTimeoutMs != inUse.tripTimeoutMs ||
           saved.groupWindowMs != inUse.groupWindowMs ||
           saved.beamDebounceMs != inUse.beamDebounceMs ||
           strcmp(saved.portalUser, inUse.portalUser) != 0 ||
           strcmp(saved.portalPassword, inUse.portalPassword) != 0 ||
           strcmp(saved.apPassword, inUse.apPassword) != 0;
}
