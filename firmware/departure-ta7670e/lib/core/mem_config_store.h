// IConfigStore em memória, usado pelos testes no computador.
#pragma once

#include "device_config.h"

class MemConfigStore : public IConfigStore {
public:
    bool load(DeviceConfig* out) override {
        if (!present) return false;
        *out = stored;
        return true;
    }
    bool save(const DeviceConfig& config) override {
        if (failSave) return false;
        stored = config;
        present = true;
        return true;
    }
    void clear() override { present = false; }

    DeviceConfig stored = DeviceConfig();
    bool present = false;
    bool failSave = false;
};
