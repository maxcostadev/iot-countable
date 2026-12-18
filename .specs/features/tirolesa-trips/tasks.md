# Tirolesa Trips Tasks

## Execution Protocol (MANDATORY -- do not skip)

Implement these tasks with the `tlc-spec-driven` skill: **activate it by name and follow its Execute flow and Critical Rules.** Do not search for skill files by filesystem path. The skill is the source of truth for the full flow (per-task cycle, sub-agent delegation, the walk, check_proofs, the Verifier and the screens sub-agent).

**If the skill cannot be activated, STOP and tell the user - do not proceed without it.**

---

**Design**: `.specs/features/tirolesa-trips/design.md`
**Status**: Approved - T1–T50 concluídas; faltam as verificações de bancada
**Approved**: 2026-12-18 - user: "sim prossiga corrigindo conforme sua sugestão para o bom funcionamento"
**Previous approval**: 2026-12-18 - user: "implemente tudo que ainda falta nas specs"
**Previous approval**: 2026-12-17 - user: "aprovo as tasks pode executar com os sub-agents"
**Mutations**: 3
**Build**: `pio run -d firmware/departure-ta7670e -e t-a7670e; pio run -d firmware/arrival-devkit -e esp32dev; pio test -d firmware/departure-ta7670e -e native; pio test -d firmware/arrival-devkit -e native; bash scripts/check-shared-copies.sh; bash scripts/check-arrival-no-api.sh`

---

## Test Coverage Matrix

> Generated from codebase, project guidelines, and spec - confirm before Execute. Guidelines found: `.github/copilot-instructions.md` (Testing Requirements: debounce, overflow, reconnection, storage, JSON payload), `.github/workflows/ci-test.yml` (`pio test -e native`), `test/test_dataManager/test_main.cpp` (Unity). Nenhum lint configurado no repo.

| Code Layer | Required Test Type | Coverage Expectation | Location Pattern | Run Command |
| ---------- | ------------------ | -------------------- | ---------------- | ----------- |
| Core (`lib/core/*`: filtro do feixe, máquinas de estado, portal, protocolo, R200, tags, relógio, JSON, fila, sincronização) | unit | Todos os ramos; 1:1 com os ACs da spec; todo edge case listado | `firmware/*/test/test_<module>/test_main.cpp` | `pio test -d firmware/<board> -e native` |
| Adaptadores de hardware (`src/*`: ISR, rádio, UART, LittleFS, NVS, RTC, Wi-Fi, `main.cpp`) | none | build gate + walk na bancada (checks com `Proof: walk`) | `firmware/*/src/` | `pio run -d firmware/<board>` |
| Config / CI / scripts / docs | none | build gate | - | build gate |

Cada `test_main.cpp` usa o filtro por `argv` (macro `RUN`): `pio test ... -f <suite> -a <test_name>` roda um único teste, e um nome inexistente faz a suíte falhar (PlatformIO 6.2.0 local).

## Gate Check Commands

> Generated from codebase - confirm before Execute.

| Gate Level | When to Use | Command |
| ---------- | ----------- | ------- |
| Quick | Tasks de core (testes unitários) | `pio test -d firmware/<board> -e native` |
| Full | Igual ao Quick; não existem testes de integração | `pio test -d firmware/departure-ta7670e -e native; pio test -d firmware/arrival-devkit -e native` |
| Build | Scaffold, adaptadores, CI, docs, fim de fase | a linha `**Build**` acima |

---

## Execution Plan

### Phase 1: Scaffold

```
T1 → T2 → T3
```

### Phase 2: Core compartilhado

```
T4 → T5 → T6
```

### Phase 3: Core do portal

```
T7 → T8 → T9 → T10 → T11 → T12
```

### Phase 4: Core da partida (leitura e estado)

```
T13 → T14 → T15 → T16
```

### Phase 5: Core da partida (fila e envio)

```
T17 → T18 → T19
```

### Phase 6: Chegada (DevKit)

```
T20 → T21 → T22 → T23 → T24 → T25 → T26
```

### Phase 7: Hardware da partida

```
T27 → T28 → T29 → T30 → T31 → T32
```

### Phase 8: Documentação

```
T33
```

### Phase 9: Core das viagens e ausências

```
T34 → T35 → T36 → T37
```

### Phase 10: Core das medições

```
T38 → T39 → T40 → T41 → T42
```

### Phase 11: Portal e hardware

```
T43 → T44 → T45 → T46 → T47 → T48
```

### Phase 12: Canais do R200

```
T49 → T50
```

---

## Task Breakdown

### T1: Scaffold do projeto da partida

**What**: Projeto PlatformIO com os ambientes `t-a7670e` (`board = esp32dev`, `board_build.filesystem = littlefs`, `lib_deps`: `sandeepmistry/LoRa`, `adafruit/RTClib`, `bblanchon/ArduinoJson@^7`, versão da plataforma fixada) e `native` (Unity, ArduinoJson, `-I lib/core`), `include/config.example.h` com as constantes do design, `.gitignore` com `include/config.h`, a remoção da regra `lib/` do `.gitignore` da raiz, e a suíte `test/test_smoke` com o filtro `RUN`.
**Where**: `firmware/departure-ta7670e/platformio.ini`
**Depends on**: None
**Reuses**: `[env:native]` do `platformio.ini` da raiz; `test/test_dataManager/test_main.cpp` (estilo Unity)
**Requirement**: AD-001

**Done when**:

- [x] `pio run -d firmware/departure-ta7670e -e t-a7670e` compila um `main.cpp` vazio
- [x] `pio test -d firmware/departure-ta7670e -e native -f test_smoke -a test_smoke_runs` passa, e `-a nao_existe` falha
- [x] `config.example.h` traz todas as constantes da seção `config.h` do design, com `API_DEVICE_KEY` igual a `API_DEVICE_KEY_PLACEHOLDER`
- [x] `git check-ignore firmware/departure-ta7670e/lib/core/x.cpp` não casa
- [x] Test count: 1 teste passa

**Tests**: unit
**Gate**: quick
**Commit**: `chore(departure): scaffold PlatformIO project for T-A7670E`

---

### T2: Scaffold do projeto da chegada

**What**: Projeto PlatformIO com os ambientes `esp32dev` (`lib_deps`: `sandeepmistry/LoRa`) e `native`, `config.example.h`, `.gitignore` e `test/test_smoke` com o filtro `RUN`.
**Where**: `firmware/arrival-devkit/platformio.ini`
**Depends on**: T1
**Reuses**: estrutura de T1
**Requirement**: AD-001

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila
- [x] `pio test -d firmware/arrival-devkit -e native -f test_smoke -a test_smoke_runs` passa
- [x] Test count: 1 teste passa

**Tests**: unit
**Gate**: quick
**Commit**: `chore(arrival): scaffold PlatformIO project for ESP32 DevKit`

---

### T3: Substituir o firmware da raiz pela matriz no CI

**What**: Apagar `src/`, `include/`, `test/`, `platformio.ini`, `diagram.json`, `wokwi.toml` e os `scripts/*simulator*.sh`, `scripts/simulate-hardware.sh` e `scripts/test-environment.sh`, e reescrever o CI para compilar e testar as duas pastas e rodar `scripts/check-shared-copies.sh` (que nasce em T12).
**Where**: `.github/workflows/ci-test.yml`
**Depends on**: T2
**Reuses**: estrutura atual do workflow
**Requirement**: AD-001

**Done when**:

- [x] O CI copia `config.example.h` para `config.h` antes de compilar
- [x] Não sobra nada na raiz que compile firmware
- [x] O workflow roda `pio run` e `pio test -e native` nas duas pastas e o script de cópias
- [x] A linha `**Build**`, sem o script de cópias, passa localmente

**Tests**: none
**Gate**: build
**Commit**: `chore: replace root firmware with per-board projects in CI`

---

### T4: LoraProtocol

**What**: `encode`/`decode` dos quadros `DEPART`, `ARRIVED` e `ACK` com `networkId` e CRC16-CCITT, mais vetores de referência em bytes.
**Where**: `firmware/departure-ta7670e/lib/core/lora_protocol.cpp`
**Depends on**: None (a Fase 1 termina antes)
**Reuses**: modelo `Frame` do design
**Requirement**: LORA-05

**Done when**:

- [x] Teste nomeado na Check C14
- [x] Ida e volta de cada tipo de quadro; vetores fixos batem byte a byte
- [x] `BadCrc`, `WrongNetwork` e `Malformed` (tamanho errado, tipo desconhecido)
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_lora_protocol`
- [x] Test count: ≥ 6 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): LoRa frame codec with CRC16 and network id`

---

### T5: ReliableSender

**What**: Reenvio até `ACK(seq)`: 1500 ms de intervalo, 5 tentativas no total, aritmética segura na volta do `millis()`.
**Where**: `firmware/departure-ta7670e/lib/core/reliable_sender.cpp`
**Depends on**: T4
**Reuses**: `Frame` de T4
**Requirement**: LORA-02, EDGE-02

**Done when**:

- [x] Teste nomeado na Check C13
- [x] Envio imediato, reenvios em 1500/3000/4500/6000 ms, nenhum depois do 5º e `gaveUp()` verdadeiro
- [x] `onAck(seq)` interrompe os reenvios; `ACK` com outro `seq` é ignorado
- [x] Um envio que começa em `0xFFFFF000` continua correto depois da volta
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_reliable_sender`
- [x] Test count: ≥ 4 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): reliable LoRa sender with ack and 5 retries`

---

### T6: BeamFilter

**What**: Filtro que recebe bordas do contato e devolve um corte por abertura que durou `>= BEAM_DEBOUNCE_MS`, com o instante da abertura; rearma só depois do contato fechado por `>= BEAM_DEBOUNCE_MS`.
**Where**: `firmware/departure-ta7670e/lib/core/beam_filter.cpp`
**Depends on**: T5
**Reuses**: -
**Requirement**: BEAM-02, BEAM-03, EDGE-02

**Done when**:

- [x] Testes nomeados nas Checks C57 e C60
- [x] Com `debounceMs` = 50, pulsos de 10 e 49 ms não viram corte; 50 e 200 ms viram exatamente um corte cada, com o instante da abertura
- [x] Repique no fechamento (aberto-fechado-aberto em menos de 50 ms) não gera segundo corte
- [x] Funciona através da volta do `millis()`
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter`
- [x] Test count: ≥ 4 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): beam debounce filter`

---

### T7: EventLog

**What**: Interface `ILog` e anel com os últimos 20 eventos.
**Where**: `firmware/departure-ta7670e/lib/core/event_log.cpp`
**Depends on**: None (a Fase 2 termina antes)
**Reuses**: -
**Requirement**: CFG-09

**Done when**:

- [x] Testes nomeados nas Checks C75
- [x] O 21º evento descarta o mais antigo
- [x] Test count: ≥ 2 testes passam
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_event_log`

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): event log keeping the last 20 entries`

---

### T8: DeviceConfig

**What**: Configuração do portal: padrões, faixas, recusa do salvamento inteiro, senha em branco mantém a atual, `IConfigStore` e `MemConfigStore` de teste.
**Where**: `firmware/departure-ta7670e/lib/core/device_config.cpp`
**Depends on**: T7
**Reuses**: -
**Requirement**: CFG-05, CFG-06, CFG-07

**Done when**:

- [x] Testes nomeados nas Checks C65, C66 e C67
- [x] Cada faixa testada nos dois limites e um passo fora deles
- [x] Test count: ≥ 8 testes passam
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_device_config`

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): portal config with accepted ranges`

---

### T9: Portal

**What**: Rotas, login, páginas com escape HTML e efeitos `ConnectWifi`/`Reboot`.
**Where**: `firmware/departure-ta7670e/lib/core/portal.cpp`
**Depends on**: T8
**Reuses**: `DeviceConfig` (T8), `EventLog` (T7)
**Requirement**: CFG-02, CFG-03, CFG-04, CFG-09, CFG-11

**Done when**:

- [x] Testes nomeados nas Checks C45, C46, C64, C74 e C76
- [x] SSID com `<` e `"` sai escapado; nenhuma senha aparece no HTML
- [x] Test count: ≥ 8 testes passam
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_portal`

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): portal request handling with login`

---

### T10: WifiSupervisor

**What**: Rede própria sempre ligada, tentativa de 30 s, nova tentativa a cada 5 min, reset pedido pela sincronização.
**Where**: `firmware/departure-ta7670e/lib/core/wifi_supervisor.cpp`
**Depends on**: T9
**Reuses**: -
**Requirement**: CFG-01, CFG-04, CFG-12, EDGE-01, EDGE-02

**Done when**:

- [x] Testes nomeados nas Checks C71 e C72
- [x] Funciona através da volta do `millis()`
- [x] Test count: ≥ 5 testes passam
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_wifi_supervisor`

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): wifi supervisor with always-on access point`

---

### T11: BootHold

**What**: Reconhece o BOOT pressionado por 10 s, uma vez por pressionamento.
**Where**: `firmware/departure-ta7670e/lib/core/boot_hold.cpp`
**Depends on**: T10
**Reuses**: -
**Requirement**: CFG-08, EDGE-02

**Done when**:

- [x] Testes nomeados nas Checks C68
- [x] 9999 ms não dispara; 10000 ms dispara uma vez
- [x] Test count: ≥ 3 testes passam
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_boot_hold`

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): boot button hold detector`

---

### T12: Copiar o core compartilhado para a chegada

**What**: Copiar `lora_protocol.*`, `reliable_sender.*`, `beam_filter.*`, `event_log.*`, `device_config.*`, `portal.*`, `wifi_supervisor.*`, `boot_hold.*` e as suítes deles para a chegada sem alteração, e criar `scripts/check-shared-copies.sh`, que compara cada arquivo compartilhado das duas pastas (inclusive `src/beam_input.cpp`, `src/lora_radio.cpp`, `src/nvs_config.cpp`, `src/wifi_link.cpp` e `src/portal_server.cpp` quando existirem) e falha em qualquer diferença.
**Where**: `scripts/check-shared-copies.sh`
**Depends on**: T11
**Reuses**: T4 a T11
**Requirement**: AD-001, LORA-05, LORA-02, BEAM-02, BEAM-03, CFG-01..09

**Done when**:

- [x] `bash scripts/check-shared-copies.sh` sai com 0; alterar um byte numa cópia faz sair com 1
- [x] Gate: `pio test -d firmware/arrival-devkit -e native`
- [x] Test count: os mesmos de T4 a T11 + smoke passam na chegada

**Tests**: unit
**Gate**: quick
**Commit**: `feat(arrival): share LoRa protocol, beam filter and portal core`

---

### T13: R200Codec

**What**: Comandos do R200 (região US, potência, leitura contínua, parar) e `R200Parser` que extrai EPCs de quadros fatiados e descarta lixo e checksum errado.
**Where**: `firmware/departure-ta7670e/lib/core/r200_codec.cpp`
**Depends on**: None (a Fase 3 termina antes)
**Reuses**: vetores do "Protocolo R200" no design
**Requirement**: RFID-01, RFID-04, RFID-07

**Done when**:

- [x] Testes nomeados nas Checks C22 e C25
- [x] O quadro de tag do PDF, entregue byte a byte, gera `TagRead` com EPC `30751FEB705C5904E3D50D70`
- [x] Checksum errado e lixo antes do `AA` são descartados; `AA 01 FF 00 01 15 16 DD` vira `Error{0x15}`
- [x] Bytes de região US, potência 26 dBm (`0A 28`) e leitura contínua conferem com o design
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec`
- [x] Test count: ≥ 5 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): R200 command builder and frame parser`

---

### T14: TagWindow

**What**: Anel de leituras com `millis` e `collect(beamMs)` dos EPCs distintos em `[beamMs-2000, beamMs+2000]`, limite de 8 EPCs com log `rfid: tag overflow`.
**Where**: `firmware/departure-ta7670e/lib/core/tag_window.cpp`
**Depends on**: T13
**Reuses**: -
**Requirement**: RFID-02, RFID-03, RFID-05, EDGE-02

**Done when**:

- [x] Testes nomeados nas Checks C17 e C18
- [x] Leituras em -2000, 0 e +2000 ms entram; -2001 e +2001 ficam fora
- [x] O mesmo EPC lido 5 vezes aparece uma vez; janela sem leituras devolve 0
- [x] O 9º EPC é descartado e gera o log
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window`
- [x] Test count: ≥ 5 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): tag window with distinct EPCs`

---

### T15: TripClock

**What**: Hora válida a partir do DS3231 (`RtcReading`) ou do NTP, conversão `millis` → epoch → ISO-8601 `-03:00`, `ZERO_ISO`, `rtcWriteDue()` (1x/hora) e os logs `rtc: time invalid` e `rtc: not found`.
**Where**: `firmware/departure-ta7670e/lib/core/trip_clock.cpp`
**Depends on**: T14
**Reuses**: `ILog` (T7)
**Requirement**: STO-02, CLK-01, CLK-02, CLK-03, EDGE-02, EDGE-04

**Done when**:

- [x] Testes nomeados nas Checks C24, C47, C48, C49 e C62
- [x] `1793898000` → `2026-11-05T14:00:00-03:00`; virada do dia em UTC
- [x] RTC com OSF 0 dá hora válida; OSF 1 e RTC ausente não dão, até o NTP
- [x] `rtcWriteDue` verdadeiro no primeiro NTP, falso até 3599999 ms depois, verdadeiro em 3600000 ms
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock`
- [x] Test count: ≥ 7 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): trip clock from DS3231 and NTP`

---

### T16: DepartureMachine

**What**: Máquina `Idle → Open → ArrivedPendingTags → (Complete | TimedOut)` com agrupamento de 3000 ms, `DEPART`, `ACK`, deduplicação de `ARRIVED`, `end = rx − delay_ms`, espera de `t0 + 2000` para as tags, epochs no registro quando há hora, bloqueio com a fila cheia e logs nomeados.
**Where**: `firmware/departure-ta7670e/lib/core/departure_machine.cpp`
**Depends on**: T15
**Reuses**: `Frame` (T4), `TagWindow` (T14), `TripClock` (T15), `IdSource` falso
**Requirement**: DEP-01..06, LORA-01, LORA-03, STO-01, STO-06, RFID-06, EDGE-02

**Done when**:

- [x] Testes nomeados nas Checks C1–C6, C12, C19, C21, C23, C29 e C59
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine`
- [x] Test count: ≥ 13 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): trip state machine with grouping and tag window`

---

### T17: TripJson

**What**: Corpo do `POST /tirolesa/trips` (`id`, `start`, `end`, `passengers`) com a regra de conversão por boot e o campo zerado, mais serialização do `TripRecord` para os arquivos da fila.
**Where**: `firmware/departure-ta7670e/lib/core/trip_json.cpp`
**Depends on**: None (a Fase 4 termina antes)
**Reuses**: ArduinoJson, `TripClock` (T15)
**Requirement**: RFID-04, RFID-05, STO-04, STO-05, STO-06

**Done when**:

- [x] Testes nomeados nas Checks C15, C16, C27, C28, C30
- [x] `fromStored(toStored(r))` devolve o mesmo registro
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json`
- [x] Test count: ≥ 6 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): trip JSON body and stored record`

---

### T18: TripQueue

**What**: Fila FIFO com um arquivo por viagem sobre `IFileStore` (`.tmp` + rename, `/q/` e `/dl/`), limite de `MAX_QUEUED_TRIPS` ou 64 KB livres, `begin()` que formata uma vez quando o mount falha; `MemFileStore` para os testes.
**Where**: `firmware/departure-ta7670e/lib/core/trip_queue.cpp`
**Depends on**: T17
**Reuses**: `TripJson` (T17)
**Requirement**: STO-03, DEP-06, SYNC-06, SYNC-07, EDGE-03

**Done when**:

- [x] Testes nomeados nas Checks C26 e C61
- [x] push/peek/remove em ordem FIFO; `full()` no limite; `.tmp` órfão ignorado no boot; `moveOldestToDeadletter()`
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_trip_queue`
- [x] Test count: ≥ 6 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): durable file-per-trip queue with deadletter`

---

### T19: SyncOrchestrator

**What**: `due()` (gravação, 5 min com fila, 5 min do último heartbeat) e `runRound()` sobre `IHttpsClient`: recusa de URL sem `https://` e de token vazio/placeholder, heartbeat, viagens da mais antiga para a mais nova, 2xx/409/400/422/5xx/timeout, e `shouldResetWifi()` na 5ª rodada seguida sem rede.
**Where**: `firmware/departure-ta7670e/lib/core/sync_orchestrator.cpp`
**Depends on**: T18
**Reuses**: `TripQueue` (T18), `TripJson` (T17), `TripClock` (T15); `FakeHttpsClient` com respostas roteirizadas
**Requirement**: SYNC-01..09, SYNC-11..13, EDGE-01

**Done when**:

- [x] Testes nomeados nas Checks C31–C39, C41–C43 e C58
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator`
- [x] Test count: ≥ 13 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): sync orchestrator with heartbeat gate and retry policy`

---

### T20: ArrivalMachine

**What**: Máquina `Disarmed → Armed(seq) → Disarmed` com timeout, janela de 3000 ms após `ARRIVED`, `ACK` de `DEPART`, deduplicação de `seq` e logs `orphan arrival` e `arrival timeout`.
**Where**: `firmware/arrival-devkit/lib/core/arrival_machine.cpp`
**Depends on**: None (a Fase 5 termina antes)
**Reuses**: `Frame` (T12)
**Requirement**: ARR-01..05, LORA-01, LORA-04

**Done when**:

- [x] Testes nomeados nas Checks C7–C11 e C20, mais `test_lora01_valid_depart_is_acked`
- [x] Gate: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine`
- [x] Test count: ≥ 7 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(arrival): arrival state machine with arming and dedup`

---

### T21: Adaptador da fotocélula

**What**: `beam_input.cpp`: GPIO 34 como entrada, `attachInterrupt(CHANGE)`, ISR `IRAM_ATTR` que põe `{nível, millis()}` numa fila FreeRTOS, e `drain()` que repassa as bordas ao `BeamFilter` (contato aberto = HIGH = feixe cortado).
**Where**: `firmware/arrival-devkit/src/beam_input.cpp`
**Depends on**: T20
**Reuses**: `BeamFilter` (T12)
**Requirement**: BEAM-01

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila
- [x] As suítes da chegada continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): photocell input on GPIO 34`

---

### T22: Adaptador do rádio LoRa

**What**: `lora_radio.cpp`: `SPI.begin(18,19,23,32)`, `LoRa.setPins(32,15,39)`, 433 MHz, SF10, BW 125 kHz, sync `0x34`, CRC; `poll()` por `parsePacket()` repassando ao `LoraProtocol::decode`; `transmit()` síncrono; log de falha quando `LoRa.begin` retorna 0.
**Where**: `firmware/arrival-devkit/src/lora_radio.cpp`
**Depends on**: T21
**Reuses**: `LoraProtocol` (T12)
**Requirement**: LORA-06

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila
- [x] As suítes da chegada continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): LoRa radio adapter with polling receive`

---

### T23: Adaptador NVS da configuração

**What**: `IConfigStore` sobre `Preferences`, namespace `portal`, blob versionado.
**Where**: `firmware/arrival-devkit/src/nvs_config.cpp`
**Depends on**: T22
**Reuses**: `DeviceConfig` (T12)
**Requirement**: CFG-05, CFG-08 (integração)

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila
- [x] As suítes da chegada continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): store portal config in NVS`

---

### T24: Adaptador do Wi-Fi

**What**: `WIFI_AP_STA`, `softAP("<DEVICE_ID>-setup", AP_PASSWORD)`, `WiFi.persistent(false)` e os comandos do `WifiSupervisor`.
**Where**: `firmware/arrival-devkit/src/wifi_link.cpp`
**Depends on**: T23
**Reuses**: `WifiSupervisor` (T12)
**Requirement**: CFG-01, CFG-12 (integração)

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila
- [x] As suítes da chegada continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): access point plus station wifi`

---

### T25: Servidor do portal

**What**: `WebServer` na porta 80, `portalTask` no core 0, BOOT no GPIO 0, mutex no `EventLog`.
**Where**: `firmware/arrival-devkit/src/portal_server.cpp`
**Depends on**: T24
**Reuses**: `Portal`, `BootHold` (T12)
**Requirement**: CFG-02, CFG-08, CFG-10 (integração)

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila
- [x] As suítes da chegada continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): portal web server task`

---

### T26: Firmware da chegada (main)

**What**: `main.cpp` em superloop: log de `esp_reset_reason()` (PWR-03), `beam_input` → `BeamFilter` → `ArrivalMachine`, `lora_radio` → `ArrivalMachine`/`ReliableSender`, transmissão de `ACK` e `ARRIVED`, carga da configuração no boot e `portalTask`; cria `scripts/check-arrival-no-api.sh`, que falha se a chegada usar cliente HTTP ou as constantes da API.
**Where**: `firmware/arrival-devkit/src/main.cpp`
**Depends on**: T25
**Reuses**: T12, T20 a T25
**Requirement**: ARR-01..05 (integração), PWR-03, CFG-10, CFG-13

**Done when**:

- [x] `pio run -d firmware/arrival-devkit -e esp32dev` compila sem warnings novos
- [x] Todas as suítes da chegada continuam passando
- [x] `bash scripts/check-arrival-no-api.sh` sai com 0

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): wire photocell and LoRa to arrival machine`

---

### T27: Adaptador LittleFS

**What**: `LittleFsStore` implementando `IFileStore` (abrir, gravar, renomear, listar, apagar, espaço livre, formatar).
**Where**: `firmware/departure-ta7670e/src/littlefs_store.cpp`
**Depends on**: None (a Fase 6 termina antes)
**Reuses**: interface de T18
**Requirement**: STO-03, EDGE-03 (integração)

**Done when**:

- [x] `pio run -d firmware/departure-ta7670e -e t-a7670e` compila
- [x] As suítes da partida continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): LittleFS file store adapter`

---

### T28: Adaptador NVS de ids

**What**: `NvsIds` implementando `IdSource`: `bootId` incrementado a cada boot, `seq` persistido, UUID v4 por `esp_random`.
**Where**: `firmware/departure-ta7670e/src/nvs_ids.cpp`
**Depends on**: T27
**Reuses**: interface de T16
**Requirement**: DEP-01, STO-04 (integração)

**Done when**:

- [x] `pio run -d firmware/departure-ta7670e -e t-a7670e` compila
- [x] As suítes da partida continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): NVS boot id, sequence and UUID source`

---

### T29: Adaptador UART do R200

**What**: `r200_uart.cpp`: `Serial2.begin(115200, SERIAL_8N1, 13, 14)`, configuração no boot (região, potência, leitura contínua), reenvio da leitura quando termina, `rfid: reader silent` após 5 s sem quadro, EPCs para o `TagWindow`.
**Where**: `firmware/departure-ta7670e/src/r200_uart.cpp`
**Depends on**: T28
**Reuses**: `R200Codec` (T13), `TagWindow` (T14)
**Requirement**: RFID-01, RFID-07 (integração)

**Done when**:

- [x] `pio run -d firmware/departure-ta7670e -e t-a7670e` compila
- [x] As suítes da partida continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): R200 UART adapter`

---

### T30: Adaptador do DS3231

**What**: `rtc_ds3231.cpp`: `Wire.begin(21,22)`, `RTC_DS3231::begin`, `lostPower()` e `now()` para montar `RtcReading` (ano < 2026 tratado como OSF), `adjust()` quando `rtcWriteDue()`.
**Where**: `firmware/departure-ta7670e/src/rtc_ds3231.cpp`
**Depends on**: T29
**Reuses**: `TripClock` (T15), RTClib
**Requirement**: CLK-01, CLK-02, CLK-03, EDGE-04 (integração)

**Done when**:

- [x] `pio run -d firmware/departure-ta7670e -e t-a7670e` compila
- [x] As suítes da partida continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): DS3231 RTC adapter`

---

### T31: Adaptador de rede (NTP e HTTPS)

**What**: NTP em `pool.ntp.br` repassado ao `TripClock` e `IHttpsClient` com `WiFiClientSecure::setCACert` + `HTTPClient` (timeout 10 s, `tls: verify failed`).
**Where**: `firmware/departure-ta7670e/src/net_client.cpp`
**Depends on**: T30
**Reuses**: interface de T19
**Requirement**: SYNC-09 (integração)

**Done when**:

- [x] `pio run -d firmware/departure-ta7670e -e t-a7670e` compila
- [x] As suítes da partida continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): NTP and HTTPS client`

---

### T32: Firmware da partida (main e tasks)

**What**: Copiar `beam_input.cpp`, `lora_radio.cpp`, `nvs_config.cpp`, `wifi_link.cpp` e `portal_server.cpp` da chegada sem alteração; `main.cpp` com GPIO 12 em LOW na primeira linha, log de reset e `bootId`, leitura do DS3231 antes da `tripTask`, `tripTask` (core 1) e `netTask` (core 0) e `portalTask` ligadas por filas FreeRTOS e pelo mutex da `TripQueue`.
**Where**: `firmware/departure-ta7670e/src/main.cpp`
**Depends on**: T31
**Reuses**: todos os componentes de core; T21 a T25 copiados
**Requirement**: SYNC-10, CFG-10, EDGE-01, PWR-03, PWR-06, DEP-01..06 (integração)

**Done when**:

- [x] A linha `**Build**` passa por completo, inclusive `check-shared-copies.sh`
- [x] As suítes das duas pastas continuam passando

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): wire trip and network tasks`

---

### T33: Atualizar a documentação

**What**: README com hardware (T-A7670E, DevKit, Ra-01, R200, fotocélula de feixe direto, DS3231 ZS-042, conversor Snvi, interruptor), fiação pino a pino, retirada do circuito de carga do ZS-042, `config.h`, uso do portal e troca das senhas padrão, gravação das duas placas (cabo USB-A/USB-C, nada no GPIO 12) e troubleshooting pelos logs; `.github/copilot-instructions.md` e `.github/AGENTS.md` sem SIM800L, 4G e painel.
**Where**: `README.md`
**Depends on**: None (a Fase 7 termina antes)
**Reuses**: textos atuais onde ainda valem
**Requirement**: Out of Scope (firmware antigo sai), padrão de docs do projeto

**Done when**:

- [x] Nenhuma menção a SIM800L, 4G, painel web ou `pio run` na raiz como coisa atual
- [x] Os comandos documentados são os da linha `**Build**`

**Tests**: none
**Gate**: build
**Commit**: `docs: document departure and arrival firmwares and wiring`

---

### T34: Corpo da viagem com tipo e hora de 1970

**What**: `toBody` envia `passengers` com no mínimo 1, `identified`, e, sem hora, `start` em `1970-01-01T00:00:00-03:00` com `end` = `start` + duração; sai o `ZERO_ISO` do `TripClock`.
**Where**: `firmware/departure-ta7670e/lib/core/trip_json.cpp`
**Depends on**: None (a Fase 8 termina antes)
**Reuses**: `TripClock::formatIso`
**Requirement**: RFID-04, RFID-05, RFID-09, STO-05

**Done when**:

- [x] Testes nomeados nas Checks C15, C16, C28 e C78
- [x] Nenhuma ocorrência de `0000-00-00` em `firmware/`
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json`
- [x] Test count: ≥ 8 testes passam na suíte

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): send trip type and 1970 for unknown time`

---

### T35: Contagem de viagens com e sem tag

**What**: `DepartureMachine` conta as viagens concluídas com e sem EPC desde o boot e registra `trip without tag`.
**Where**: `firmware/departure-ta7670e/lib/core/departure_machine.cpp`
**Depends on**: T34
**Reuses**: estados atuais da máquina
**Requirement**: RFID-10, CFG-14

**Done when**:

- [x] Testes nomeados nas Checks C79 e C80
- [x] Uma viagem que dá timeout não entra em nenhum dos dois totais
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine`
- [x] Test count: ≥ 18 testes passam na suíte

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): count trips with and without a tag`

---

### T36: HeartbeatLog: regras das ausências

**What**: Abertura aos 300000 ms, encerramento, motivo, conversão de hora e linhas em texto, em memória.
**Where**: `firmware/departure-ta7670e/lib/core/heartbeat_log.cpp`
**Depends on**: T35
**Reuses**: `TripClock`, `ILog`
**Requirement**: HB-01, HB-02, HB-03, HB-05, HB-09, HB-10, EDGE-02

**Done when**:

- [x] Testes nomeados nas Checks C82, C83, C84, C86, C90 e C91
- [x] Uma falha resolvida em menos de 300000 ms não gera ausência
- [x] A abertura continua certa quando o `millis()` dá a volta
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log`
- [x] Test count: ≥ 8 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): record heartbeat absences`

---

### T37: HeartbeatLog: gravação em arquivo

**What**: `/hb.json` com `.tmp` + rename, limite de 50 e encerramento no boot da ausência que ficou aberta.
**Where**: `firmware/departure-ta7670e/lib/core/heartbeat_log.cpp`
**Depends on**: T36
**Reuses**: `IFileStore`, `MemFileStore`, padrão de gravação da `TripQueue` (T18)
**Requirement**: HB-07, HB-08

**Done when**:

- [x] Testes nomeados nas Checks C88 e C89
- [x] Um `/hb.json` ilegível começa vazio, com log, sem tocar em `/q`
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log`
- [x] Test count: ≥ 11 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): keep heartbeat absences across power off`

---

### T38: SyncOrchestrator avisa o HeartbeatLog

**What**: Cada tentativa de heartbeat, e cada rodada recusada por configuração, chega ao registro com o motivo certo.
**Where**: `firmware/departure-ta7670e/lib/core/sync_orchestrator.cpp`
**Depends on**: None (a Fase 9 termina antes)
**Reuses**: `FakeHttpsClient` da suíte
**Requirement**: HB-03

**Done when**:

- [x] Teste nomeado na Check C85
- [x] Os testes SYNC e EDGE-01 atuais passam sem mudança de asserção
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator`
- [x] Test count: ≥ 18 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): report heartbeat results to the absence log`

---

### T39: BeamFilter: últimos cortes

**What**: `lastCuts()` com as últimas 5 aberturas fechadas, duração e se contaram; arquivo igual nas duas placas.
**Where**: `firmware/departure-ta7670e/lib/core/beam_filter.cpp`
**Depends on**: T38
**Reuses**: `onEdge`, `settle`
**Requirement**: CAL-02

**Done when**:

- [x] Teste nomeado na Check C95
- [x] Os testes BEAM atuais passam sem mudança de asserção
- [x] `bash scripts/check-shared-copies.sh` passa
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter; pio test -d firmware/arrival-devkit -e native -f test_beam_filter`
- [x] Test count: ≥ 10 testes passam em cada placa

**Tests**: unit
**Gate**: full
**Commit**: `feat(core): keep the last beam cuts for calibration`

---

### T40: TagWindow: janela ajustável e últimas tags

**What**: A janela entra no construtor, a `DepartureMachine` usa `windowMs()`, e `lastTags()` devolve as últimas 5 tags distintas.
**Where**: `firmware/departure-ta7670e/lib/core/tag_window.cpp`
**Depends on**: T39
**Reuses**: `add`, `collect`, `prune`
**Requirement**: RFID-02, RFID-06, CFG-15, CAL-03

**Done when**:

- [x] Testes nomeados nas Checks C96 e C100
- [x] Com 2000 ms, os testes atuais da janela e da `DepartureMachine` passam com as mesmas asserções
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window; pio test -d firmware/departure-ta7670e -e native -f test_departure_machine`
- [x] Test count: ≥ 9 testes passam em `test_tag_window`

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): adjustable tag window and last tags read`

---

### T41: ReaderWatchdog: leitor respondendo

**What**: `responding(nowMs)` diz se chegou um quadro válido nos últimos 5000 ms.
**Where**: `firmware/departure-ta7670e/lib/core/reader_watchdog.cpp`
**Depends on**: T40
**Reuses**: `onFrame`, `SILENT_MS`
**Requirement**: CAL-04, EDGE-02

**Done when**:

- [x] Teste nomeado na Check C98
- [x] Sem nenhum quadro desde o boot, devolve falso
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_reader_watchdog`
- [x] Test count: ≥ 5 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): tell whether the tag reader answers`

---

### T42: DeviceConfig: RFID_WINDOW_MS

**What**: Campo `rfid_window_ms` de 500 a 5000, aceito só na partida, com o blob do NVS na versão 2 e `RFID_WINDOW_MS` no `config.example.h` da partida.
**Where**: `firmware/departure-ta7670e/lib/core/device_config.cpp`
**Depends on**: T41
**Reuses**: `setNumber`, `applyParams`
**Requirement**: CFG-15, CFG-06

**Done when**:

- [x] Teste nomeado na Check C101
- [x] `bash scripts/check-shared-copies.sh` passa
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_device_config; pio test -d firmware/arrival-devkit -e native -f test_device_config`
- [x] Test count: ≥ 14 testes passam em cada placa

**Tests**: unit
**Gate**: full
**Commit**: `feat(core): tag window as a portal setting`

---

### T43: Portal: totais e ausências

**What**: A página da partida mostra os totais com e sem tag e a lista de ausências; a da chegada, não. O arquivo é igual nas duas placas (AD-001).
**Where**: `firmware/departure-ta7670e/lib/core/portal.cpp`
**Depends on**: None (a Fase 10 termina antes)
**Reuses**: `escapeHtml`, `statusPage`
**Requirement**: CFG-14, HB-04, HB-06

**Done when**:

- [x] Testes nomeados nas Checks C81, C87 e C92
- [x] `bash scripts/check-shared-copies.sh` passa
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_portal; pio test -d firmware/arrival-devkit -e native -f test_portal`
- [x] Test count: ≥ 15 testes passam em cada placa

**Tests**: unit
**Gate**: full
**Commit**: `feat(core): show trip totals and heartbeat absences on the portal`

---

### T44: Portal: medições e campo da janela

**What**: Seção `Medições` a partir do `Measurements` e o campo `rfid_window_ms` na partida.
**Where**: `firmware/departure-ta7670e/lib/core/portal.cpp`
**Depends on**: T43
**Reuses**: `statusPage`, `input`
**Requirement**: CAL-01..06, CFG-15

**Done when**:

- [x] Testes nomeados nas Checks C97, C99 e C102
- [x] `bash scripts/check-shared-copies.sh` passa
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_portal; pio test -d firmware/arrival-devkit -e native -f test_portal`
- [x] Test count: ≥ 18 testes passam em cada placa

**Tests**: unit
**Gate**: full
**Commit**: `feat(core): show calibration measurements on the portal`

---

### T45: Sinal LoRa da última mensagem

**What**: `LoraRadio` guarda o RSSI e o instante do último quadro válido.
**Where**: `firmware/departure-ta7670e/src/lora_radio.cpp`
**Depends on**: T44
**Reuses**: `poll`, `LoRa.packetRssi()`
**Requirement**: CAL-05

**Done when**:

- [x] Só um quadro com CRC e `NETWORK_ID` certos atualiza o valor
- [x] `bash scripts/check-shared-copies.sh` passa
- [x] A linha `**Build**` passa por completo

**Tests**: none
**Gate**: build
**Commit**: `feat(core): keep the signal of the last LoRa message`

---

### T46: Ligar as medições na chegada

**What**: O `loop` publica cortes e sinal LoRa no `Measurements`, e a página da chegada os mostra.
**Where**: `firmware/arrival-devkit/src/main.cpp`
**Depends on**: T45
**Reuses**: `fillStatus`, `SharedLog`
**Requirement**: CAL-02, CAL-05, CFG-10

**Done when**:

- [x] A linha `**Build**` passa por completo
- [x] O mutex só cobre a cópia da struct

**Tests**: none
**Gate**: build
**Commit**: `feat(arrival): publish calibration measurements`

---

### T47: Ligar tudo no firmware da partida

**What**: Cria o `HeartbeatLog` com o próprio mutex, chama `tick` na `netTask`, implementa `online()`, usa `RFID_WINDOW_MS` da configuração, publica o `Measurements` e preenche o `PortalStatus`.
**Where**: `firmware/departure-ta7670e/src/main.cpp`
**Depends on**: T46
**Reuses**: `QueueLock`, `fillStatus`
**Requirement**: CFG-14, CFG-15, HB-01..10, CAL-01..05 (integração), SYNC-10

**Done when**:

- [x] A linha `**Build**` passa por completo
- [x] A `tripTask` não usa o mutex do `HeartbeatLog`
- [x] O `include/config.h` local ganha `RFID_WINDOW_MS` sem mudar os outros valores

**Tests**: none
**Gate**: build
**Commit**: `feat(departure): wire absences, trip totals and measurements`

---

### T48: Atualizar a documentação

**What**: README com os dois tipos de viagem, a data de 1970, as ausências, as medições, a ordem de calibração no local e os novos eventos do log.
**Where**: `README.md`
**Depends on**: T47
**Reuses**: seções atuais
**Requirement**: RFID-05, RFID-09, STO-05, CFG-14, CFG-15, HB-04, CAL-01..06

**Done when**:

- [x] Nenhuma menção a `0000-00-00` nem a `passengers` 0
- [x] A calibração começa com 600000 ms de tempo máximo nas duas placas e diz que medida orienta cada ajuste

**Tests**: none
**Gate**: build
**Commit**: `docs: document trip types, absences and on-site calibration`

---

### T49: R200Codec: lista de canais

**What**: `buildSetChannelsBrazil` monta o comando `A9` com os canais 0–10 e 26–51 da região US.
**Where**: `firmware/departure-ta7670e/lib/core/r200_codec.cpp`
**Depends on**: None (a Fase 11 termina antes)
**Reuses**: `buildCommand`
**Requirement**: RFID-11

**Done when**:

- [x] Teste nomeado na Check C107
- [x] `R200_COMMAND_MAX_BYTES` comporta o quadro de 45 bytes
- [x] Gate: `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec`
- [x] Test count: ≥ 6 testes passam

**Tests**: unit
**Gate**: quick
**Commit**: `feat(departure): build the reader channel list for the brazilian band`

---

### T50: Mandar a lista de canais na configuração do leitor

**What**: O `ReaderWatchdog` pede a lista de canais entre a região e a potência, o `r200_uart` a envia e registra `rfid: channels set` quando o leitor aceita; o README explica o evento.
**Where**: `firmware/departure-ta7670e/lib/core/reader_watchdog.cpp`
**Depends on**: T49
**Reuses**: `SEQUENCE`, `R200Uart::send`
**Requirement**: RFID-07, RFID-11, RFID-12

**Done when**:

- [x] Teste nomeado na Check C108
- [x] A reconfiguração depois de 5 s de silêncio manda a lista de novo
- [x] A linha `**Build**` passa por completo

**Tests**: unit
**Gate**: build
**Commit**: `feat(departure): keep the tag reader out of 907.5-915 MHz`

---

## Checks

**C1** - O primeiro corte sem viagem aberta abre uma viagem com UUID v4 válido e `start` (DEP-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep01_beam_opens_trip_with_uuid_v4_and_start`

**C2** - Um corte 2999 ms após a abertura é `Grouped`; com 3000 ms ou mais, não é (DEP-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep02_beam_within_3000ms_is_grouped`

**C3** - Um corte depois de 3000 ms com viagem aberta é ignorado e gera `departure ignored: trip open` (DEP-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep03_beam_after_window_with_open_trip_is_ignored`

**C4** - Abrir uma viagem gera exatamente um quadro `DEPART` com o `seq` da viagem (DEP-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep04_open_trip_emits_depart_with_seq`

**C5** - Sem `ARRIVED` em `TRIP_TIMEOUT_MS`, a viagem vira `TimedOut` e não é enfileirada (DEP-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep05_timeout_closes_incomplete_without_enqueue`

**C6** - Com a fila cheia, um corte é ignorado e gera `storage full` (DEP-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep06_storage_full_ignores_departure`

**C7** - `DEPART(seq)` arma a chegada; ao fim de `TRIP_TIMEOUT_MS` ela não está mais armada (ARR-01, AC 1)
Proof: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr01_depart_arms_for_timeout`

**C8** - Um corte com a chegada armada gera `ARRIVED(seq, delay_ms)` com o `seq` recebido e desarma (ARR-02, AC 2)
Proof: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr02_beam_when_armed_sends_arrived_and_disarms`

**C9** - Um corte com a chegada desarmada é ignorado e gera `orphan arrival` (ARR-03, AC 3)
Proof: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr03_beam_when_disarmed_is_orphan`

**C10** - Um corte 2999 ms após um `ARRIVED` é ignorado (ARR-04, AC 4)
Proof: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr04_beam_within_3000ms_after_arrived_is_ignored`

**C11** - Armada sem corte por mais de `TRIP_TIMEOUT_MS`, a chegada desarma e gera `arrival timeout` (ARR-05, AC 5)
Proof: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr05_armed_timeout_disarms_and_logs`

**C12** - Um `ARRIVED` válido faz a partida responder `ACK(seq)` (LORA-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_lora01_valid_arrived_is_acked`

**C13** - Sem `ACK`, há reenvio a cada 1500 ms até 5 tentativas no total, e então `gaveUp()` (LORA-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_reliable_sender -a test_lora02_resends_every_1500ms_up_to_5_attempts`

**C14** - Quadros com CRC inválido ou outro `NETWORK_ID` são descartados (`BadCrc` / `WrongNetwork`) (LORA-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_lora_protocol -a test_lora05_rejects_bad_crc_and_wrong_network`

**C15** - O corpo leva `"passengers"` igual ao número de EPCs distintos e não leva `tags`; o registro guarda os EPCs em hexadecimal maiúsculo (RFID-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_rfid04_body_has_passengers_and_record_keeps_uppercase_tags`

**C16** - Sem EPC na janela, o corpo leva `"passengers":1` (RFID-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_rfid05_no_tags_gives_one_passenger`

**C17** - Com a janela padrão, uma leitura em -2000 ms e outra em +2000 ms do corte entram na viagem; -2001 e +2001 ficam fora (RFID-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_rfid02_window_is_minus2000_to_plus2000`

**C18** - Um EPC lido 5 vezes na janela conta uma vez (RFID-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_rfid03_repeated_epc_counted_once`

**C19** - Com a janela padrão, um `ARRIVED` 500 ms após o corte só gera `Complete` em `t0 + 2000` ms (RFID-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_rfid06_arrived_before_window_end_waits_for_window`

**C20** - Um `DEPART` com `seq` repetido recebe `ACK` e não reinicia o timeout (LORA-04, AC 4)
Proof: `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_lora04_duplicate_depart_acks_without_rearming`

**C21** - Um `ARRIVED` com `seq` repetido recebe `ACK` e não gera segunda viagem completa (LORA-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_lora03_duplicate_arrived_acks_without_second_trip`

**C22** - O quadro de tag do PDF, entregue em pedaços, gera o EPC `30751FEB705C5904E3D50D70` (RFID-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec -a test_rfid01_parser_extracts_epc_from_sliced_frame`

**C23** - `end` = instante de recepção − `delay_ms`, e o `Complete` entrega o registro para a fila (STO-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_sto01_end_is_rx_minus_delay_and_record_is_enqueued`

**C24** - O epoch 1793898000 é formatado como `2026-11-05T14:00:00-03:00` (STO-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_sto02_formats_iso8601_minus_0300`

**C25** - Os comandos de região US, potência 26 dBm (`0A 28`) e leitura contínua batem byte a byte com o protocolo (RFID-07, AC 7)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec -a test_rfid07_region_power_and_multipoll_bytes`

**C26** - Depois de um reinício simulado, a fila devolve os mesmos registros na mesma ordem (STO-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_queue -a test_sto03_queue_survives_restart`

**C27** - `millis` gravados sem hora e com hora obtida no mesmo boot saem com a hora real (STO-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_sto04_converts_millis_after_time_same_boot`

**C28** - Uma viagem de 90 s sem hora conversível sai com `start` `1970-01-01T00:00:00-03:00` e `end` `1970-01-01T00:01:30-03:00` (STO-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_sto05_unknown_time_is_1970_plus_duration`

**C29** - Com hora válida, o registro completo leva `startEpoch` e `endEpoch` diferentes de zero (STO-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_sto06_record_stores_epochs_when_time_valid`

**C30** - Um registro com epoch gravado, enviado num boot posterior sem hora, sai com a hora real (STO-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_sto06_stored_epoch_used_in_later_boot`

**C31** - Gravar um registro torna a rodada devida (SYNC-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync01_enqueue_triggers_round`

**C32** - Com a fila não vazia, há nova rodada 300000 ms após a última tentativa, e não antes (SYNC-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync02_round_every_5min_while_queue_not_empty`

**C33** - Toda rodada começa com `POST /tirolesa/devices/heartbeat` e o header `X-Device-Key` (SYNC-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync03_round_starts_with_heartbeat_and_key`

**C34** - Com o heartbeat em falha (rede, timeout ou não-2xx), nenhum `POST /trips` acontece (SYNC-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync04_failed_heartbeat_sends_no_trip`

**C35** - Com o heartbeat em 2xx, as viagens saem da mais antiga para a mais nova, com `X-Device-Key` e `Content-Type: application/json` (SYNC-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync05_sends_oldest_first_with_headers`

**C36** - Uma resposta 2xx ou 409 ao `POST /trips` remove o payload da fila (SYNC-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync06_2xx_and_409_remove_from_queue`

**C37** - Uma resposta 400 ou 422 move o payload para `deadletter` e a rodada segue para o próximo (SYNC-07, AC 7)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync07_400_422_move_to_deadletter_and_continue`

**C38** - Falha de rede, timeout ou 5xx encerram a rodada e mantêm o payload (SYNC-08, AC 8)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync08_5xx_or_timeout_stops_round_keeps_payload`

**C39** - Uma URL base sem `https://` é recusada e nenhuma requisição sai (SYNC-09, AC 9)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync09_rejects_non_https_base_url`

**C40** - Com a rede travada numa rodada (API inacessível), um corte do feixe gera `DEPART` em menos de 50 ms (SYNC-10, AC 10)
Proof: walk - na bancada, com o Wi-Fi sem internet, o serial mostra `beam` e `lora tx DEPART` com diferença < 50 ms enquanto `net: heartbeat` está em curso

**C41** - Heartbeat e trips levam `X-Device-Key` com o valor de `API_DEVICE_KEY`, e o token não aparece no corpo nem no log (SYNC-11, AC 11)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync11_key_in_header_never_in_body_or_log`

**C42** - Com a fila vazia, há heartbeat 300000 ms após o último heartbeat enviado, mesmo depois de uma rodada com falha (SYNC-12, AC 12)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync12_heartbeat_every_5min_even_empty_and_after_failure`

**C43** - Com `API_DEVICE_KEY` vazio ou igual ao placeholder, nenhum request sai, a fila fica e o log registra `config: API_DEVICE_KEY missing` (SYNC-13, AC 13)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync13_missing_key_sends_nothing_and_logs`

**C44** - As duas placas mantêm a rede `<DEVICE_ID>-setup` com senha, também conectadas à rede configurada (CFG-01, AC 1)
Proof: walk - com cada placa conectada ao roteador, o celular ainda vê e entra em `<DEVICE_ID>-setup` com `AP_PASSWORD`

**C45** - Qualquer rota sem login responde 401 e nenhuma página sai (CFG-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg02_every_route_requires_login`

**C46** - Usuário ou senha errados respondem 401, sem nenhum valor de configuração no corpo (CFG-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg03_wrong_user_or_password_is_401_without_config`

**C47** - O primeiro NTP pede gravação no DS3231, e a próxima só sai 3600000 ms depois (CLK-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_clk01_rtc_write_at_most_once_per_hour`

**C48** - Uma leitura do DS3231 com OSF 0 dá hora válida antes de qualquer viagem (CLK-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_clk02_rtc_with_osf0_gives_valid_time`

**C49** - Com OSF 1 a hora é inválida até o NTP e o log registra `rtc: time invalid` (CLK-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_clk03_osf1_is_invalid_until_ntp_and_logs`

**C50** - A partida funciona só com os 12 V de entrada, com a T-A7670E e o R200 nos 5 V do conversor, nada no 3V3 (PWR-01, AC 1)
Proof: walk - na bancada, fonte de 12,0 V e de 14,6 V na entrada, placa e R200 ligados só pelo conversor, contagem pelo serial

**C51** - Com o R200 em 26 dBm lendo tags, a tensão de 5 V na entrada da T-A7670E fica entre 5,0 V e 5,25 V (PWR-02, AC 2)
Proof: walk - multímetro no 5 V da entrada da T-A7670E durante 1 min de leitura contínua com tags na antena

**C52** - Ao ligar, o log mostra o motivo do reinício e o `bootId` nas duas placas (PWR-03, AC 3)
Proof: walk - desligar e religar no interruptor; o serial de cada placa mostra `boot: reason=` e, na partida, `bootId=` incrementado

**C53** - A chegada funciona só com os 12 V de entrada, com o DevKit nos 5 V do conversor, nada no 3V3 (PWR-04, AC 4)
Proof: walk - na bancada, fonte de 12 V na entrada da chegada, DevKit ligado só pelo conversor, `DEPART` arma e o corte envia `ARRIVED`

**C54** - Desligar o interruptor apaga juntos emissor, receptor e conversor (PWR-05, AC 5)
Proof: walk - com o interruptor desligado, o LED da fotocélula e o da placa apagam e o multímetro mostra 0 V na saída do conversor

**C55** - O GPIO 12 fica em LOW desde o boot e o modem 4G não liga (PWR-06, AC 6)
Proof: walk - multímetro no GPIO 12 em 0 V após o boot e o LED do modem apagado

**C56** - A fotocélula é lida no GPIO 34, com o feixe cortado lido como HIGH (BEAM-01, AC 1)
Proof: walk - com o pull-up de 10 kΩ ligado, cortar o feixe com a mão gera `beam` no serial das duas placas

**C57** - Um contato aberto por 50 ms ou mais, com `BEAM_DEBOUNCE_MS` = 50, gera um único corte com o instante da abertura (BEAM-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_beam02_open_at_least_debounce_is_one_cut`

**C58** - Na 5ª rodada seguida sem rede, a sincronização pede o reset do Wi-Fi (EDGE-01)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_edge01_five_failed_rounds_request_wifi_reset`

**C59** - Janelas e timeouts continuam corretos quando `millis()` dá a volta em 0xFFFFFFFF (EDGE-02)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_edge02_window_and_timeout_across_millis_rollover`

**C60** - Um contato aberto por 10 ou 49 ms, com `BEAM_DEBOUNCE_MS` = 50, é descartado (BEAM-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_beam03_open_shorter_than_debounce_is_discarded`

**C61** - Se o mount falhar, a fila formata uma vez e gera `storage formatted` (EDGE-03)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_queue -a test_edge03_mount_failure_formats_once`

**C62** - Com o DS3231 ausente, a partida segue contando só com o NTP e registra `rtc: not found` (EDGE-04)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_edge04_missing_rtc_uses_ntp_only_and_logs`

**C63** - Os pinos do LoRa são 18/19/23/32/15/39 nas duas placas, e o enlace troca `DEPART`/`ACK`/`ARRIVED`/`ACK` na bancada (LORA-06, AC 6)
Proof: walk - as duas placas na bancada, `lora: begin ok` no serial de cada uma e uma viagem completa registrada

**C64** - Salvar SSID e senha grava na configuração e pede a conexão na hora (CFG-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg04_saving_wifi_stores_and_connects`

**C65** - Parâmetros válidos são gravados, a configuração em uso não muda e a próxima carga os devolve no lugar dos padrões (CFG-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg05_saved_params_apply_on_next_load`

**C66** - Um campo fora da faixa recusa o salvamento inteiro e devolve o nome do campo (CFG-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg06_out_of_range_rejects_whole_save_and_names_field`

**C67** - Novo login ou senha da rede própria só valem a partir da próxima carga (CFG-07, AC 7)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg07_new_credentials_required_from_next_load`

**C68** - O BOOT dispara com 10000 ms, uma vez, e não com 9999 ms (CFG-08, AC 8)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_boot_hold -a test_cfg08_fires_once_at_10s`

**C69** - O BOOT por 10 s volta aos padrões e mantém fila, `seq` e `bootId` (CFG-08, AC 8)
Proof: walk - com uma viagem na fila, segurar o BOOT por 10 s; a página volta aos padrões, a fila continua com 1 e o `seq` segue

**C70** - Durante o uso do portal, um corte do feixe continua gerando `beam` e a mensagem LoRa (CFG-10, AC 10)
Proof: walk - salvar e recarregar a página enquanto o feixe é cortado; o serial mostra cada corte

**C71** - Sem conexão em 30 s, a rede própria continua ligada e há nova tentativa a cada 5 min (CFG-12, AC 12)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_wifi_supervisor -a test_cfg12_gives_up_after_30s_and_retries_every_5min`

**C72** - Com a rede configurada conectada, o supervisor mantém a rede própria ligada (CFG-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_wifi_supervisor -a test_cfg01_access_point_stays_on_while_connected`

**C73** - A chegada não tem cliente HTTP nem as constantes da API (CFG-13, AC 13)
Proof: `bash scripts/check-arrival-no-api.sh`

**C74** - A página não mostra `API_DEVICE_KEY` nem `API_BASE_URL`, e um POST com esses campos não muda nada (CFG-11, AC 11)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg11_api_key_and_url_never_shown_or_accepted`

**C75** - O log guarda os últimos 20 eventos (CFG-09, AC 9)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_event_log -a test_cfg09_keeps_last_20_events`

**C76** - A página de status mostra rede, IP, eventos e, na partida, hora e tamanho da fila (CFG-09, AC 9)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg09_status_page_shows_network_ip_events_time_and_queue`

**C77** - Com 3 EPCs distintos na janela, a viagem leva 2, os lidos primeiro, e o log registra `rfid: tag overflow` (RFID-08, AC 8)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_rfid08_at_most_two_passengers`

**C78** - O corpo leva `"identified":true` com 1 EPC e `"identified":false` sem nenhum (RFID-09, AC 9)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_rfid09_identified_tells_trips_with_and_without_tag`

**C79** - Uma viagem concluída sem EPC registra `trip without tag`; com EPC, não registra (RFID-10, AC 10)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_rfid10_completed_trip_without_tag_is_logged`

**C80** - Duas viagens concluídas com EPC, uma sem e uma com timeout dão 2 com tag e 1 sem tag (CFG-14, AC 14)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_cfg14_counts_completed_trips_by_type`

**C81** - A página da partida mostra `Viagens com tag: 12` e `Viagens sem tag: 3` (CFG-14, AC 14)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg14_page_shows_trip_totals_by_type`

**C82** - Com falha, 299999 ms após o último heartbeat aceito não há ausência; com 300000 ms há uma, com início nesse heartbeat, ou no boot se não houve nenhum (HB-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb01_absence_opens_after_5min_with_failed_attempt`

**C83** - Um heartbeat aceito encerra a ausência aberta com o próprio instante (HB-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb02_accepted_heartbeat_closes_absence`

**C84** - O motivo é o da última tentativa: `sem Wi-Fi`, `sem resposta da API`, `API respondeu 503` ou `API não configurada` (HB-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb03_reason_is_the_last_attempt`

**C85** - Cada resultado da rodada chega ao registro com o motivo certo: sem conexão, timeout, 503, token vazio e 204 (HB-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_hb03_every_round_reports_its_heartbeat_result`

**C86** - Uma ausência aberta tem `em andamento` no lugar do fim (HB-05, AC 5)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb05_open_absence_reads_em_andamento`

**C87** - A página lista as ausências da mais recente para a mais antiga, com início, fim, duração e motivo (HB-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_hb04_page_lists_absences_newest_first`

**C88** - Depois de reiniciar ficam as 50 ausências mais recentes; a 51ª apaga a mais antiga (HB-07, AC 7)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb07_keeps_last_50_after_restart`

**C89** - Uma ausência aberta ao desligar volta encerrada no instante da última tentativa que falhou (HB-08, AC 8)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb08_open_absence_is_closed_at_last_failure_on_boot`

**C90** - Sem hora válida, início e fim são `sem hora` e a duração continua (HB-09, AC 9)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb09_without_time_shows_sem_hora_and_duration`

**C91** - Quando a hora chega no mesmo boot, início e fim passam para a hora real (HB-10, AC 10)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb10_times_are_converted_when_clock_becomes_valid`

**C92** - Sem ausências, a página da partida mostra `Nenhuma ausência registrada`; a da chegada não mostra a seção (HB-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_hb06_empty_list_message_only_on_departure`

**C93** - Com o roteador desligado por 10 min, a página mostra uma ausência `sem Wi-Fi`, e ela é encerrada quando a rede volta (HB-01..04)
Proof: walk - desligar o roteador por 10 min com a partida ligada; a página, aberta pela rede própria, mostra a ausência `em andamento` e depois encerrada

**C94** - Depois de uma viagem de 31400 ms, `lastTripMs()` é 31400; um timeout não muda o valor (CAL-01, AC 1)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_cal01_last_trip_duration`

**C95** - Com `BEAM_DEBOUNCE_MS` = 50, aberturas de 30 e 120 ms aparecem como `não contou` e `contou`, e só as 5 últimas ficam (CAL-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_cal02_last_cuts_with_duration_and_result`

**C96** - Ficam as 5 últimas tags distintas com o instante da última leitura, mesmo depois do `prune` (CAL-03, AC 3)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_cal03_last_five_distinct_tags`

**C97** - A página da partida mostra `31,4 s`, os cortes, as tags com a idade, o estado do leitor e o sinal em dBm com a idade (CAL-01..05)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cal_page_shows_measurements`

**C98** - O leitor responde até 5000 ms depois do último quadro e não responde a partir daí (CAL-04, AC 4)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_reader_watchdog -a test_cal04_responding_within_5s_of_last_frame`

**C99** - Sem medidas, cada uma mostra `sem medição`; a chegada mostra só cortes e sinal LoRa (CAL-06, AC 6)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cal06_missing_measurements_and_arrival_page`

**C100** - Com a janela em 500 ms, uma leitura em +501 ms fica fora; com 5000 ms, uma em +5000 ms entra (RFID-02, CFG-15)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_cfg15_window_size_is_configurable`

**C104** - Com a janela em 5000 ms, uma leitura 4800 ms antes do corte continua na janela depois da poda do loop (RFID-02, CFG-15)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_cfg15_wide_window_keeps_reads_before_the_beam_after_prune`

**C105** - Uma abertura de 30 ms depois de uma de 120 ms aparece como `não contou` (CAL-02, AC 2)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_cal02_short_opening_after_a_counted_one_is_not_counted`

**C106** - O firmware usa a janela salva: com `rfid_window_ms` em 500, salvo e reiniciado, uma tag lida 1 s depois do corte não entra na viagem (CFG-15)
Proof: walk - salvar 500 no portal da partida, reiniciar, passar o capacete e uma tag lida só ~1 s depois do corte: a viagem sai sem essa tag

**C101** - `rfid_window_ms` aceita 500 e 5000, recusa 499 e 5001 com o nome do campo, e a chegada o ignora (CFG-15, AC 15)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg15_tag_window_range_only_on_departure`

**C102** - O formulário da partida tem o campo `rfid_window_ms` com o valor gravado; o da chegada não tem (CFG-15, AC 15)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg15_tag_window_field_only_on_departure`

**C103** - Uma viagem real na bancada aparece nas medições das duas páginas, com o sinal LoRa de cada lado (CAL-01..05)
Proof: walk - fazer uma viagem simulada com uma tag na antena e recarregar as duas páginas: duração, cortes, tag, leitor respondendo e dBm aparecem; fazer uma viagem com tag e outra sem, e a página da partida mostra 1 viagem com tag e 1 sem (CFG-14)

**C107** - O comando `A9` leva 37 canais, todos dentro de 902–907,5 ou 915–928 MHz, byte a byte conforme o protocolo (RFID-11, AC 11)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec -a test_rfid11_channel_list_stays_out_of_907_5_to_915`

**C108** - No boot e na reconfiguração, a lista de canais sai depois da região e antes do inventário (RFID-11, AC 11)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_reader_watchdog -a test_rfid11_channels_are_set_before_every_inventory`

**C109** - O R200 real aceita a lista de canais e continua lendo tags (RFID-11, RFID-12)
Proof: walk - ligar a partida pelo interruptor com uma tag na antena: o log mostra rfid: channels set, não mostra rfid: invalid command, e a tag aparece na página

---

## Handoff

**Settled mid-build:** máximo de 2 passageiros: "o limite é de 2 capacetes pois querermos registrar no maximo 2 passageiros por vez na tirolesa" (RFID-08); com mais de 2 tags na janela: "isso mantenha as 2 primeiras" (RFID-08, C77); Dockerfile e docker-compose.yml da raiz: "pode apagar" (apagados em commit próprio)
**Contrato de produção (2026-12-18):** usuário: "Ajuste conforme essas informações aqui da API que sao de produção"; `tags` sai do corpo (RFID-04, C15, C16)
**Dispatched:** B1 (T1–T6), HEAD addb3e4, returned; B2 (T7–T12), HEAD 96479b1, returned; B3 (T13–T19), HEAD e808b30, returned; B4 (T20–T26), HEAD 652b7c4, returned; B5 (T27–T33), HEAD 8312763, returned; Verifier, HEAD dd104c5, returned; B6 (T34–T42), HEAD 2e36d58, returned; B7 (T43–T48), HEAD 695fb72, returned; Verifier 2, HEAD f52c756, returned
**Walk:** não feito - não há placas neste ambiente. As 16 verificações `Proof: walk` ficam para a bancada; a linha `Walked` só entra depois que forem executadas.

---

## Phase Execution Map

```
Phase 1 → Phase 2 → Phase 3 → Phase 4 → Phase 5 → Phase 6 → Phase 7 → Phase 8 → Phase 9 → Phase 10 → Phase 11 → Phase 12

Phase 1:  T1 → T2 → T3
Phase 2:  T4 → T5 → T6
Phase 3:  T7 → T8 → T9 → T10 → T11 → T12
Phase 4:  T13 → T14 → T15 → T16
Phase 5:  T17 → T18 → T19
Phase 6:  T20 → T21 → T22 → T23 → T24 → T25 → T26
Phase 7:  T27 → T28 → T29 → T30 → T31 → T32
Phase 8:  T33
Phase 9:  T34 → T35 → T36 → T37
Phase 10: T38 → T39 → T40 → T41 → T42
Phase 11: T43 → T44 → T45 → T46 → T47 → T48
Phase 12: T49 → T50
```

Batches (≈7 tarefas, fases inteiras): **B1** = Fases 1–2 (T1–T6), **B2** = Fase 3 (T7–T12), **B3** = Fases 4–5 (T13–T19), **B4** = Fase 6 (T20–T26), **B5** = Fases 7–8 (T27–T33), **B6** = Fases 9–10 (T34–T42), **B7** = Fase 11 (T43–T48). A Fase 12 (T49–T50) é executada sem sub-agente.
