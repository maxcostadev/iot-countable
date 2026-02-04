# 🎢 IoT Zipline Passenger Counter

Sistema completo de contagem automática de passageiros para tirolesas usando ESP32 DevKit V1, módulo SIM7600SA 4G GNSS e sensor infravermelho. Conta passageiros em tempo real, armazena dados localmente com persistência, sincroniza via 4G com API externa e oferece dashboard web para monitoramento.

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange.svg)](https://platformio.org/)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-1.0.0-green.svg)](platformio.ini)

> **📖 Documentação para Desenvolvedores**: Veja [.github/copilot-instructions.md](.github/copilot-instructions.md) para regras de negócio detalhadas, padrões de código e referências da API.

## 📋 Índice

- [Características](#-características)
- [Componentes Necessários](#-componentes-necessários)
- [Diagrama de Conexão](#-diagrama-de-conexão)
- [Instalação](#-instalação)
- [Configuração](#-configuração)
- [Ambiente de Testes Virtualizado](#-ambiente-de-testes-virtualizado)
- [Recursos Disponíveis](#-recursos-disponíveis)
- [Como Usar](#-como-usar)
- [API REST](#-api-rest)
- [Troubleshooting](#-troubleshooting)
- [Desenvolvimento](#-desenvolvimento)

## ✨ Características

### Contagem de Passageiros
- ✅ **Contagem Automática**: Detecção precisa via sensor IR com interrupção de hardware
- ✅ **Debouncing Inteligente**: 300ms configurável para eliminar duplicatas
- ✅ **Timestamp Unix**: Sincronização automática de tempo via rede celular
- ✅ **Zero Perda de Dados**: Persistência garantida mesmo sem energia

### Conectividade e Sincronização
- ✅ **4G LTE**: Módulo SIM7600SA com suporte a múltiplas operadoras
- ✅ **GPS/GNSS Integrado**: Rastreamento de localização do equipamento
- ✅ **WiFi Dashboard**: Interface web local em tempo real
- ✅ **Modo Offline-First**: Opera sem conexão, sincroniza quando disponível
- ✅ **Retry Inteligente**: 3 tentativas com backoff exponencial (5s, 10s, 20s)
- ✅ **Batch Upload**: Até 50 contagens por requisição

### Armazenamento e Cache
- ✅ **Cache SPIFFS**: Até 1000 contagens com limpeza automática
- ✅ **NVS Persistence**: Dados críticos sobrevivem a reboots
- ✅ **Filtragem por Data**: Consultas por dia/mês/ano com breakdown por hora

### Monitoramento e Dashboard
- ✅ **Dashboard Web**: Gráficos Chart.js com atualização automática
- ✅ **Status 4G**: Visualização de operadora, sinal, IP da rede
- ✅ **Localização GPS**: Endpoint com link direto para Google Maps
- ✅ **LEDs Indicadores**: Status do sistema, rede e contagem
- ✅ **API REST**: Endpoints para integração externa

## 🛠 Componentes Necessários

### Hardware Obrigatório

| Componente | Modelo Recomendado | Quantidade |
|------------|-------------------|------------|
| **Microcontrolador** | ESP32 DevKit V1 | 1 |
| **Módulo 4G** | SIM7600SA 4G GNSS | 1 |
| **Sensor IR** | Módulo IR Obstáculo | 1 |
| **Fonte de Alimentação** | 5V 2A (ESP32) + 5V 2A (SIM7600SA) | 1 |
| **Regulador de Tensão** | Não necessário (SIM7600SA usa 5V) | - |
| **Chip SIM** | Com plano de dados | 1 |

### Hardware Opcional

- LEDs (Status, Rede, Contagem)
- Resistores 220Ω para LEDs
- Case de proteção (IP65 recomendado)
- Bateria backup (LiPo 3.7V 2000mAh)

### Software

- [PlatformIO IDE](https://platformio.org/) ou PlatformIO CLI
- [VS Code](https://code.visualstudio.com/) (recomendado)
- Driver USB para ESP32 (CP210x ou CH340)

## 🔌 Diagrama de Conexão

### Pinagem ESP32 ↔ SIM7600SA

```
ESP32          SIM7600SA
━━━━━━━━━━━━━━━━━━━━━━━━
GPIO 17  ───→  RX
GPIO 16  ←───  TX
GPIO 4   ───→  PWR (Power Key)
GPIO 5   ───→  RST (Reset)
GND      ───   GND
5V       ───→  VCC (5V 2A)

* SIM7600SA opera com 5V (não precisa regulador)
```

### Pinagem ESP32 ↔ Sensor IR

```
ESP32          Sensor IR
━━━━━━━━━━━━━━━━━━━━━━━━
GPIO 34  ←───  OUT (Digital)
3.3V     ───→  VCC
GND      ───   GND
```

### LEDs Indicadores (Opcional)

```
ESP32          LED
━━━━━━━━━━━━━━━━━━━━━━━━
GPIO 2   ───→  Status (Built-in)
GPIO 15  ───→  Network (Verde)
GPIO 13  ───→  Count (Azul)

* Use resistor 220Ω em série
```

### Diagrama Visual

```
                    ┌─────────────────┐
                    │   FONTE 5V 2A   │
                    └────────┬────────┘
                             │
                   ┌─────────┴─────────┐
                   │                   │
            ┌──────▼──────┐     ┌─────▼─────────┐
            │   ESP32     │     │  SIM7600SA    │
            │   DevKit    │     │  4G GNSS      │
            │             │     │               │
            │         TX17├─────┼──► RX         │
            │         RX16├─────┼──◄ TX         │
            │          PWR├─────┼──► PWR        │
            │          RST├─────┼──► RST        │
            │          GND├─────┼──  GND        │
            │          5V ├─────┼──► VCC (5V)   │
            │             │     └───────────────┘
            │        GPIO2├──► LED Status
            │       GPIO15├──► LED Network
            │       GPIO13├──► LED Count
            │             │
            │       GPIO34├──┐
            │          GND├──│──┐
            │         3.3V├──│──│──┐
            └─────────────┘  │  │  │
                             │  │  │
                        ┌────▼──▼──▼──┐
                        │  Sensor IR  │
                        │ OUT VCC GND │
                        └─────────────┘
```

## 📥 Instalação

### 1. Instalar PlatformIO

```bash
# Via VS Code
# Instale a extensão "PlatformIO IDE" na marketplace

# Ou via CLI
pip install platformio
```

### 2. Clonar/Preparar Projeto

```bash
cd /home/maxcosta/iot-countable
```

### 3. Instalar Dependências

```bash
pio lib install
```

As bibliotecas necessárias já estão definidas em [platformio.ini](platformio.ini):
- TinyGSM (v0.11.7) - Comunicação com módulo 4G
- ArduinoJson (v6.21.4) - Manipulação de JSON

### 4. Configurar Hardware

1. **Conexões**: Siga o [diagrama de conexão](#-diagrama-de-conexão)
2. **Chip SIM**: Insira o chip SIM no SIM7600SA
   - Desabilite PIN do chip (use celular antes)
   - Verifique se tem créditos/plano de dados ativo
3. **Antenas**: Conecte antenas 4G/GNSS no SIM7600SA
4. **Alimentação**: Verifique tensões corretas (5V para ambos módulos)

## ⚙️ Configuração

### Arquivo de Configuração Principal

Edite [include/config.h](include/config.h) com suas configurações:

#### 1. Configuração de Pinos (se necessário)

```cpp
#define IR_SENSOR_PIN 34           // Pino do sensor IR
#define MODEM_TX_PIN 17            // TX para SIM7600SA
#define MODEM_RX_PIN 16            // RX do SIM7600SA
#define MODEM_POWER_PIN 4          // Power Key
#define MODEM_RESET_PIN 5          // Reset do modem
```

#### 2. Configuração do APN (OBRIGATÓRIO)

```cpp
#define APN_NAME "your-apn"        // APN da sua operadora
#define APN_USER ""                // Usuário APN (se necessário)
#define APN_PASS ""                // Senha APN (se necessário)
```

**APNs Comuns no Brasil:**
- **Claro**: `claro.com.br`
- **Vivo**: `zap.vivo.com.br`
- **TIM**: `timbrasil.br`
- **Oi**: `gprs.oi.com.br`

#### 3. Configuração da API (OBRIGATÓRIO)

```cpp
#define API_ENDPOINT "https://your-api.com/api/count"
#define API_METHOD "POST"
#define API_BEARER_TOKEN ""        // Token de autenticação (opcional)
```

#### 4. Identificação do Dispositivo

```cpp
#define DEVICE_ID "ZIPLINE_001"    // ID único (mude para cada dispositivo)
#define DEVICE_NAME "Zipline Counter"
```

#### 5. Parâmetros de Debounce

```cpp
#define DEBOUNCE_TIME_MS 300       // Tempo mínimo entre contagens
#define SENSOR_STABLE_TIME_MS 50   // Tempo de estabilização do sensor
```

### Compilar e Upload

```bash
# Compilar
pio run

# Upload para ESP32
pio run --target upload

# Monitor serial (verificar logs)
pio device monitor
```

## 🧪 Ambiente de Testes Virtualizado

Antes de fazer o upload para o hardware físico, você pode testar todo o firmware em um ambiente virtualizado. Isso permite validar a lógica de negócio, testar integração com API e simular comportamento de sensores sem precisar do ESP32.

### Opção 1: Simulador Completo (Docker) - **Recomendado**

Executa firmware compilado, API mock e dashboard web integrados:

```bash
# Executar ambiente completo
./scripts/run-full-simulator.sh

# Acesse o dashboard em:
# http://localhost:8080

# API mock disponível em:
# http://localhost:3000
```

**O que está incluído:**
- ✅ Build automatizado do firmware
- ✅ Servidor API mock (recebe dados do ESP32)
- ✅ Dashboard web com gráficos em tempo real
- ✅ Simulação de hardware (IR sensor via script)
- ✅ Rede virtualizada entre componentes

### Opção 2: Simulador Visual (Wokwi) - **Para testes rápidos**

Interface visual interativa com ESP32 virtual:

```bash
# Executar simulador web
./scripts/run-web-simulator.sh

# Abrirá automaticamente no navegador
```

**Recursos visuais:**
- 🎛️ Botão físico simulando sensor IR
- 💡 LEDs de status (azul, verde, vermelho)
- 📟 Monitor serial integrado
- ⚡ Execução em tempo real

### Opção 3: Testes Unitários

Valida componentes isoladamente sem hardware:

```bash
# Executar suite de testes
docker-compose run --rm firmware-test pio test -e native

# Ou use o script automatizado completo:
./scripts/test-environment.sh
```

**Testes incluídos:**
- ✓ Inicialização do DataManager
- ✓ Contagem e cache
- ✓ Filtros por data (dia/mês/ano)
- ✓ Limites de cache (1000 itens)
- ✓ Breakdown por hora do dia
- ✓ Reset de dados

### Por que usar ambiente virtualizado?

1. **Velocidade**: Teste em segundos sem hardware
2. **Depuração**: Logs detalhados e breakpoints
3. **Integração contínua**: Automatize testes no CI/CD
4. **Segurança**: Valide antes de queimar firmware
5. **Reprodutibilidade**: Ambiente isolado e consistente

**Próximo passo após testes:** Se tudo funcionar no simulador, faça upload para ESP32 físico com `pio run --target upload`.

## 🎯 Recursos Disponíveis

### 1. Dashboard Web Local

Acesse o dashboard através do navegador:

- **URL**: `http://zipline-counter.local` ou `http://[IP-do-ESP32]`
- **Funcionalidades**:
  - 📊 Visualização em tempo real de contagens
  - 📈 Gráficos com Chart.js (atualização automática a cada 5s)
  - 🌐 Status de conexão 4G (operadora, sinal, IP)
  - 📍 Indicador de conectividade com animação
  - 💾 Uso de cache e contagens sincronizadas
  - ⏱️ Uptime do sistema

**Como acessar:**
1. Conecte seu dispositivo à mesma rede WiFi do ESP32
2. Configure `WIFI_SSID` e `WIFI_PASSWORD` em config.h
3. Acesse `http://zipline-counter.local` no navegador

### 2. API REST - Endpoints Locais

#### GET /api/stats
Retorna estatísticas em tempo real:
```json
{
  "device_id": "ZIPLINE_001",
  "total_count": 1523,
  "today_count": 42,
  "synced_count": 1500,
  "unsynced_count": 23,
  "cache_usage": 2.3,
  "uptime": 86400,
  "network_connected": true,
  "network_ip": "100.64.0.15",
  "network_operator": "CLARO BR",
  "signal_strength": -67
}
```

#### GET /api/gps
Retorna localização GPS do equipamento:
```json
{
  "success": true,
  "latitude": -23.550520,
  "longitude": -46.633308,
  "altitude": 760.5,
  "speed": 0.0,
  "satellites": 8,
  "maps_link": "https://www.google.com/maps?q=-23.550520,-46.633308"
}
```

**Nota**: GPS pode levar 2-5 minutos para obter sinal inicial. Funciona melhor em áreas abertas.

#### GET /api/counts/filter
Filtra contagens por data:

**Exemplos:**
```bash
# Contagens de um dia específico (retorna array de 24 horas)
curl "http://zipline-counter.local/api/counts/filter?year=2026&month=2&day=4"

# Total do mês
curl "http://zipline-counter.local/api/counts/filter?year=2026&month=2"

# Total do ano
curl "http://zipline-counter.local/api/counts/filter?year=2026"
```

**Resposta (dia específico):**
```json
{
  "success": true,
  "type": "day",
  "year": 2026,
  "month": 2,
  "day": 4,
  "count": 127,
  "date": "2026-02-04",
  "hourly": [5, 8, 12, 15, 18, 22, 25, 20, ...]
}
```

### 3. Integração com API Externa

O sistema envia automaticamente contagens para seu servidor backend:

**Endpoint configurado em**: `API_ENDPOINT` no config.h

**Payload (contagem única):**
```json
{
  "device_id": "ZIPLINE_001",
  "device_name": "Zipline Counter",
  "count": 42,
  "timestamp": 1738713600,
  "is_cached": false,
  "firmware_version": "1.0.0"
}
```

**Payload (batch de 50 contagens):**
```json
{
  "device_id": "ZIPLINE_001",
  "device_name": "Zipline Counter",
  "batch_size": 50,
  "firmware_version": "1.0.0",
  "counts": [
    {"count": 1, "timestamp": 1738713600},
    {"count": 2, "timestamp": 1738713650},
    ...
  ]
}
```

### 4. Monitoramento via Serial

Durante desenvolvimento, monitore logs detalhados via serial (115200 baud):

```bash
pio device monitor
```

**Logs importantes:**
- ✓ System initialization steps
- ✓ 4G connection status
- ✓ GPS fix status
- ✓ Count events with timestamps
- ✓ API sync results
- ✓ Cache operations
- ⚠ Error messages with details

### 5. Armazenamento Local

**SPIFFS (Flash Storage):**
- Armazena até 1000 contagens em `/counts.json`
- Sobrevive a reboots e quedas de energia
- Limpeza automática mantém últimas 100 entradas sincronizadas

**NVS (Non-Volatile Storage):**
- Total de contagens (`total_count`)
- Última contagem sincronizada (`synced_count`)
- Configurações persistentes

## 🚀 Como Usar

### Início Rápido (15 Minutos)

#### 1. Hardware (5 min)
1. Conecte SIM7600SA ao ESP32 (TX17, RX16, PWR4, RST5)
2. Conecte Sensor IR ao GPIO34
3. Insira chip SIM (PIN desabilitado)
4. Conecte antena GNSS

#### 2. Configuração (5 min)
```bash
cp include/config.example.h include/config.h
# Edite config.h:
# - DEVICE_ID (único)
# - APN (operadora)
# - API_ENDPOINT (seu servidor)
# - WIFI_SSID e WIFI_PASSWORD
```

#### 3. Deploy (5 min)
```bash
pio run --target upload
pio device monitor
# Aguarde "System Ready"
# Teste sensor (acene a mão)
# Acesse http://zipline-counter.local
```

### Operação Normal

1. **Power-on**: Sistema inicializa em ~90 segundos
2. **Conexão 4G**: Tenta conectar automaticamente
3. **GPS**: Inicia aquisição de sinal (2-5 min primeira vez)
4. **Dashboard**: Disponível imediatamente via WiFi
5. **Contagem**: Sensor detecta passageiros automaticamente
6. **Sincronização**: Envia para API ou armazena em cache

### Modos de Operação

**Online (com 4G):**
- Contagens enviadas imediatamente para API
- GPS disponível para rastreamento
- Dashboard mostra status "✅ Conectado à Internet 4G"
- Timestamps Unix sincronizados via rede celular

**Offline (sem 4G):**
- Contagens armazenadas em cache local
- Dashboard mostra "❌ Desconectado da Internet 4G"
- Opera normalmente sem perda de dados
- Ao reconectar, envia batch de dados em cache

### Acesso ao Dashboard

**Opção 1: mDNS (Recomendado)**
```
http://zipline-counter.local
```

**Opção 2: IP Direto**
```
http://192.168.x.x
```
(Verifique IP nos logs serial ou no router)

**Opção 3: Hotspot do ESP32**
```
SSID: ZIPLINE_001
Senha: (configurada em config.h)
URL: http://192.168.4.1
```
(Se configurado modo AP)

## 📡 API REST

Documentação completa dos endpoints disponíveis. Para exemplos detalhados de código, veja [.github/copilot-instructions.md](.github/copilot-instructions.md).

### Endpoints do Dashboard Local

| Endpoint | Método | Descrição |
|----------|--------|-----------|
| `/` | GET | Dashboard HTML interativo |
| `/api/stats` | GET | Estatísticas em tempo real |
| `/api/gps` | GET | Localização GPS/GNSS |
| `/api/counts/filter` | GET | Contagens filtradas por data |

### Endpoint de Integração Externa

O sistema envia dados automaticamente para o endpoint configurado em `API_ENDPOINT`:

**POST {API_ENDPOINT}**
- Envia contagem única quando online
- Envia batch de até 50 contagens quando sincroniza cache
- Suporta autenticação Bearer Token (opcional)

**Veja exemplos completos de requisição/resposta em:**
- [.github/copilot-instructions.md](.github/copilot-instructions.md) - Seção "API Endpoints Reference"

## 🚀 Uso

### Primeira Inicialização

1. **Conecte o ESP32** ao computador via USB
2. **Abra o Serial Monitor** (115200 baud)
3. **Observe a inicialização**:
   ```
   ========================================
   IoT Zipline Passenger Counter
   Firmware Version: 1.0.0
   Device ID: ZIPLINE_001
   ========================================
   
   Initializing Data Manager...
   ✓ Data Manager initialized
   
   Initializing 4G Connectivity...
   This may take up to 60 seconds...
   ✓ 4G Connectivity established
   Operator: CLARO BR
   Signal: -67 dBm
   IP Address: 100.64.0.15
   
   Enabling GPS...
   ✓ GPS enabled
   
   Starting Web Server...
   ✓ WiFi connected
   ✓ Dashboard at http://zipline-counter.local
   
   ========================================
   System Ready - Monitoring for passengers
   ========================================
   ```

### Operação Normal

**Quando um passageiro passa:**
```
✓ Count registered: #1 at 12345 ms
  Unix timestamp: 1738713600
  ✓ Count sent to API
```

**Modo Offline:**
```
✓ Count registered: #2 at 23456 ms
  ⚠ Offline - count cached for later sync
```

**Sincronização Automática:**
```
Starting sync: 5 unsynced counts
  Syncing batch of 5 counts...
  ✓ Batch synced successfully
Sync complete: 0 counts remaining
```

### Status do Sistema

O sistema imprime status a cada 5 minutos:

```
======== SYSTEM STATUS ========
Device: ZIPLINE_001
Uptime: 3600 seconds
Total Counts: 42
Synced: 40
Unsynced: 2
Cache Usage: 4.2%
Network: Connected
Operator: CLARO BR
Signal: -65 dBm
IP: 100.64.0.15
GPS: Fix acquired (8 satellites)
===============================
```

### LEDs Indicadores

- 🔵 **LED Status (GPIO 2)**: Sistema ligado e funcionando
- 🟢 **LED Network (GPIO 15)**: Conectado à rede 4G
- 🟡 **LED Count (GPIO 13)**: Pisca a cada contagem

## 🔧 Troubleshooting

### Problema: Modem não conecta

**Sintomas:**
```
✗ Modem initialization failed
```

**Soluções:**
1. Verifique conexões TX/RX (podem estar invertidas)
2. Verifique alimentação do SIM7600SA (5V 2A)
3. Teste o chip SIM em celular
4. Verifique se antenas 4G e GNSS estão conectadas
5. Tente mudar o baud rate em [config.h](include/config.h):
   ```cpp
   #define MODEM_BAUD_RATE 115200  // SIM7600SA usa 115200
   ```

### Problema: Erro GPRS Connection

**Sintomas:**
```
✗ GPRS connection failed
```

**Soluções:**
1. Verifique o APN da operadora em [config.h](include/config.h)
2. Confirme que o chip tem plano de dados ativo
3. Verifique sinal GSM (deve ser > -85 dBm)
4. Reinicie o modem:
   ```cpp
   // Descomente para debug no connectivity.cpp
   modem->sendAT("+SAPBR=0,1");
   ```

### Problema: Contagens duplicadas

**Sintomas:**
```
✓ Count registered: #1 at 1000 ms
✓ Count registered: #2 at 1050 ms  ← muito próximo!
```

**Soluções:**
1. Aumente o debounce em [config.h](include/config.h):
   ```cpp
   #define DEBOUNCE_TIME_MS 500  // Era 300
   ```
2. Verifique posicionamento do sensor IR
3. Teste estabilidade da alimentação

### Problema: API timeout

**Sintomas:**
```
✗ API Error: HTTP -3
Response timeout
```

**Soluções:**
1. Aumente timeout em [config.h](include/config.h):
   ```cpp
   #define API_TIMEOUT 20000  // 20 segundos
   ```
2. Verifique URL do endpoint
3. Teste endpoint com curl/Postman
4. Verifique firewall/whitelist de IPs

### Problema: SPIFFS mount failed

**Sintomas:**
```
✗ SPIFFS mount failed
```

**Soluções:**
1. Formate SPIFFS via serial:
   - Envie comando: `format_spiffs`
2. Ou use PlatformIO:
   ```bash
   pio run --target erase
   pio run --target upload
   ```

### Debug Avançado

Ative logs detalhados em [platformio.ini](platformio.ini):

```ini
build_flags = 
    -DCORE_DEBUG_LEVEL=5  # Logs verbose
    -DDEBUG_MODE=1        # Debug mode
```

## 🔬 Desenvolvimento

### Modo de Teste

Para testar sem sensor físico, ative o modo de teste em [include/config.h](include/config.h):

```cpp
#define TEST_MODE true            // Ativa modo de teste
#define TEST_INTERVAL_MS 5000     // Simula contagem a cada 5 segundos
```

### Estrutura do Projeto

```
iot-countable/
├── include/
│   ├── config.h           # Configurações do sistema
│   ├── connectivity.h     # Header do módulo 4G
│   └── dataManager.h      # Header do gerenciador de dados
├── src/
│   ├── main.cpp           # Código principal
│   ├── connectivity.cpp   # Implementação 4G
│   └── dataManager.cpp    # Implementação cache/storage
├── platformio.ini         # Configuração PlatformIO
└── README.md             # Esta documentação
```

### Compilação para Debug

```bash
# Build em modo debug
pio run -e esp32dev_debug

# Upload e monitor
pio run -e esp32dev_debug --target upload
pio device monitor --baud 115200
```

### Adicionando Funcionalidades

Veja os arquivos de orientação:
- [.github/copilot-instructions.md](.github/copilot-instructions.md) - Regras de negócio e padrões
- [.github/AGENTS.md](.github/AGENTS.md) - Workflows de desenvolvimento

### Reset de Fábrica

Para resetar todos os dados via código:

```cpp
// No setup(), adicione:
if (digitalRead(BUTTON_RESET_PIN) == LOW) {
    dataManager.reset();
    Serial.println("Factory reset completed!");
}
```

## 📊 Especificações Técnicas

| Característica | Especificação |
|----------------|---------------|
| **Microcontrolador** | ESP32 DevKit V1 (240 MHz, 520KB RAM) |
| **Conectividade** | 4G LTE (SIM7600SA) + GNSS |
| **Armazenamento** | SPIFFS (até 1.5MB) + NVS |
| **Cache** | Até 1000 contagens |
| **Debounce** | 300ms configurável |
| **API Timeout** | 10s (configurável) |
| **Sync Interval** | 60s (configurável) |
| **Retry Logic** | 3 tentativas com backoff exponencial |
| **Consumo** | ~500mA @ 5V (picos 2A no SIM7600SA) |
| **Temperatura Operacional** | -10°C a 60°C |

## 📝 Licença

Este projeto está sob licença MIT. Veja arquivo LICENSE para detalhes.

## 🤝 Contribuições

Contribuições são bem-vindas! Por favor:

1. Fork o projeto
2. Crie uma branch para sua feature (`git checkout -b feature/AmazingFeature`)
3. Commit suas mudanças (`git commit -m 'Add some AmazingFeature'`)
4. Push para a branch (`git push origin feature/AmazingFeature`)
5. Abra um Pull Request

## 📞 Suporte e Recursos

### Documentação Disponível

| Arquivo | Conteúdo | Quando Consultar |
|---------|----------|------------------|
| **README.md** (este arquivo) | Guia completo do usuário | Setup, uso, troubleshooting |
| [.github/copilot-instructions.md](.github/copilot-instructions.md) | Regras de negócio, padrões de código, referência API | Desenvolvimento, API endpoints |
| [.github/AGENTS.md](.github/AGENTS.md) | Workflows de desenvolvimento | Contribuição, deployment |
| [CHANGELOG.md](CHANGELOG.md) | Histórico de versões | Atualizações e mudanças |

### Como Obter Ajuda

1. **Problemas de Hardware**: Consulte seção [Troubleshooting](#-troubleshooting)
2. **Dúvidas sobre API**: Veja [API REST](#-api-rest) ou [copilot-instructions.md](.github/copilot-instructions.md)
3. **Bugs ou Issues**: Abra uma issue no GitHub
4. **Desenvolvimento**: Leia [AGENTS.md](.github/AGENTS.md) para workflows

### Início Rápido em 15 Minutos

Veja o guia rápido em [copilot-instructions.md - Quick Start](.github/copilot-instructions.md#quick-start-15-minutes) para colocar o sistema em funcionamento rapidamente.

---

**Desenvolvido para contagem inteligente de passageiros em tirolesas | v1.0.0 | 2026**

**Desenvolvido com ❤️ para contagem inteligente de passageiros em tirolesas**
