# Instruções do projeto: viagens da tirolesa

## Onde documentar

- `README.md`: o que o usuário precisa para montar, configurar, operar e resolver problemas.
- `.github/copilot-instructions.md`: regras de negócio e padrões de código.
- `.github/AGENTS.md`: fluxo de trabalho, conferências e instalação.
- `.specs/features/tirolesa-trips/`: especificação, design e tarefas. Em conflito, a spec vale.
- `.specs/features/portal-ui/`: o portal (telas, login e API). Nesses assuntos, ela vale sobre a anterior.

## Projeto

Duas placas ESP32 ligadas por LoRa registram cada lançamento da tirolesa (AD-001):

- `firmware/departure-ta7670e/`: LilyGO T-A7670E usada pelo Wi-Fi, com o modem celular sem alimentação.
- `firmware/arrival-devkit/`: ESP32 DevKit.
- `portal-ui/`: a interface do portal, igual nas duas placas (AD-002).

Stack: C++11, Arduino-ESP32, PlatformIO, Unity, ArduinoJson. Interface: Preact, esbuild, Vitest e Playwright.

## Regras de negócio

- A contagem nunca depende de rede. A viagem é gravada na fila antes de qualquer envio.
- Um corte do feixe só conta se durar pelo menos `BEAM_DEBOUNCE_MS`. Cortes dentro de `GROUP_WINDOW_MS` são o mesmo lançamento.
- Uma viagem aberta por vez. Sem chegada em `TRIP_TIMEOUT_MS`, ela é incompleta e não é enviada.
- `passengers` é o número de EPCs distintos lidos de 2000 ms antes a 2000 ms depois do corte.
- Sem hora conhecida, o campo sai `0000-00-00T00:00:00-03:00`.
- Cada rodada de envio começa pelo heartbeat. 2xx e 409 apagam a viagem; 400 e 422 movem para `deadletter`; o resto mantém na fila.
- A chegada não chama a API.
- O token `API_DEVICE_KEY` não aparece no log, no corpo nem no portal.

## Padrões de código

- Toda regra que muda o que acontece com uma viagem fica em `lib/core/`, sem Arduino, com teste.
- `src/` tem adaptadores finos e o `main.cpp`. Não coloque decisão sem teste neles.
- O portal em `lib/core/` só responde JSON; textos e telas ficam em `portal-ui/`. Depois de mudar a interface, `npm run build` e versione o `portal.html.gz` das duas placas.
- Arquivos comuns às duas placas são idênticos; altere os dois lados (`scripts/check-shared-copies.sh`).
- ISR com `IRAM_ATTR`, curta, sem log nem serial.
- Contas de tempo com `millis()` em aritmética sem sinal, corretas na volta do contador.
- Nada de bloquear a `tripTask` com rede (o `DEPART` sai em menos de 50 ms).
- Classes em PascalCase, funções e variáveis em camelCase, constantes em UPPER_SNAKE_CASE. Identificadores em inglês, textos em português.
- `config.h` fica fora do git; só o `config.example.h` é versionado.

## Testes

- Cubra debounce, estouro da fila, reconexão, armazenamento e o JSON enviado.
- Um nome de teste por comportamento; cada suíte usa o filtro `RUN` por argumento.
- Não apague, não pule e não enfraqueça um teste para fazê-lo passar.
