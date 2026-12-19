# Portal UI Tasks

## Execution Protocol (MANDATORY -- do not skip)

Implement these tasks with the `tlc-spec-driven` skill: **activate it by name and follow its Execute flow and Critical Rules.** Do not search for skill files by filesystem path. The skill is the source of truth for the full flow (per-task cycle, sub-agent delegation, the walk, check_proofs, the Verifier and the screens sub-agent).

**If the skill cannot be activated, STOP and tell the user - do not proceed without it.**

---

**Design**: `.specs/features/portal-ui/design.md`
**Status**: Approved
**Approved**: 2026-12-19 - user: "limite o numero de sessoes para apenas 1 por vez depois disso pode executar a implementacao"
**Mutations**: 3
**Build**: `pio run -d firmware/departure-ta7670e -e t-a7670e; pio run -d firmware/arrival-devkit -e esp32dev; pio test -d firmware/departure-ta7670e -e native; pio test -d firmware/arrival-devkit -e native; cd portal-ui && npx vitest run; cd portal-ui && npx playwright test; bash scripts/check-shared-copies.sh; bash scripts/check-arrival-no-api.sh; bash scripts/check-portal-page.sh`

---

## Test Coverage Matrix

> Generated from codebase, project guidelines, and spec - confirm before Execute. Guidelines found: `.github/copilot-instructions.md` (regras em `lib/core/` com teste, `src/` fino, um nome de teste por comportamento, nenhum teste enfraquecido), `.github/workflows/ci-test.yml`.

| Code Layer | Required Test Type | Coverage Expectation | Location Pattern | Run Command |
| --- | --- | --- | --- | --- |
| Core (`lib/core/*`) | unit | Todos os ramos; 1:1 com os critérios da spec; todo edge case listado | `firmware/*/test/test_<module>/test_main.cpp` | `pio test -d firmware/<board> -e native` |
| Interface (`portal-ui/src/*`) | unit | Todos os ramos; 1:1 com os critérios da spec; estados vazio, carregando e erro | `portal-ui/src/**/*.test.jsx` | `cd portal-ui && npx vitest run` |
| Página final no navegador | e2e | Larguras de 320, 360, 390, 720, 899, 900 e 1280 px; teclado; rede | `portal-ui/e2e/*.spec.js` | `cd portal-ui && npx playwright test` |
| Adaptadores (`src/*`) | none | build gate + bancada | `firmware/*/src/` | `pio run -d firmware/<board>` |
| Config / CI / scripts / docs | none | build gate | - | build gate |

## Gate Check Commands

> Generated from codebase - confirm before Execute.

| Gate Level | When to Use | Command |
| --- | --- | --- |
| Quick | Tasks de core ou de interface | core: `pio test -d firmware/departure-ta7670e -e native; pio test -d firmware/arrival-devkit -e native; bash scripts/check-shared-copies.sh`; interface: `cd portal-ui && npx vitest run` |
| Full | Página final | `cd portal-ui && npx vitest run; cd portal-ui && npx playwright test` |
| Build | Adaptadores, CI, docs e fim de fase | a linha `**Build**` acima, sem `check-portal-page.sh` antes da T21 |

---

## Execution Plan

### Phase 1: Dados da placa em JSON

```
T1 → T2 → T3 → T4
```

### Phase 2: Contrato e base da interface

```
T5 → T6 → T7
```

### Phase 3: Estrutura da interface

```
T8 → T9 → T10 → T11
```

### Phase 4: Telas de consulta

```
T12 → T13 → T14
```

### Phase 5: Telas de ajuste e página final

```
T15 → T16 → T17 → T18
```

### Phase 6: Na placa

```
T19 → T20 → T21 → T22
```

---

## Task Breakdown

### Phase 1 - Dados da placa em JSON

### T1: Acessos do portal

**What**: Classe `PortalSessions`: abrir, conferir, encerrar e expirar acessos
**Where**: `firmware/departure-ta7670e/lib/core/portal_sessions.cpp`, com a cópia na chegada
**Depends on**: None
**Reuses**: `lib/core/boot_hold.*` como modelo de classe com tempo simulado
**Requirement**: UI-05, UI-06, UI-07

**Done when**:

- [x] Um login novo encerra o acesso anterior
- [x] 1799999 ms sem request mantém o acesso; 1800000 ms encerra, inclusive na volta do contador de `millis()`
- [x] `scripts/check-shared-copies.sh` compara o módulo
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): keep portal sessions in memory`

---

### T2: JSON de status

**What**: Função `statusJson` com os dados da página
**Where**: `firmware/departure-ta7670e/lib/core/portal_json.cpp`, com a cópia na chegada
**Depends on**: T1
**Reuses**: `PortalStatus`, `Measurements`; ArduinoJson 7, que entra no `platformio.ini` da chegada
**Requirement**: UI-09, UI-10, UI-12, UI-20, UI-36, UI-46

**Done when**:

- [x] Eventos, cortes, tags e ausências vêm do mais recente para o mais antigo
- [x] A ausência aberta traz `open: true`
- [x] A chegada não recebe nenhum campo da partida
- [x] Textos com aspas, `<` e `\` voltam iguais ao ler o JSON
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): report portal status as json`

---

### T3: Aviso de reinício

**What**: Função `restartNeeded(saved, inUse, departure)`
**Where**: `firmware/departure-ta7670e/lib/core/device_config.cpp`, com a cópia na chegada
**Depends on**: T2
**Reuses**: `DeviceConfig`
**Requirement**: UI-27

**Done when**:

- [x] Cada campo diferente liga o aviso; SSID e senha do Wi-Fi não ligam
- [x] Na chegada, os campos do leitor são ignorados
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): tell when saved settings need a restart`

---

### T4: JSON de configuração

**What**: Função `configJson` com os valores gravados
**Where**: `firmware/departure-ta7670e/lib/core/portal_json.cpp`, com a cópia na chegada
**Depends on**: T3
**Reuses**: `loadConfig`
**Requirement**: UI-22, UI-23, UI-34

**Done when**:

- [x] Traz os valores gravados, não os em uso
- [x] Nenhuma senha, `API_DEVICE_KEY` ou `API_BASE_URL` aparece
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): report portal settings as json`

---

### Phase 2 - Contrato e base da interface

### T5: Rotas `/api`

**What**: Rotas com login por cookie no `Portal`, ao lado das páginas atuais
**Where**: `firmware/departure-ta7670e/lib/core/portal.cpp`, com a cópia na chegada
**Depends on**: T4
**Reuses**: `applyParams`, `applyWifi`, `PortalEffect`
**Requirement**: UI-02, UI-03, UI-04, UI-05, UI-24, UI-25, UI-29, UI-34

**Done when**:

- [x] Toda rota da tabela do design responde com e sem acesso
- [x] O 401 traz só o nome da placa
- [x] As páginas atuais e os testes delas continuam passando
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(core): serve the portal api with a login session`

---

### T6: Projeto da interface

**What**: Projeto `portal-ui` com Vitest, Playwright e a placa simulada
**Where**: `portal-ui/mock/server.mjs`, com `package.json` e as configurações dos testes
**Depends on**: T5
**Reuses**: Dados de exemplo do `prototype.html`
**Requirement**: UI-39

**Done when**:

- [x] `npm ci` instala com versões fixadas
- [x] A placa simulada responde o contrato do design, nos estados: sem internet, fora do ar, erro ao gravar e chegada
- [x] Um teste confere as respostas da simulação contra o contrato
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `build(portal): add the preact project and a simulated board`

---

### T7: Requests à placa

**What**: Módulo `api.js`
**Where**: `portal-ui/src/api.js`
**Depends on**: T6
**Reuses**: Contrato do design
**Requirement**: UI-08, UI-24, UI-25, UI-26

**Done when**:

- [x] Cada resposta vira um resultado nomeado: certo, sem acesso, campo recusado, falha ao gravar e sem resposta
- [x] Um request sem resposta termina em 4 s
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): call the board api`

---

### Phase 3 - Estrutura da interface

### T8: Atualização automática

**What**: Hook `useStatus`
**Where**: `portal-ui/src/useStatus.js`
**Depends on**: T7
**Reuses**: `api.js`
**Requirement**: UI-08, UI-15, UI-16, UI-17, UI-18

**Done when**:

- [x] Busca a cada 2000 ms com a página visível e para em segundo plano
- [x] O aviso liga na terceira falha seguida e desliga na primeira resposta
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): refresh the status every 2 seconds`

---

### T9: Textos das medições

**What**: Módulo `format.js`
**Where**: `portal-ui/src/format.js`
**Depends on**: T8
**Reuses**: Textos de CAL e HB em `tirolesa-trips`
**Requirement**: UI-13, UI-20, UI-36

**Done when**:

- [x] `31,4 s`, `há 3 s`, `sem medição`, `sem hora` e `em andamento` saem iguais aos de hoje
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): format measurements and times`

---

### T10: Frases dos eventos

**What**: Módulo `events.js`
**Where**: `portal-ui/src/events.js`
**Depends on**: T9
**Reuses**: Tabela de mensagens do `README.md`
**Requirement**: UI-37

**Done when**:

- [x] Toda mensagem de log do firmware tem frase; um teste as extrai de `firmware/*/`
- [x] Uma mensagem desconhecida aparece só no original
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): explain log events in portuguese`

---

### T11: Abas e avisos

**What**: Componente `App` com abas, estilos, temas e ilustração
**Where**: `portal-ui/src/App.jsx`, com `styles.css` e `Scene.jsx`
**Depends on**: T10
**Reuses**: CSS e SVG do `prototype.html`
**Requirement**: UI-08, UI-14, UI-17, UI-18, UI-43, UI-44, UI-45, UI-47

**Done when**:

- [x] As quatro abas trocam de tela
- [x] `Carregando` aparece até a primeira resposta
- [x] O aviso segue `captures/phone-inicio-placa-fora.png`
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): add the app shell with tabs`

---

### Phase 4 - Telas de consulta

### T12: Entrar e sair

**What**: Componente `Login` e o botão Sair
**Where**: `portal-ui/src/screens/Login.jsx`
**Depends on**: T11
**Reuses**: `api.js`, `Scene.jsx`
**Requirement**: UI-01, UI-02, UI-03, UI-05

**Done when**:

- [x] Segue `captures/phone-entrar.png` e `captures/desktop-entrar.png`
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): add the login screen`

---

### T13: Início

**What**: Componente `Home`
**Where**: `portal-ui/src/screens/Home.jsx`
**Depends on**: T12
**Reuses**: `format.js`, `Scene.jsx`
**Requirement**: UI-09, UI-10, UI-11, UI-12, UI-13, UI-14

**Done when**:

- [x] Segue as seis fotos `captures/*-inicio*.png`
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): add the home screen`

---

### T14: Medições

**What**: Componente `Measures`
**Where**: `portal-ui/src/screens/Measures.jsx`
**Depends on**: T13
**Reuses**: `format.js`
**Requirement**: UI-19, UI-20

**Done when**:

- [x] Segue `captures/phone-medicoes.png`, `captures/phone-medicoes-dark.png` e `captures/desktop-medicoes.png`
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): add the measurements screen`

---

### Phase 5 - Telas de ajuste e página final

### T15: Configurações

**What**: Componente `Settings` com os dois formulários
**Where**: `portal-ui/src/screens/Settings.jsx`
**Depends on**: T14
**Reuses**: `api.js`
**Requirement**: UI-22, UI-23, UI-24, UI-25, UI-26, UI-27, UI-31, UI-32, UI-33

**Done when**:

- [x] Segue `captures/phone-configuracoes.png`, `captures/desktop-configuracoes.png` e `captures/phone-configuracoes-erro.png`
- [x] A atualização automática não altera um campo em edição
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): add the settings screen`

---

### T16: Reiniciar

**What**: Componente `Restart` com a confirmação
**Where**: `portal-ui/src/screens/Restart.jsx`
**Depends on**: T15
**Reuses**: `Settings.jsx`
**Requirement**: UI-28, UI-29, UI-30

**Done when**:

- [x] Segue `captures/phone-reiniciar.png`
- [x] Depois de confirmar, a tela de login aparece quando a placa volta a responder
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): confirm before restarting the board`

---

### T17: Histórico

**What**: Componente `History`
**Where**: `portal-ui/src/screens/History.jsx`
**Depends on**: T16
**Reuses**: `format.js`, `events.js`
**Requirement**: UI-35, UI-36, UI-37, UI-38

**Done when**:

- [x] Segue `captures/phone-historico.png` e `captures/desktop-historico.png`
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `feat(portal): add the history screen`

---

### T18: Página final

**What**: Script que gera `portal.html.gz` e o copia para as duas placas
**Where**: `portal-ui/build.mjs`
**Depends on**: T17
**Reuses**: esbuild
**Requirement**: UI-39, UI-40, UI-42, UI-43, UI-44, UI-45

**Done when**:

- [x] O arquivo tem no máximo 40960 bytes
- [x] No navegador, todas as telas passam de 320 a 1280 px sem rolagem lateral nem texto cortado
- [x] Nenhum request sai para outro endereço
- [x] Gate `full` passa, sem nenhum teste removido

**Tests**: unit, e2e
**Gate**: full
**Commit**: `build(portal): bundle the interface into one page`

---

### Phase 6 - Na placa

### T19: Servir a página

**What**: Adaptador com a página embutida e o cookie
**Where**: `firmware/departure-ta7670e/src/portal_server.cpp`, com a cópia na chegada e `embed_files` nos dois `platformio.ini`
**Depends on**: T18
**Reuses**: `handleRequest` atual
**Requirement**: UI-01, UI-21, UI-34, UI-41

**Done when**:

- [x] Os dois firmwares cabem em 1310720 bytes
- [x] `fillStatus` só roda com acesso ativo
- [x] Na placa da partida, 10 min com a aba Medições aberta: nenhum reinício, e o aviso de placa sem resposta não aparece (2026-12-19, ESP32 DevKit, observação do usuário: "passou o teste")
- [x] Gate `build` passa, sem nenhum teste removido

**Tests**: none
**Gate**: build
**Commit**: `feat(portal): serve the new interface from the board`

---

### T20: Retirar o HTML antigo

**What**: Remoção das páginas e do login Basic do `Portal`
**Where**: `firmware/departure-ta7670e/lib/core/portal.cpp`, com a cópia na chegada
**Depends on**: T19
**Reuses**: Suíte `test_portal`
**Requirement**: UI-04, UI-34, UI-48

**Done when**:

- [x] Cada regra testada no HTML continua testada no JSON ou no Vitest, com a correspondência escrita no commit
- [x] Os nomes de teste citados em `tirolesa-trips/tasks.md` continuam existindo
- [x] Gate `quick` passa, sem nenhum teste removido

**Tests**: unit
**Gate**: quick
**Commit**: `refactor(core): drop the html pages from the portal`

---

### T21: Conferência no CI

**What**: Script que compara a página embutida com o código-fonte, e os testes da interface no CI
**Where**: `scripts/check-portal-page.sh`, com o job em `.github/workflows/`
**Depends on**: T20
**Reuses**: `check-shared-copies.sh`
**Requirement**: UI-39, UI-40

**Done when**:

- [x] O script falha quando `portal-ui/src` muda sem gerar a página
- [x] Gate `build` passa, sem nenhum teste removido

**Tests**: none
**Gate**: build
**Commit**: `ci: test the portal interface and its embedded page`

---

### T22: Documentação

**What**: README, instruções do projeto e referência na spec de `tirolesa-trips`
**Where**: `README.md`
**Depends on**: T21
**Reuses**: Seção `Portal de configuração`
**Requirement**: UI-27, UI-37

**Done when**:

- [x] O README explica abas, login, reinício e como alterar a interface
- [x] CFG-02, CFG-03, CFG-06 e as medições de `tirolesa-trips` apontam para esta spec
- [x] Gate `build` passa, sem nenhum teste removido

**Tests**: none
**Gate**: build
**Commit**: `docs: describe the new portal`

---

## Checks

**C1** - Sem acesso, a placa abre a tela de login (UI-01)
Proof: browser captures/phone-entrar.running.png
Proof: browser captures/desktop-entrar.running.png

**C2** - Usuário e senha em uso abrem a aba Início (UI-02)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui02_login_opens_a_session`
Proof: `cd portal-ui && npx vitest run src/screens/Login.test.jsx -t "ui02 a valid login opens Início"`

**C3** - Senha errada mantém o login e mostra `Usuário ou senha incorretos` (UI-03)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui03_wrong_login_is_401_without_session`
Proof: `cd portal-ui && npx vitest run src/screens/Login.test.jsx -t "ui03 a wrong login shows the message"`

**C4** - Sem acesso, toda rota de dados ou salvamento responde 401 só com o nome da placa (UI-04)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui04_api_without_session_returns_only_the_device_name`

**C5** - Sair encerra aquele acesso e mostra o login (UI-05)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui05_logout_ends_only_that_session`
Proof: `cd portal-ui && npx vitest run src/App.test.jsx -t "ui05 Sair shows the login"`

**C6** - Um acesso vale com 1799999 ms sem request e termina com 1800000 ms (UI-06)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal_sessions -a test_ui06_session_ends_after_30_min_idle`

**C7** - Um login novo encerra o acesso anterior (UI-07)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal_sessions -a test_ui07_new_login_ends_the_previous_session`

**C8** - Um 401 com o portal aberto mostra o login (UI-08)
Proof: `cd portal-ui && npx vitest run src/App.test.jsx -t "ui08 a 401 shows the login"`

**C9** - A aba Início da partida segue as fotos (UI-09)
Proof: browser captures/phone-inicio.running.png
Proof: browser captures/desktop-inicio.running.png

**C10** - A aba Início da chegada segue a foto, sem dados da partida (UI-10)
Proof: browser captures/phone-inicio-chegada.running.png
Proof: `pio test -d firmware/arrival-devkit -e native -f test_portal_json -a test_ui10_arrival_status_has_no_departure_fields`

**C11** - Sem rede do local aparecem `Sem conexão`, a rede própria e `192.168.4.1` (UI-11)
Proof: browser captures/phone-inicio-sem-internet.running.png
Proof: `cd portal-ui && npx vitest run src/screens/Home.test.jsx -t "ui11 without network shows the board own network"`

**C12** - Com ausência aberta aparece `Sem contato com a API`, o início e o motivo; encerrada, não (UI-12)
Proof: `cd portal-ui && npx vitest run src/screens/Home.test.jsx -t "ui12 an open absence shows the API notice"`

**C13** - Com a fila em 0 aparece `tudo enviado`; com 3, não (UI-13)
Proof: `cd portal-ui && npx vitest run src/screens/Home.test.jsx -t "ui13 an empty queue reads tudo enviado"`

**C14** - O tema escuro do aparelho usa as cores da foto (UI-14)
Proof: browser captures/phone-inicio-dark.running.png

**C15** - Com a página visível há uma busca a cada 2000 ms, e a tela muda sem recarregar (UI-15)
Proof: `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui15 polls every 2000 ms while visible"`

**C16** - Em segundo plano não há busca (UI-16)
Proof: `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui16 does not poll while hidden"`

**C17** - Duas falhas não mostram o aviso; a terceira mostra e mantém os dados (UI-17)
Proof: browser captures/phone-inicio-placa-fora.running.png
Proof: `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui17 the third failure in a row raises the notice"`

**C18** - A primeira resposta depois das falhas retira o aviso (UI-18)
Proof: `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui18 one answer clears the notice"`

**C19** - A aba Medições segue as fotos (UI-19)
Proof: browser captures/phone-medicoes.running.png
Proof: browser captures/phone-medicoes-dark.running.png
Proof: browser captures/desktop-medicoes.running.png

**C20** - Os textos de CAL-01 a CAL-06 aparecem iguais (UI-20)
Proof: `cd portal-ui && npx vitest run src/screens/Measures.test.jsx -t "ui20 keeps the CAL texts"`

**C21** - O uso do portal não atrasa o feixe nem o LoRa (UI-21)
Proof: walk - na bancada, com a aba Medições aberta, cortar o feixe 20 vezes: o serial mostra 20 `beam`, cada `lora tx DEPART` a menos de 50 ms do seu corte

**C22** - A aba Configurações segue as fotos, com os valores gravados (UI-22)
Proof: browser captures/phone-configuracoes.running.png
Proof: browser captures/desktop-configuracoes.running.png
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal_json -a test_ui22_config_shows_the_saved_values`

**C23** - Na chegada não existe o grupo `Leitor de capacetes` (UI-23)
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui23 the arrival has no reader group"`

**C24** - Um valor recusado marca o campo, mantém o digitado e nada é gravado (UI-24)
Proof: browser captures/phone-configuracoes-erro.running.png
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui24_rejected_field_is_named_and_nothing_is_saved`
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui24 a rejected field is marked and keeps the text"`

**C25** - Falha ao gravar mostra `Falha ao gravar. Nada foi salvo` (UI-25)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui25_store_failure_is_500`
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui25 a store failure shows the message"`

**C26** - Salvamento sem resposta mostra `A placa não respondeu. Confira se o ajuste foi salvo` (UI-26)
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui26 no answer shows the message"`

**C27** - `Falta reiniciar` aparece com ajuste gravado diferente do em uso, menos o Wi-Fi do local (UI-27)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_ui27_restart_needed_for_every_field_but_wifi`
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui27 shows Falta reiniciar from the board answer"`

**C28** - Reiniciar pede confirmação (UI-28)
Proof: browser captures/phone-reiniciar.running.png

**C29** - Confirmar reinicia a placa, e o login aparece quando ela volta (UI-29)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui29_reboot_route_restarts`
Proof: `cd portal-ui && npx vitest run src/screens/Restart.test.jsx -t "ui29 shows the login once the board answers again"`

**C30** - Cancelar fecha a confirmação sem nenhum request (UI-30)
Proof: `cd portal-ui && npx vitest run src/screens/Restart.test.jsx -t "ui30 cancel sends nothing"`

**C31** - Salvar a rede mostra `Rede salva. Conectando` (UI-31)
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui31 saving the network shows the message"`

**C32** - Um campo em edição não muda com a atualização automática (UI-32)
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui32 polling keeps what is being typed"`

**C33** - Mostrar revela a senha digitada e o botão vira `Ocultar` (UI-33)
Proof: `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui33 Mostrar reveals the typed password"`

**C34** - Nenhuma resposta da placa contém senha gravada, `API_DEVICE_KEY` ou `API_BASE_URL` (UI-34)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui34_no_answer_has_passwords_or_api_settings`

**C35** - A aba Histórico segue as fotos (UI-35)
Proof: browser captures/phone-historico.running.png
Proof: browser captures/desktop-historico.running.png

**C36** - Ausências da mais recente para a mais antiga, com `em andamento`, `sem hora` e `Nenhuma ausência registrada` (UI-36)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal_json -a test_ui36_absences_newest_first_with_open_flag`
Proof: `cd portal-ui && npx vitest run src/screens/History.test.jsx -t "ui36 keeps the HB texts"`

**C37** - Evento conhecido tem frase e mensagem original; desconhecido, só a original (UI-37)
Proof: `cd portal-ui && npx vitest run src/events.test.js -t "ui37 every firmware message has a phrase"`

**C38** - Na chegada o Histórico mostra só os eventos (UI-38)
Proof: `cd portal-ui && npx vitest run src/screens/History.test.jsx -t "ui38 the arrival shows only events"`

**C39** - Nenhum request sai para outro endereço (UI-39)
Proof: `cd portal-ui && npx playwright test -g "ui39 loads everything from the board"`

**C40** - A página compactada tem no máximo 40960 bytes (UI-40)
Proof: `cd portal-ui && npx vitest run build.test.js -t "ui40 the page fits in 40960 bytes"`

**C41** - Os dois firmwares cabem em 1310720 bytes (UI-41)
Proof: `pio run -d firmware/departure-ta7670e -e t-a7670e`
Proof: `pio run -d firmware/arrival-devkit -e esp32dev`

**C42** - De 320 a 1280 px nenhuma tela rola para o lado nem corta texto (UI-42)
Proof: `cd portal-ui && npx playwright test -g "ui42 no screen overflows from 320 to 1280 px"`

**C43** - Com 899 px as abas ficam embaixo; com 900 px, na lateral (UI-43)
Proof: `cd portal-ui && npx playwright test -g "ui43 tabs move to the side at 900 px"`

**C44** - Com menos movimento pedido, a ilustração não anima (UI-44)
Proof: `cd portal-ui && npx playwright test -g "ui44 reduced motion stops the drawing"`

**C45** - O teclado alcança e aciona todos os controles, com foco visível (UI-45)
Proof: `cd portal-ui && npx playwright test -g "ui45 every control works from the keyboard"`

**C46** - Texto da placa com `<`, `>`, `&` e aspas aparece como texto (UI-46)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal_json -a test_ui46_special_characters_survive_the_json`
Proof: `cd portal-ui && npx vitest run src/screens/History.test.jsx -t "ui46 board text is never markup"`

**C47** - Até a primeira resposta aparece `Carregando` (UI-47)
Proof: `cd portal-ui && npx vitest run src/App.test.jsx -t "ui47 shows Carregando before the first answer"`

**C48** - Um endereço desconhecido responde 404 (UI-48)
Proof: `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui48_unknown_path_is_404`

---

## Handoff

**Settled mid-build:** a partida passa a ser um ESP32 DevKit (AD-003): "vamos considerar deifeito na placa ... não iremos mais utilizar a lilygo". Na LilyGO, com o `WebServer`, o aviso apareceu e o login caía; o teste que passou foi no DevKit, com o `esp_http_server`
**Dispatched:** B1 (T1–T7), HEAD 690522f, returned; B2 (T8–T14), HEAD 114e6d3, returned; B3 (T15–T22), HEAD 40fe6f5, returned; Verifier e telas rodada 1, HEAD fef0fb8
**Walk (simulada):** 2026-12-19, sem placa. Rodar `cd portal-ui && node build.mjs --dist-only && node mock/server.mjs [--arrival] [--offline]`; login `admin` / `senha-exemplo`; `POST /__mock` troca o estado (`down` para placa sem resposta). Entrar: tela inicial. Início: após o login (`--arrival` chegada, `--offline` sem internet e ausência aberta). Medições, Configurações e Histórico: abas. Erro: salvar Menor corte = 900. Reiniciar: salvar 80 e tocar em Reiniciar no aviso. Fotos em `captures/*.running.png` (17). Na bancada: pendente C21 (20 cortes com a fotocélula); o item de 10 min da T19 passou.

---

## Phase Execution Map

```
Phase 1 → Phase 2 → Phase 3 → Phase 4 → Phase 5 → Phase 6
```

Lotes: fases 1 e 2 (T1 a T7), fases 3 e 4 (T8 a T14), fases 5 e 6 (T15 a T22).
