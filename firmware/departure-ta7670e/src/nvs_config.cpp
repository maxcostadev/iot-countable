#include "nvs_config.h"

#include <Preferences.h>

namespace {

const char* const NAMESPACE = "portal";
const char* const KEY = "config";
// Mude quando a struct DeviceConfig mudar: o blob antigo passa a ser ignorado.
const uint32_t VERSION = 2;  // 2: rfidWindowMs

struct Blob {
    uint32_t version;
    DeviceConfig config;
};

}  // namespace

bool NvsConfigStore::load(DeviceConfig* out) {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, false)) return false;
    Blob blob = Blob();
    const bool found = prefs.getBytesLength(KEY) == sizeof(blob) &&
                       prefs.getBytes(KEY, &blob, sizeof(blob)) == sizeof(blob) &&
                       blob.version == VERSION;
    prefs.end();
    if (found) *out = blob.config;
    return found;
}

bool NvsConfigStore::save(const DeviceConfig& config) {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, false)) return false;
    Blob blob = Blob();
    blob.version = VERSION;
    blob.config = config;
    const bool saved = prefs.putBytes(KEY, &blob, sizeof(blob)) == sizeof(blob);
    prefs.end();
    return saved;
}

void NvsConfigStore::clear() {
    Preferences prefs;
    if (!prefs.begin(NAMESPACE, false)) return;
    prefs.clear();
    prefs.end();
}
