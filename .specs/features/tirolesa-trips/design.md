# Tirolesa Trips Design

**Spec**: `.specs/features/tirolesa-trips/spec.md` (revisão 8, aguardando aprovação)
**Status**: Draft - revisão 6 do design (viagens com e sem tag, hora de 1970, `HeartbeatLog`, medições, janela das tags ajustável). A revisão 5 foi aprovada em 2026-12-17.

---

## Architecture Overview

Segue o AD-001: cada placa tem o próprio projeto PlatformIO, com duas camadas.

1. **`lib/core/`**: C++ puro, sem Arduino. Contém o filtro do feixe, as máquinas de estado, o codec LoRa, o reenvio, o codec do R200, o agregador de tags, o relógio, o JSON, a fila, a sincronização e o portal (validação, login, páginas, política do Wi-Fi, botão BOOT). Recebe relógio, rádio, arquivos, HTTP, RTC e log por interfaces, e é testado no `native` (Unity). **Toda regra que muda o que acontece com uma viagem roda aqui**, inclusive a contagem de `passengers` e o filtro de `BEAM_DEBOUNCE_MS`.
2. **`src/`**: adaptadores finos (interrupção do GPIO 34, `sandeepmistry/LoRa`, `Serial2` do R200, LittleFS, NVS, RTClib, Wi-Fi, servidor web, NTP, HTTPS) e o `main.cpp`.

Abordagens consideradas:

| # | Abordagem | Veredito |
|---|---|---|
| A | **Core puro + adaptadores; partida com `tripTask` (core 1) e `netTask` (core 0); `portalTask` própria nas duas placas com o `WebServer` do core; chegada em superloop** | **Recomendada.** Tudo vem do core Arduino-ESP32 e de libs maduras. O portal e o TLS (1–3 s) rodam fora da task de contagem, em outro núcleo |
| B | Igual à A, com `ESPAsyncWebServer` no portal | Dependência de terceiros a mais, sem ganho com um operador por vez |
| C | Superloop também na partida | Descartada: o handshake TLS bloqueia o loop por 1–3 s e viola SYNC-10 |

### Partida (T-A7670E)

```mermaid
flowchart LR
    IR[ISR GPIO 34] -->|borda + millis em fila FreeRTOS| TT[tripTask core 1]
    R2[R200 UART2 13/14] -->|bytes| TT
    LR[LoRa parsePacket por polling] --> TT
    TT -->|BeamFilter -> DepartureMachine| TT
    TT -->|R200Parser -> TagWindow| TT
    TT -->|DEPART / ACK| LoRa[(SX1278)]
    TT -->|TripRecord com epoch| Q[(TripQueue LittleFS)]
    RTC[(DS3231 I2C 21/22)] -->|hora no boot| CLK[TripClock]
    CLK --> TT
    Q -->|notify| NT[netTask core 0]
    PT[portalTask core 0] -->|rede própria + rede configurada| WF[Wi-Fi]
    NT -->|NTP| WF
    NT -->|hora NTP| CLK
    CLK -->|grava 1x/h| RTC
    NT -->|SyncOrchestrator| H[HTTPS WiFiClientSecure]
    H --> API[(API)]
    NT -->|apaga / deadletter| Q
```

### Chegada (DevKit)

```mermaid
flowchart LR
    IR[ISR GPIO 34] -->|borda + millis| L[loop]
    LR[LoRa parsePacket] --> L
    L -->|BeamFilter -> ArrivalMachine| L
    L -->|ARRIVED / ACK via ReliableSender| LoRa[(SX1278)]
    PT[portalTask core 0] -->|rede própria + rede configurada| WF[Wi-Fi]
```

### Uma viagem completa

```mermaid
sequenceDiagram
    participant R as R200
    participant D as Partida
    participant A as Chegada
    participant API
    R->>D: EPCs lidos continuamente (guardados com millis)
    D->>D: feixe aberto >= BEAM_DEBOUNCE_MS em t0 -> abre viagem (uuid, start)
    D->>A: DEPART(seq)
    A-->>D: ACK(seq)
    A->>A: feixe aberto >= BEAM_DEBOUNCE_MS depois do freio
    A->>D: ARRIVED(seq, delay_ms)
    D-->>A: ACK(seq)
    D->>D: espera t0 + RFID_WINDOW_MS (RFID-06); tags distintas de t0 ± RFID_WINDOW_MS
    D->>D: grava {id,start,end,passengers,tags} + epochs (STO-01, STO-06)
    D->>API: POST /tirolesa/devices/heartbeat
    API-->>D: 2xx
    D->>API: POST /tirolesa/trips
    API-->>D: 2xx/409 -> apaga da fila
```

---

## Code Reuse Analysis

### Existing Components to Leverage

| Component | Location | How to Use |
|---|---|---|
| Firmware antigo (SIM7600, painel) | `src/`, `include/`, `test/`, `platformio.ini` | **Apagado** (spec, Out of Scope). Fica só como referência do padrão `DEBUG_PRINT` |
| Ambiente `native` + Unity | `platformio.ini` (`[env:native]`), `test/test_dataManager/test_main.cpp` | Mesmo padrão repetido em cada pasta, com o filtro `RUN` por `argv` |
| CI | `.github/workflows/ci-test.yml` | Reescrito em matriz para as duas pastas, mais `scripts/check-shared-copies.sh` |
| `sandeepmistry/LoRa` | lib_deps | `setPins(32, 15, 39)`, `begin(433E6)`, `setSpreadingFactor(10)`, `setSignalBandwidth(125E3)`, `setSyncWord(0x34)`, `enableCrc()`; recepção por `parsePacket()` em polling (lê `REG_IRQ_FLAGS` pelo SPI, sem interrupção no DIO0); envio com `endPacket()` síncrono |
| `adafruit/RTClib` | lib_deps (partida) | `RTC_DS3231::begin(&Wire)` retorna `false` sem o chip (EDGE-04); `lostPower()` lê o bit OSF (CLK-02/03); `adjust()` grava a hora e limpa o OSF (CLK-01); `now().unixtime()` |
| `WebServer`, `WiFi`, `Preferences` | core Arduino-ESP32 | Portal em HTTP na porta 80, `WIFI_AP_STA` sempre ligado, configuração no NVS (namespace `portal`), `WiFi.persistent(false)` |
| `bblanchon/ArduinoJson@^7` | lib_deps (partida, também no `native`) | Serializa o `TripRecord` nos arquivos da fila e o corpo do `POST /trips` |
| `WiFiClientSecure` + `HTTPClient` | core Arduino-ESP32 | HTTPS com `setCACert(API_ROOT_CA)` e `setTimeout(10000)` |
| `configTime` / `time()` | core Arduino-ESP32 (SNTP) | NTP em `pool.ntp.br`, em UTC; o `-03:00` é aplicado pelo `TripClock` |

### Integration Points

| System | Integration Method |
|---|---|
| API externa | HTTPS: `POST /tirolesa/devices/heartbeat` e `POST /tirolesa/trips`, header `X-Device-Key` |
| R200 | UART2, 115200 8N1, RX2 = 13, TX2 = 14, quadros `AA … DD` (ver "Protocolo R200") |
| DS3231 (ZS-042) | I2C em 21/22, endereço 0x68 (a EEPROM AT24C32 do módulo fica sem uso) |
| Fotocélula | contato seco NC do receptor: COM no GND, NC no GPIO 34 |

---

## Hardware & Fiação

| Sinal | Partida (T-A7670E) | Chegada (DevKit) | Observação |
|---|---|---|---|
| LoRa SCK / MISO / MOSI | 18 / 19 / 23 | 18 / 19 / 23 | VSPI; `SPI.begin(18, 19, 23, 32)` antes de `LoRa.begin` |
| LoRa NSS / RST / DIO0 | 32 / 15 / 39 | 32 / 15 / 39 | DIO0 ligado (LORA-06), mas a recepção é por polling |
| Fotocélula (NC) | 34 | 34 | Pull-up externo de 10 kΩ para 3V3 + 10 kΩ em série e 100 nF para GND; feixe cortado = contato aberto = HIGH |
| DS3231 SDA / SCL | 21 / 22 | — | O ZS-042 já tem pull-ups de 4,7 kΩ em SDA/SCL |
| R200 TX → RX2 / R200 RX ← TX2 | 13 / 14 | — | Sem cartão SD na T-A7670E |
| GPIO 12 | saída LOW no começo do `setup()` | não usar | Desliga modem e SD (PWR-06); strapping |
| Não usar | 2, 4, 5, 25, 26, 27, 33, 35, 36 | — | Modem, SD, ADC da bateria e do solar |

**Energia (as duas placas):** 12 V → interruptor manual → (emissor + receptor da fotocélula) e (conversor Snvi 12→5 V). Partida: saída USB-A do Snvi → cabo USB-A/USB-C curto na T-A7670E; R200 nos bornes de saída do Snvi. Chegada: saída USB-A → cabo USB-A/micro-USB do DevKit. LoRa e DS3231 no 3V3 da própria placa. GND comum entre conversor, placa, R200 e COM da fotocélula.

**ZS-042:** retirar o resistor de 200 Ω (ou o diodo) do circuito de carga ao lado do suporte da CR2032, para não carregar uma bateria que não é recarregável. O resto do módulo fica como está.

---

## Components

Arquivos com `*` existem nas duas pastas com conteúdo idêntico; `scripts/check-shared-copies.sh` faz o `diff` e roda no CI e na linha `**Build**` (AD-001).

### LoraProtocol `*`
- **Purpose**: codificar e decodificar `DEPART`, `ARRIVED` e `ACK` com `networkId` e CRC16-CCITT.
- **Location**: `firmware/*/lib/core/lora_protocol.{h,cpp}`
- **Interfaces**: `size_t encode(const Frame&, uint8_t* out, size_t cap)`; `DecodeResult decode(const uint8_t*, size_t, uint16_t networkId, Frame* out)` → `Ok | BadCrc | WrongNetwork | Malformed`
- **Covers**: LORA-05

### ReliableSender `*`
- **Purpose**: reenviar até receber `ACK(seq)`, a cada 1500 ms, no máximo 5 tentativas.
- **Location**: `firmware/*/lib/core/reliable_sender.{h,cpp}`
- **Interfaces**: `send(const Frame&, uint32_t nowMs)`, `onAck(uint16_t seq)`, `bool poll(uint32_t nowMs, Frame* toTransmit)`, `bool gaveUp()`
- **Covers**: LORA-02, EDGE-02

### BeamFilter `*`
- **Purpose**: transformar bordas do contato em cortes do feixe que duraram pelo menos `BEAM_DEBOUNCE_MS`.
- **Location**: `firmware/*/lib/core/beam_filter.{h,cpp}`
- **Interfaces**: `BeamFilter(uint32_t debounceMs)`; `void onEdge(bool open, uint32_t atMs)`; `bool poll(uint32_t nowMs, uint32_t* cutAtMs)` devolve um corte quando o contato está aberto há `>= debounceMs`, com o instante da abertura; um novo corte só sai depois que o contato voltar a fechar por `>= debounceMs`. `lastCuts()` devolve as últimas 5 aberturas já fechadas, com a duração e se viraram corte; por isso um repique do relé não esconde o corte real.
- **Covers**: BEAM-02, BEAM-03, CAL-02, EDGE-02

### R200Codec (partida)
- **Purpose**: montar os comandos do R200 e extrair EPCs do fluxo de bytes da UART.
- **Location**: `firmware/departure-ta7670e/lib/core/r200_codec.{h,cpp}`
- **Interfaces**: `buildSetRegionUs`, `buildSetChannelsBrazil`, `buildSetPower(uint16_t dbm, …)`, `buildMultiPoll(uint16_t count, …)`, `buildStopPoll(…)`; `class R200Parser { bool feed(uint8_t b, R200Event* out); }` aceita quadros fatiados e descarta lixo e checksum errado. `R200Event` = `TagRead{epc}` | `Ack{cmd}` | `Error{code}`
- **Covers**: RFID-01 (bytes), RFID-04 (EPC em hexadecimal maiúsculo), RFID-07 e RFID-11 (bytes dos comandos)

### TagWindow (partida)
- **Purpose**: guardar as leituras recentes e devolver os EPCs distintos de uma janela.
- **Location**: `firmware/departure-ta7670e/lib/core/tag_window.{h,cpp}`
- **Interfaces**: `add(const char* epc, uint32_t atMs)`; `size_t collect(uint32_t beamMs, TagList* out)` → EPCs distintos com `atMs` em `[beamMs-windowMs, beamMs+windowMs]`, na ordem da primeira leitura; `prune(uint32_t nowMs)` descarta leituras com mais de `2 * windowMs`; `windowMs` entra no construtor (500–5000, padrão 2000; o mínimo é o que o `MERGE_GAP_MS` de 1000 permite); `lastTags()` devolve as últimas 5 tags distintas com o instante da leitura, sem passar pelo `prune`.
- **Bound**: anel de 64 leituras, até 2 EPCs por viagem (RFID-08); o excesso gera `rfid: tag overflow`.
- **Covers**: RFID-02, RFID-03, RFID-05 (lista vazia), CFG-15, CAL-03, EDGE-02

### TripClock (partida)
- **Purpose**: saber se há hora válida, converter `millis` em epoch e em ISO-8601 `-03:00`, e decidir quando gravar o NTP no DS3231.
- **Location**: `firmware/departure-ta7670e/lib/core/trip_clock.{h,cpp}`
- **Interfaces**:
  - `void fromRtc(RtcReading r, uint32_t atMillis)` com `RtcReading{found, oscStopped, epochUtc}`: com `found && !oscStopped` a hora vira válida (CLK-02); `oscStopped` registra `rtc: time invalid` (CLK-03); `!found` registra `rtc: not found` (EDGE-04)
  - `void fromNtp(int64_t epochUtc, uint32_t atMillis)`; `bool rtcWriteDue(uint32_t nowMs)` verdadeiro na primeira hora NTP e depois a cada 3600000 ms (CLK-01)
  - `bool hasTime()`, `int64_t toEpoch(uint32_t eventMillis, uint32_t bootId)` (0 quando não converte), `static void formatIso(int64_t epochUtc, char out[26])`, `static const int64_t UNKNOWN_EPOCH` = 10800 (`1970-01-01T00:00:00-03:00`)
- **Dependencies**: `ILog`
- **Covers**: STO-02, STO-04, STO-05, CLK-01..03, EDGE-02, EDGE-04

### DepartureMachine (partida)
- **Purpose**: estados `Idle → Open → ArrivedPendingTags → (Complete | TimedOut)`, agrupamento de 3000 ms e deduplicação de `ARRIVED`.
- **Location**: `firmware/departure-ta7670e/lib/core/departure_machine.{h,cpp}`
- **Interfaces**:
  - `Action onBeam(uint32_t cutAtMs)` → `OpenTrip{Frame depart}` | `Grouped` | `IgnoredTripOpen` | `IgnoredStorageFull`
  - `Action onArrived(uint16_t seq, uint32_t delayMs, uint32_t nowMs)` → `Pending{Frame ack}` | `DuplicateAck{Frame ack}` | `Unknown`
  - `Action tick(uint32_t nowMs, const TagWindow&, const TripClock&)` → `Complete(TripRecord)` só depois de `t0 + window.windowMs()` (RFID-06), `TimedOut` ou nada
  - `uint32_t taggedTrips()`, `uint32_t untaggedTrips()`: viagens concluídas desde o boot; sem EPC registra `trip without tag`; `lastTripMs()`: duração da última (CAL-01)
- **Dependencies**: `IdSource` (UUID v4, `seq`, `bootId`), `bool storageFull()`, `ILog`
- **Covers**: RFID-10, CFG-14 (contagem), DEP-01..06, LORA-01 (partida), LORA-03, STO-01 (`end`), STO-06 (epoch no registro), RFID-02, RFID-06

### ArrivalMachine (chegada)
- **Purpose**: estados `Disarmed → Armed(seq) → Disarmed`, janela de 3000 ms após `ARRIVED`, deduplicação de `DEPART`.
- **Location**: `firmware/arrival-devkit/lib/core/arrival_machine.{h,cpp}`
- **Interfaces**: `onDepart(seq, nowMs)` → `Ack{Frame}`; `onBeam(cutAtMs)` → `SendArrived{seq, delayMs}` | `Orphan` | `Ignored`; `tick(nowMs)` → `Timeout`
- **Covers**: ARR-01..05, LORA-01 (chegada), LORA-04

### TripJson (partida)
- **Purpose**: montar o corpo do `POST /tirolesa/trips` e serializar o `TripRecord` da fila.
- **Location**: `firmware/departure-ta7670e/lib/core/trip_json.{h,cpp}`
- **Interfaces**: `size_t toBody(const TripRecord&, const TripClock&, uint32_t currentBootId, char* out, size_t cap)` → `{"id","start","end","passengers","identified"}`; `passengers` = EPCs distintos, no mínimo 1; `identified` = há pelo menos 1 EPC; sem hora, `start` = `UNKNOWN_EPOCH` e `end` = `start` + `(endMs - startMs) / 1000`; `size_t toStored(const TripRecord&, …)`, `bool fromStored(const char*, TripRecord*)`
- **Covers**: RFID-04, RFID-05, RFID-09, STO-02, STO-05, STO-06

### TripQueue (partida)
- **Purpose**: fila FIFO durável, um arquivo por viagem.
- **Location**: `firmware/departure-ta7670e/lib/core/trip_queue.{h,cpp}`, sobre `IFileStore` (LittleFS no hardware, `MemFileStore` no `native`)
- **Interfaces**: `begin()` (formata uma vez se o mount falhar), `push`, `peekOldest`, `removeOldest`, `moveOldestToDeadletter`, `size`, `full`
- **Format**: `/q/<seq-10-dígitos>.json`, escrito em `.tmp` e renomeado; `deadletter` em `/dl/`. Cheia com `MAX_QUEUED_TRIPS` (10000) ou menos de 64 KB livres.
- **Covers**: STO-01 (gravar antes da rede), STO-03, DEP-06, SYNC-06, SYNC-07, EDGE-03

### SyncOrchestrator (partida)
- **Purpose**: decidir quando há rodada e executá-la: heartbeat, depois as viagens da mais antiga para a mais nova.
- **Location**: `firmware/departure-ta7670e/lib/core/sync_orchestrator.{h,cpp}`
- **Interfaces**:
  - `bool due(uint32_t nowMs, bool justEnqueued)`: verdadeiro quando `justEnqueued` (SYNC-01), quando a fila não está vazia e passaram 300000 ms da última tentativa (SYNC-02), ou quando passaram 300000 ms do último heartbeat enviado (SYNC-12)
  - `RoundResult runRound(uint32_t nowMs)` sobre `IHttpsClient::post(path, headers, body, &status)` → códigos de SYNC-03..08
  - Antes de qualquer request: recusa `API_BASE_URL` sem `https://` (SYNC-09) e `API_DEVICE_KEY` vazio ou igual a `API_DEVICE_KEY_PLACEHOLDER` (SYNC-13, log `config: API_DEVICE_KEY missing`)
  - `bool shouldResetWifi()` verdadeiro na 5ª rodada seguida com falha de rede (EDGE-01)
  - Cada tentativa de heartbeat é avisada ao `HeartbeatLog` por `setHeartbeatMonitor()`: aceita, ou recusada com o motivo. `IHttpsClient::online()` separa `sem Wi-Fi` de `sem resposta da API`
- **Dependencies**: `TripQueue`, `TripClock`, `TripJson`, `HeartbeatLog`, `ILog`
- **Covers**: SYNC-01..09, SYNC-11..13, EDGE-01, HB-03

### HeartbeatLog (partida)
- **Purpose**: registrar os períodos sem heartbeat aceito e entregar as linhas prontas para a página.
- **Location**: `firmware/departure-ta7670e/lib/core/heartbeat_log.{h,cpp}`, sobre `IFileStore`
- **Interfaces**: `begin()` depois de `TripQueue::begin()`, que monta o LittleFS; `accepted(nowMs)`; `failed(reason, status, nowMs)`; `tick(nowMs, const TripClock&)` abre a ausência aos 300000 ms e converte as horas; `std::vector<AbsenceRow> rows(nowMs)` com `{start, end, duration, reason}` em texto, da mais recente para a mais antiga
- **Rules**: o início é o último heartbeat aceito, ou o boot; uma falha com menos de 300000 ms não vira ausência; o motivo é o da última tentativa; a duração vem dos `millis`, então existe mesmo sem hora
- **Format**: `/hb.json` inteiro, escrito em `.tmp` e renomeado, com até 50 ausências (~6 KB). Gravado ao abrir, ao encerrar, ao converter a hora e a cada falha com ausência aberta (no máximo 1 vez a cada 5 min, salvo viagem nova), para o HB-08
- **Concurrency**: `ILock` próprio; a `netTask` escreve e a `portalTask` lê
- **Covers**: HB-01..05, HB-07..10, EDGE-02

### Portal de configuração `*`

A `portalTask` é a única dona do Wi-Fi: atende o `WebServer`, roda o `WifiSupervisor` e lê o botão BOOT. A `netTask` só lê `WiFi.status()` e pede o reset do Wi-Fi (EDGE-01) por uma flag atômica. Toda regra do portal fica no core; o adaptador só traduz o request.

### DeviceConfig `*`
- **Purpose**: valores do portal, padrões do `config.h`, faixas aceitas e gravação atômica.
- **Location**: `firmware/*/lib/core/device_config.{h,cpp}`, sobre `IConfigStore { load, save, clear }`
- **Interfaces**: `DeviceConfig loadConfig(IConfigStore&, const DeviceConfig& defaults)`; `ApplyResult applyParams(const Form&, const DeviceConfig& saved, bool hasRfid)` → `Ok{next}` | `Rejected{fieldName}`. Um campo fora da faixa recusa o salvamento inteiro. Senha em branco mantém a atual. A configuração em uso é carregada uma vez no boot (CFG-05, CFG-07).
- **Ranges**: os da premissa "Faixas aceitas no portal". SSID 1–32 caracteres (limite do 802.11) e usuário do login 1–32 (a spec não define).
- **Covers**: CFG-05, CFG-06, CFG-07

### EventLog `*`
- **Purpose**: `ILog` que guarda os últimos 20 eventos.
- **Location**: `firmware/*/lib/core/event_log.{h,cpp}`
- **Covers**: CFG-09

### Portal `*`
- **Purpose**: responder cada request: login, página de status, formulários e reinício.
- **Location**: `firmware/*/lib/core/portal.{h,cpp}`
- **Interfaces**: `PortalResponse handle(const PortalRequest{method, path, user, password, form}, const PortalStatus&)` → `{status, body, effect}` com `effect` = `None` | `ConnectWifi{ssid, pass}` | `Reboot`
- **Routes**: `GET /` (status e formulários), `POST /wifi`, `POST /params`, `POST /reboot`. Sem login válido, 401 em todas.
- **Rules**: texto do usuário (SSID, `DEVICE_ID`, log) sai com escape HTML; senha nunca é renderizada; o `Portal` não recebe `API_DEVICE_KEY` nem `API_BASE_URL` (CFG-11). `PortalStatus` leva rede, IP, eventos, configuração em uso e, só na partida, hora, tamanho da fila, totais de viagens com e sem tag e as linhas de ausência. O `Portal` é igual nas duas placas e recebe as linhas já em texto. As medições chegam num `Measurements` (valores e instantes em `millis`), e o `Portal` formata e escreve `sem medição`.
- **Covers**: CFG-02, CFG-03, CFG-04, CFG-09, CFG-11, CFG-14, CFG-15 (campo), HB-04..06, CAL-01..06

### WifiSupervisor `*`
- **Purpose**: decidir quando conectar, desistir, tentar de novo e religar o Wi-Fi.
- **Location**: `firmware/*/lib/core/wifi_supervisor.{h,cpp}`
- **Interfaces**: `setCredentials(ssid, pass, nowMs)`; `WifiCommand tick(uint32_t nowMs, bool connected)` → `None` | `Connect` | `Disconnect` | `Reset`; `requestReset()`; `bool apEnabled()` (sempre verdadeiro). Tentativa de 30 s, nova tentativa 5 min depois.
- **Covers**: CFG-01, CFG-04, CFG-12, EDGE-01, EDGE-02

### BootHold `*`
- **Purpose**: reconhecer o BOOT pressionado por 10 s.
- **Location**: `firmware/*/lib/core/boot_hold.{h,cpp}`
- **Interfaces**: `bool poll(bool pressed, uint32_t nowMs)` verdadeiro uma vez por pressionamento. O adaptador chama `IConfigStore::clear()` (só o namespace `portal`) e reinicia.
- **Covers**: CFG-08, EDGE-02

### Medições entre tasks
`Measurements` (`lib/core/measurements.h`, `*`) é uma cópia protegida por mutex próprio: a `tripTask` (na chegada, o `loop`) publica no máximo 5 vezes por segundo e só copia a struct com o mutex; a `portalTask` copia e formata fora dele (SYNC-10, CFG-10). O estado do leitor vem de `ReaderWatchdog::responding(nowMs)`, e o sinal LoRa, de `LoRa.packetRssi()` no `lora_radio`.

### Adapters (`src/`)
- `beam_input.cpp` `*`: `attachInterrupt(34, isr, CHANGE)`; a ISR (`IRAM_ATTR`) põe `{nível, millis()}` numa fila FreeRTOS; o loop repassa ao `BeamFilter`. Pino de entrada sem pull-up interno (o 34 não tem).
- `lora_radio.cpp` `*`: `SPI.begin(18,19,23,32)`, `LoRa.setPins(32,15,39)`, `LoRa.begin(433E6)`, SF10, BW 125 kHz, sync `0x34`, CRC; `poll()` chama `parsePacket()` e repassa os bytes ao `LoraProtocol::decode`; `transmit()` usa `beginPacket`/`write`/`endPacket()` e volta a ouvir.
- `r200_uart.cpp`: `Serial2.begin(115200, SERIAL_8N1, 13, 14)`; no boot envia região US, lista de canais (RFID-11), potência `RFID_TX_POWER_DBM` e leitura contínua (RFID-07), refeita quando termina; a resposta ao `A9` registra `rfid: channels set` (RFID-12); sem quadro por 5 s registra `rfid: reader silent` e reconfigura.
- `littlefs_store.cpp`: `IFileStore` sobre LittleFS.
- `nvs_ids.cpp`: `IdSource` com `bootId` incrementado a cada boot, `seq` persistido e UUID v4 por `esp_random`.
- `rtc_ds3231.cpp`: `Wire.begin(21,22)`; lê `RtcReading` no boot e grava a hora quando `rtcWriteDue()`.
- `net_client.cpp` (partida): NTP (`configTime(0,0,"pool.ntp.br")`, hora válida quando `time()` > 2026-01-01) e `IHttpsClient` com `WiFiClientSecure::setCACert` + `HTTPClient` com timeout de 10 s (SYNC-09).
- `nvs_config.cpp` `*`: `IConfigStore` sobre `Preferences`, namespace `portal`, um blob versionado (versão 2, com `rfidWindowMs`; um blob da versão 1 é ignorado e valem os padrões do `config.h`).
- `wifi_link.cpp` `*`: `WiFi.mode(WIFI_AP_STA)`, `softAP("<DEVICE_ID>-setup", AP_PASSWORD)` e os comandos do `WifiSupervisor`.
- `portal_server.cpp` `*`: `WebServer` na porta 80, `portalTask` no core 0 com prioridade baixa, BOOT no GPIO 0, mutex no `EventLog`.
- `main.cpp` (partida): `pinMode(12, OUTPUT); digitalWrite(12, LOW)` como primeira linha do `setup()` (PWR-06); log de `esp_reset_reason()` e `bootId` (PWR-03); RTC antes da `tripTask` (CLK-02); `tripTask` (core 1, prioridade alta): fotocélula, R200, LoRa, `DepartureMachine`, `ReliableSender`, gravação na fila; `netTask` (core 0, prioridade baixa): NTP e `SyncOrchestrator`; `portalTask` (core 0): portal e Wi-Fi. Falam por filas FreeRTOS e pelo mutex da `TripQueue` (SYNC-10).
- `main.cpp` (chegada): superloop com `beam_input`, `lora_radio`, `BeamFilter`, `ArrivalMachine` e `ReliableSender`; log de `esp_reset_reason()` (PWR-03); `portalTask` no core 0 (CFG-10). A chegada não tem cliente HTTP (CFG-13).

---

## Protocolo R200

Fontes: `R200 user protocol V2.3.3.pdf` (`github.com/dantaeyoung/R200-UHF-Reader`, pasta `R200_documentation/`), `github.com/playfultechnology/arduino-rfid-R200` (`R200/R200.h`) e `github.com/m5stack/M5Unit-RFID`.

- **UART**: 115200 8N1, sinais em 3,3 V e alimentação de 5 V.
- **Quadro**: `AA | Type | Cmd | PL_MSB | PL_LSB | Param[PL] | Checksum | DD`. Type: `00` comando, `01` resposta, `02` notificação. Checksum = byte baixo da soma de Type até o último byte de Param.
- **Vetores de teste**: versão `AA 00 03 00 01 00 04 DD`; tag lida `AA 02 22 00 11 C9 34 00 30 75 1F EB 70 5C 59 04 E3 D5 0D 70 3A 76 EF DD` → RSSI `C9`, PC `3400`, EPC `30751FEB705C5904E3D50D70`, CRC `3A76`; sem tag `AA 01 FF 00 01 15 16 DD`.
- **Tamanho do EPC**: os 5 bits altos do PC dão o número de palavras de 16 bits.

| Cmd | Uso | Param |
|---|---|---|
| `07` | Região US (RFID-07) | `02` |
| `B6` | Potência (RFID-07) | dBm×100 big-endian (26 dBm = `0A 28`) |
| `A9` | Restringir canais à faixa Anatel (RFID-11), depois da região | quantidade (37 = `25`) + índices 0–10 e 26–51; `f = 902,25 + índice × 0,5 MHz`. Os índices 11–25 (907,75–914,75 MHz) ficam fora. Aceite conferido na bancada; se recusado, fica a região US inteira |
| `27` | Leitura contínua (RFID-01) | `22` + contagem `FF FF` |
| `28` | Parar | — |
| `FF` | Erro | `15` sem tag (ignorado), `17` comando inválido (log) |

---

## Data Models

```cpp
struct Frame {            // LoRa, little-endian
  uint16_t networkId;
  uint8_t  type;          // 1=DEPART 2=ARRIVED 3=ACK
  uint16_t seq;
  uint32_t delayMs;       // só ARRIVED
};                        // + CRC16-CCITT: 7 B (DEPART/ACK), 11 B (ARRIVED)

struct TripRecord {       // /q/<seq>.json
  char     id[37];        // UUID v4
  uint32_t seq, bootId;
  uint32_t startMs, endMs;
  int64_t  startEpoch, endEpoch;  // 0 = gravado sem hora (STO-04/05); != 0 = hora real (STO-06)
  uint8_t  tagCount;              // = passengers
  char     tags[2][63];           // EPC hex maiúsculo
};
// Enviado: {"id":"<uuid>","start":"2026-11-05T14:00:00-03:00","end":"...",
//           "passengers":2,"identified":true}
```

`seq` e `bootId` da partida ficam no NVS. A chegada guarda o último `seq` só em RAM.

### `config.h` (constantes)

Partida: `DEVICE_ID`, `AP_PASSWORD`, `PORTAL_USER`, `PORTAL_PASSWORD`, `API_BASE_URL` (https), `API_DEVICE_KEY`, `API_DEVICE_KEY_PLACEHOLDER`, `API_ROOT_CA`, `NETWORK_ID`, `TRIP_TIMEOUT_MS` (20000), `GROUP_WINDOW_MS` (3000), `BEAM_DEBOUNCE_MS` (50), `RFID_TX_POWER_DBM` (26), `RFID_WINDOW_MS` (2000), `MAX_QUEUED_TRIPS` (10000), pinos. Chegada: `DEVICE_ID`, `AP_PASSWORD`, `PORTAL_USER`, `PORTAL_PASSWORD`, `NETWORK_ID`, `TRIP_TIMEOUT_MS`, `GROUP_WINDOW_MS`, `BEAM_DEBOUNCE_MS`, pinos.

---

## Error Handling Strategy

| Error Scenario | Handling | User Impact |
|---|---|---|
| Sem `ACK` após 5 tentativas | log `lora: no ack`; a partida cai no timeout | Viagem incompleta no log |
| Corte do feixe menor que `BEAM_DEBOUNCE_MS` | descartado (BEAM-03) | Nenhum; se cortes reais forem descartados, baixar o valor no `config.h` |
| R200 mudo ou desconectado | log `rfid: reader silent`, reconfiguração a cada 5 s; viagem com `passengers: 1` e `identified: false` | O total sem tag sobe na página (RFID-05, CFG-14) |
| Mais de 2 EPCs na janela | guarda os 2 primeiros e registra `rfid: tag overflow` | Ajustar a potência |
| DS3231 ausente | log `rtc: not found`; hora só pelo NTP (EDGE-04) | Viagens sem Wi-Fi no boot vão com a data de 1970 (STO-05) |
| DS3231 com OSF = 1 | log `rtc: time invalid` até o NTP (CLK-03) | Igual ao anterior até o primeiro NTP |
| Rede configurada não conecta em 30 s | rede própria continua ligada; nova tentativa em 5 min (CFG-12) | Operador ajusta pelo celular |
| Parâmetro fora da faixa | salvamento recusado com o nome do campo (CFG-06) | Operador corrige e salva de novo |
| `API_DEVICE_KEY` vazio ou placeholder | nenhum request; log `config: API_DEVICE_KEY missing` (SYNC-13) | Viagens acumulam até o `config.h` ser corrigido |
| Heartbeat falha | rodada encerrada; nova tentativa em 5 min; aos 5 min sem heartbeat aceito, ausência registrada (HB-01) | Aparece na página |
| `/hb.json` ilegível ou sem gravar | começa vazio ou segue em memória, com `heartbeat log: ...` no log | Histórico de ausências perdido; as viagens não mudam |
| 5 rodadas seguidas sem rede | `WiFi.disconnect(true)` + reconexão | Nenhum |
| Certificado da API não confere | trata como falha de rede (SYNC-04/08) e registra `tls: verify failed` | Viagens acumulam; trocar a CA no `config.h` |
| 400/422 | o payload vai para `/dl/` | Exige ver o log |
| LittleFS não monta | formata uma vez e registra `storage formatted` | Perde a fila anterior |
| Fila cheia | ignora partidas e registra `storage full` | Lançamento não contado (decisão do usuário) |

---

## Risks & Concerns

| Concern | Location | Impact | Mitigation |
|---|---|---|---|
| O CI compila o firmware da raiz | `.github/workflows/ci-test.yml:34-38` (`pio run`, `pio test -e native`) | Quebra quando a raiz for apagada | T3 reescreve o CI em matriz para as duas pastas |
| Docs descrevem SIM800L/SIM7600 e o painel | `README.md`, `.github/copilot-instructions.md`, `.github/AGENTS.md` | Docs erradas | Task de docs no fim |
| `include/config.h` versionado | `include/config.h:51-52` | Hoje só tem placeholders, mas o novo `config.h` terá a `X-Device-Key` | `config.h` no `.gitignore` de cada pasta; só o `config.example.h` é versionado |
| `LoRa.begin()` chama `SPI.begin()` sem pinos | `sandeepmistry/LoRa` `LoRa.cpp` | Pinos SPI errados se o core não usar o VSPI padrão | `SPI.begin(18,19,23,32)` antes; 18/19/23 já são o VSPI padrão; confirmado no primeiro teste de bancada (`LoRa.begin` retorna 1) |
| `RTC_DS3231::now()` não acusa erro de I2C | RTClib `RTC_DS3231.cpp` | Hora lixo se o módulo soltar depois do boot | `begin()` no boot decide `found`; hora inválida (ano < 2026) é tratada como `oscStopped` |
| Protocolo do R200 vindo de terceiros | `r200_codec.cpp` | Parser errado = toda viagem sai sem tag | Vetores de teste do PDF; na bancada, comparar um EPC lido com a etiqueta |
| Picos do R200 sem capacitor no 5 V | alimentação | Brownout ou VBUS < 5 V desliga a T-A7670E | PWR-02 medido na bancada; baixar `RFID_TX_POWER_DBM` se falhar |
| GPIO 34/39 sem pull-up interno | `beam_input.cpp`, fiação | Entrada flutuando = cortes falsos | Pull-up externo de 10 kΩ obrigatório na fiação (BEAM-01) |
| Rede própria sempre ligada, portal em HTTP | `portal_server.cpp` | Acesso indevido à configuração | WPA2 com `AP_PASSWORD` e login; aceito pelo usuário. Trocar os padrões antes de instalar |
| O `.gitignore` da raiz ignora `lib/` | `.gitignore` | `lib/core/` das duas placas ficaria fora do git | T1 remove a regra |
| `config.h` fora do git | `firmware/*/include/` | Clone limpo e CI não compilam | CI e README copiam `config.example.h` para `config.h` |
| CA da API expira | `config.h` | TLS falha e as viagens acumulam | Log `tls: verify failed`; usar a CA raiz |

---

## Tech Decisions

| Decision | Choice | Rationale |
|---|---|---|
| Recepção LoRa | `parsePacket()` por polling, sem `onReceive` | Evita SPI dentro de interrupção e o pulso falso dos GPIO 36/39 no DIO0 |
| Filtro do feixe no core | `BeamFilter` puro, a ISR só registra bordas | O debounce é regra de contagem e precisa de teste no `native` |
| Hora da partida | DS3231 no boot, NTP grava no DS3231 no máximo 1x/hora; offset fixo `-03:00` | O Brasil não tem horário de verão desde 2019; poupa escrita no RTC |
| Epoch no registro | `startEpoch`/`endEpoch` gravados quando há hora | A fila sobrevive ao interruptor e sai com hora real no dia seguinte (STO-06) |
| Arquivos compartilhados | `lora_protocol`, `reliable_sender`, `beam_filter`, o core do portal, `beam_input.cpp`, `lora_radio.cpp`, `nvs_config.cpp`, `wifi_link.cpp`, `portal_server.cpp` copiados; `scripts/check-shared-copies.sh` compara | Aplicação do AD-001 a todo código comum às duas placas |
| Board da T-A7670E | `board = esp32dev`, sem flags de PSRAM | O firmware não usa PSRAM; evita depender do perfil WROVER |
| Histórico de ausências | um arquivo único com 50 entradas, reescrito | São poucos registros e poucas gravações; um arquivo por ausência gastaria um bloco de 4 KB da fila para cada uma |
| Fila | um arquivo por viagem com rename atômico | Desligar no interruptor nunca deixa um JSON pela metade |
