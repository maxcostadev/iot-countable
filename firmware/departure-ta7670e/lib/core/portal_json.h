// Respostas da API do portal. Nenhuma senha, API_DEVICE_KEY ou API_BASE_URL entra (UI-34).
#pragma once

#include <string>

#include "portal.h"

// Dados das abas Início, Medições e Histórico. A chegada não recebe os campos da partida.
std::string statusJson(const PortalStatus& status, bool departure);

// Valores gravados da aba Configurações, sem senhas, com os nomes dos campos de device_config.h.
std::string configJson(const DeviceConfig& saved, const DeviceConfig& inUse, bool departure);
