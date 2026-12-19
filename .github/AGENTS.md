# Fluxo de trabalho

Leia antes `.github/copilot-instructions.md`.

## Mudança de comportamento

1. Atualize a spec em `.specs/features/tirolesa-trips/` (ou `portal-ui/`, para o portal) quando o critério mudar.
2. Escreva o teste a partir do critério, depois o código em `lib/core/`.
3. Copie para a outra placa o que for comum às duas.
4. Rode as conferências.
5. Um commit por tarefa, em Conventional Commits.

## Conferências

```bash
pio run -d firmware/departure-ta7670e -e t-a7670e
pio run -d firmware/arrival-devkit -e esp32dev
pio test -d firmware/departure-ta7670e -e native
pio test -d firmware/arrival-devkit -e native
bash scripts/check-shared-copies.sh
bash scripts/check-arrival-no-api.sh
```

Quando a mudança toca `portal-ui/` (depois de `npm ci` nela):

```bash
cd portal-ui && npm run build && npx vitest run && npx playwright test && cd ..
bash scripts/check-portal-page.sh
```

Antes de compilar num clone novo, copie o `config.example.h` de cada placa para `config.h`. O CI (`.github/workflows/ci-test.yml`) faz o mesmo.

Um teste isolado: `pio test -d firmware/<placa> -e native -f test_<módulo> -a <nome_do_teste>`.

## O que os testes não cobrem

Os adaptadores de `src/` e o `main.cpp` só são compilados. Uma mudança neles precisa de conferência na bancada: a lista está no `README.md`. Não declare comportamento de hardware sem tê-lo visto.

## Instalação

1. Troque as senhas padrão do portal e da rede própria no `config.h`.
2. Preencha na partida `API_BASE_URL`, `API_DEVICE_KEY` e `API_ROOT_CA`.
3. Use o mesmo `NETWORK_ID` nas duas placas.
4. Grave, instale e configure o Wi-Fi do local pelo portal.
5. Faça uma viagem de teste e confira o registro na API.
