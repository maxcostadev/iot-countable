// Configuração do portal no NVS: namespace `portal`, um blob versionado (CFG-05, CFG-08).
// Igual nas duas placas.
#pragma once

#include "device_config.h"

class NvsConfigStore : public IConfigStore {
public:
    bool load(DeviceConfig* out) override;
    bool save(const DeviceConfig& config) override;
    // Apaga só o namespace `portal`.
    void clear() override;
};
