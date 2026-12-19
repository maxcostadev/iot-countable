# Project State

## Decisions

### AD-001: Firmwares em pastas PlatformIO independentes com core testável
- **status**: active
- **date**: 2026-11-05
- **decision**: Cada placa tem o próprio projeto em `firmware/<nome>/`. As regras ficam em `lib/core/`, sem dependência do Arduino, e são testadas com `pio test -e native`; `src/` só contém os adaptadores de hardware. O protocolo LoRa é copiado entre as pastas, e o CI verifica se as cópias são idênticas.
- **rationale**: O usuário pediu as firmwares separadas "para não misturar nada" e confirmou a cópia do header LoRa com o mesmo teste em cada pasta.

### AD-002: Interface do portal com origem única, embutida no firmware
- **status**: active
- **date**: 2026-12-19
- **decision**: A interface do portal é um projeto Preact em `portal-ui/`. A compilação gera `portal.html.gz`, copiado para `src/` das duas placas, versionado e embutido no firmware. O portal em `lib/core/` só responde JSON.
- **rationale**: O celular fica sem internet na rede da placa, então tudo sai dela. Versionar o arquivo gerado dispensa o Node para compilar o firmware. O custo é um arquivo gerado no git, conferido por `scripts/check-portal-page.sh`. A cópia por placa segue a AD-001.

### AD-003: A partida usa um ESP32 DevKit no lugar da LilyGO T-A7670E
- **status**: superseded by AD-004
- **date**: 2026-12-19
- **decision**: A placa da partida passa a ser um ESP32 DevKit (ESP32-WROOM-32), igual ao da chegada. O firmware continua em `firmware/departure-ta7670e/`, com o mesmo ambiente `t-a7670e` (perfil `esp32dev`) e os mesmos pinos, e serve também à LilyGO quando ela for consertada.
- **rationale**: Usuário: "vamos considerar deifeito na placa ... não iremos mais utilizar a lilygo, vamos guardar essa firmware da lilygo pra depois eu tentar consertar ela". A LilyGO ficou presa em modo de gravação (GPIO 0 baixo) mesmo sem nada ligado; o defeito não foi confirmado com multímetro.

### AD-004: A partida volta a ser a LilyGO T-A7670E
- **status**: active
- **date**: 2026-12-19
- **decision**: A partida usa a LilyGO T-A7670E, como antes. O ESP32 DevKit que rodou o firmware da partida fica de reserva.
- **rationale**: Usuário: "beleza voltando a utilizar a lilygo". A falha de boot sumiu sem causa identificada; se voltar, o DevKit assume sem mudar o firmware.

## Handoff

Pausa em 2026-12-19, branch `portal-ui`, no meio do teste de bancada da partida (LilyGO, AD-004).

- **Feature**: portal-ui (T1-T22 feitas) e a bancada de tirolesa-trips
- **Testado na LilyGO**:
  - [x] firmware com o portal novo: 10 min sem cair (observação do usuário)
  - [x] R200 responde (TXD->13, RXD<-14)
  - [x] LoRa: `lora: begin ok`
  - [x] DS3231: sem `rtc: not found` nos eventos (usuário: "sobre o rtc nao apareceu nada")
- **Falta, nesta ordem**:
  1. Fotocélula (README, seção Fotocélula): tirar antes o jumper GPIO34->GND, se foi posto
  2. Ler uma tag e vê-la em Medições; soldar barra de pinos no `J3` do R200 (os fios estavam só encaixados)
  3. DS3231: reiniciar sem a Wi-Fi da casa e conferir a hora no Início
  4. C21: 20 cortes, cada `lora tx DEPART` a menos de 50 ms do `beam`
  5. Placa de chegada (trocar as senhas de exemplo do `config.h` dela) e uma viagem completa
  6. Os checks `Proof: walk` de tirolesa-trips; depois a linha `**Walked:**`, `check_proofs.py --mutations` e `validate_verification.py`
- **Defeito aberto**: `npx vitest run` em `portal-ui/` falha em 1 de 89 (ui37): `portal: server failed`, criada em db2cfc0, não tem frase em `events.js`. Corrigir, recompilar o `portal.html.gz` das duas placas e rodar `scripts/check-portal-page.sh`
- **Atenção**: a Wi-Fi da casa foi configurada na partida, então ela envia heartbeats à API de produção. Abrir a serial reinicia a LilyGO e pode deixá-la em modo de gravação: com o usuário testando, conferir pelo portal
- **Sem `git push`**
- **Uncommitted files**: `.specs/features/tirolesa-trips/proofs.md` (já estava assim; `.claude/` excluída em `.git/info/exclude`)
