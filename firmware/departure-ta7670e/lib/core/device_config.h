// Configuração do portal: valores, faixas aceitas e gravação (CFG-05, CFG-06, CFG-07, CFG-15).
// A configuração em uso é carregada uma vez no boot; o que o portal salva vale no próximo.
#pragma once

#include <stdint.h>

#include <map>
#include <string>

// Só tipos simples: o adaptador grava a struct inteira como um blob.
struct DeviceConfig {
    char ssid[33];  // vazio = sem rede configurada
    char wifiPassword[64];
    char deviceId[25];
    uint16_t networkId;
    uint32_t tripTimeoutMs;
    uint32_t groupWindowMs;
    uint32_t beamDebounceMs;
    uint8_t rfidTxPowerDbm;  // só na partida
    uint32_t rfidWindowMs;   // só na partida
    char portalUser[33];
    char portalPassword[64];
    char apPassword[64];
};

class IConfigStore {
public:
    virtual ~IConfigStore() {}
    // false quando não há configuração gravada.
    virtual bool load(DeviceConfig* out) = 0;
    virtual bool save(const DeviceConfig& config) = 0;
    virtual void clear() = 0;
};

// Campos de um formulário: nome -> valor já decodificado.
typedef std::map<std::string, std::string> Form;

struct ApplyResult {
    bool ok;
    const char* field;  // nome do campo recusado; "" quando ok
    DeviceConfig next;  // igual a `saved` quando recusado
};

// O que está gravado, ou `defaults` quando não há nada.
DeviceConfig loadConfig(IConfigStore& store, const DeviceConfig& defaults);

// Campos: device_id, network_id, trip_timeout_ms, group_window_ms, beam_debounce_ms,
// rfid_tx_power_dbm e rfid_window_ms (só com hasRfid), portal_user, portal_password, ap_password.
// Campo ausente mantém o atual; senha em branco também.
ApplyResult applyParams(const Form& form, const DeviceConfig& saved, bool hasRfid);

// Campos: ssid (obrigatório) e password (em branco mantém a atual).
ApplyResult applyWifi(const Form& form, const DeviceConfig& saved);

// true quando reiniciar muda o que está em uso (UI-27). A rede Wi-Fi do local conecta na hora e
// fica de fora; os campos do leitor só contam com hasRfid.
bool restartNeeded(const DeviceConfig& saved, const DeviceConfig& inUse, bool hasRfid);
