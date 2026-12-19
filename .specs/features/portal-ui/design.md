# Portal UI Design

**Spec**: `.specs/features/portal-ui/spec.md`
**Status**: Draft

---

## Architecture Overview

A interface é um projeto Preact em `portal-ui/`. A compilação gera um único arquivo, `portal.html.gz`, com HTML, CSS e JavaScript juntos. Ele é copiado para `src/` das duas placas, versionado e embutido no firmware. O portal em `lib/core/` deixa de montar HTML e passa a responder JSON em `/api/*`.

| Abordagem | Prós | Contras |
| --- | --- | --- |
| **A. Página única embutida no firmware (escolhida)** | Uma gravação só; página e API sempre da mesma versão; compilar o firmware não exige Node | O arquivo compactado fica no git |
| B. Arquivos no LittleFS | Troca a interface sem regravar o programa | Divide espaço com a fila de viagens, e o `storage formatted` apagaria o portal; duas gravações podem ficar em versões diferentes |
| C. HTML atual com CSS e atualização parcial | Menos código novo | Não usa componentes, que é o pedido |

```mermaid
sequenceDiagram
    participant N as Navegador
    participant S as portal_server (core 0)
    participant P as Portal (lib/core)
    N->>S: GET /
    S-->>N: portal.html.gz (sem dados da placa)
    N->>S: GET /api/status
    S->>P: handle(request, status)
    P-->>N: 401 {"device"}: tela de login
    N->>S: POST /api/login
    P-->>N: 200 + cookie session
    loop a cada 2 s, com a página visível
        N->>S: GET /api/status
        P-->>N: 200 JSON
    end
```

**Onde as regras rodam.** Login, acessos, faixas, gravação, ordem das listas e a comparação do `Falta reiniciar` ficam em `lib/core/`, com testes nativos. Textos, unidades e frases dos eventos ficam em módulos da interface, com testes no Vitest.

---

## Code Reuse Analysis

| Component | Location | How to Use |
| --- | --- | --- |
| `applyParams`, `applyWifi`, `loadConfig` | `lib/core/device_config.*` | Sem mudança: seguem decidindo as faixas e o campo recusado |
| `PortalStatus`, `Measurements` | `lib/core/portal.h`, `measurements.h` | Fonte do JSON de status |
| `PortalEffect` | `lib/core/portal.h` | Mantém `ConnectWifi` e `Reboot` |
| ArduinoJson 7 | já usado na partida | Passa a ser usado também na chegada |
| CSS, ilustração e textos | `.specs/features/portal-ui/prototype.html` | Base dos componentes; a faixa escura do protótipo sai |
| `scripts/check-shared-copies.sh` | raiz | Ganha os módulos novos e o `portal.html.gz` |

---

## Components

### PortalSessions
- **Purpose**: abre, confere e encerra acessos.
- **Location**: `lib/core/portal_sessions.*` (nas duas placas)
- **Interfaces**: `open(nowMs): string`, `valid(token, nowMs): bool` (renova o prazo), `close(token)`, `expire(nowMs)`
- **Rules**: um acesso só; um login novo substitui o anterior; 1800000 ms sem request encerra. O token tem 32 caracteres hexadecimais, de 16 bytes aleatórios que o adaptador fornece com `esp_fill_random`.

### Portal JSON
- **Purpose**: monta as respostas de status e de configuração.
- **Location**: `lib/core/portal_json.*` (nas duas placas)
- **Interfaces**: `statusJson(status, departure): string`, `configJson(saved, inUse, departure): string`
- **Rules**: senhas, `API_DEVICE_KEY` e `API_BASE_URL` nunca entram; a chegada não recebe os campos da partida.

### Portal
- **Purpose**: rotas e login.
- **Location**: `lib/core/portal.*`

| Rota | Sem acesso | Com acesso |
| --- | --- | --- |
| `GET /` | 200, página embutida | 200, página embutida |
| `POST /api/login` | 200 e cookie, ou 401 | igual |
| `POST /api/logout` | 401 | 200, encerra o acesso |
| `GET /api/status`, `GET /api/config` | 401 `{"device"}` | 200 |
| `POST /api/wifi`, `POST /api/params` | 401 | 200, 400 `{"field"}` ou 500 |
| `POST /api/reboot` | 401 | 200 e reinicia |
| outra | 404 | 404 |

Cookie: `session=<token>; Path=/; HttpOnly; SameSite=Strict`. O `SameSite=Strict` impede que outro site envie comandos usando o acesso aberto.

### portal_server
- **Purpose**: traduz HTTP para o `Portal` e entrega a página compactada.
- **Location**: `src/portal_server.*` (nas duas placas)
- **Embutir**: `board_build.embed_files = src/portal.html.gz`. Testado em 2026-12-19 numa cópia da chegada: compila, e os bytes estão no `firmware.bin`.

### portal-ui
- **Purpose**: a interface.
- **Location**: `portal-ui/`
- **Parts**: `src/api.js` (requests), `src/useStatus.js` (busca a cada 2 s), `src/format.js` e `src/events.js` (textos), `src/App.jsx` (abas e avisos), `src/screens/*.jsx`, `mock/server.mjs` (placa simulada para testes e fotos), `build.mjs` (gera e copia o arquivo).
- **Dependencies**: `preact`; para desenvolver, `esbuild`, `vitest`, `jsdom`, `@testing-library/preact` e `@playwright/test`, com versões fixadas no `package-lock.json`.

---

> **2026-12-19, bancada:** na T19 o aviso de placa sem resposta apareceu e o login caía. O adaptador passou do `WebServer` para o `esp_http_server`, como previsto em Risks. O `Portal` e o Wi-Fi ficam sob um mutex, porque o servidor tem a própria task.

---

## Data Models

```typescript
interface Status {
  device: string; departure: boolean
  network: string; ip: string; apName: string      // network vazio = sem conexão
  restartNeeded: boolean
  debounceMs: number                               // menor corte que conta, em uso
  cuts: { ms: number; counted: boolean }[]         // mais recente primeiro
  signal: { dbm: number; ageS: number } | null
  events: string[]                                 // mais recente primeiro
  // só na partida
  time?: string; queue?: number; tagged?: number; untagged?: number
  lastTripMs?: number | null; reader?: boolean
  tags?: { epc: string; ageS: number }[]
  absences?: { start: string; end: string; duration: string; reason: string; open: boolean }[]
}
interface Config {
  restartNeeded: boolean
  values: Record<string, string>                   // nomes dos campos de device_config.h, sem senhas
}
```

---

## Error Handling Strategy

| Error Scenario | Handling | User Impact |
| --- | --- | --- |
| Busca falha ou passa de 4 s | três seguidas ligam o aviso; a próxima certa desliga | vê os últimos dados e o aviso |
| 401 com o portal aberto | a interface descarta os dados | volta ao login |
| 400 ao salvar | o campo de `field` é marcado | corrige sem digitar tudo de novo |
| 500 ao salvar | nada é gravado | `Falha ao gravar. Nada foi salvo` |
| Salvamento sem resposta | não repete sozinho | `A placa não respondeu. Confira se o ajuste foi salvo` |
| Celular perde a rede ao trocar o Wi-Fi | a busca continua tentando | aviso até reconectar |

---

## Risks & Concerns

| Concern | Location (file:line) | Impact | Mitigation |
| --- | --- | --- | --- |
| O `WebServer` atende uma conexão por vez e espera até 5 s por uma que não envia nada; navegadores abrem conexões assim | `WebServer.cpp:317` do framework | A atualização pode atrasar | O aviso só aparece após três falhas; a T19 mede na placa real durante 10 min. Se atrasar, troca-se só o adaptador por `esp_http_server` |
| `handleRequest` monta o status inteiro até para login errado | `portal_server.cpp:87` | Trabalho inútil a cada request | A T19 chama `fillStatus` só com acesso ativo |
| A suíte do portal confere HTML e login Basic, que deixam de existir | `test/test_portal/test_main.cpp` | Os testes atuais não servem como estão | A T20 reescreve cada um para o JSON, sem perder regra, e mantém os nomes citados nas provas de `tirolesa-trips` |
| `portal.html.gz` pode ficar diferente do código-fonte | `portal-ui/` | A placa mostra uma versão antiga | `scripts/check-portal-page.sh` compila e compara o conteúdo, no CI |
| Os cookies valem por endereço, e as duas placas usam `192.168.4.1` | navegador | Trocar de placa pede novo login | Comportamento correto: a outra placa não conhece o acesso |

---

## Tech Decisions

| Decision | Choice | Rationale |
| --- | --- | --- |
| Arquivo compactado no git | sim, uma cópia por placa | Quem só compila o firmware não precisa de Node |
| TypeScript | não | Projeto pequeno; o contrato é provado dos dois lados |
| Biblioteca visual | nenhuma | CSS próprio de cerca de 10 KB, já pronto no protótipo |
| Validação na interface | só a da placa | Uma regra só, no firmware |

A origem única da interface vira a AD-002 em `.specs/STATE.md`.
