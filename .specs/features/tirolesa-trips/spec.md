# Tirolesa Trip Tracker (partida Wi-Fi + RFID, chegada LoRa) Specification

**Status**: revisão 9 (2026-12-18), aprovada. Limita o R200 aos canais fora de 907,5–915 MHz (RFID-11, RFID-12). O resto é a revisão 8: medições para calibrar, janela das tags ajustável, viagens com e sem tag, hora de 1970 e ausências de heartbeat.
**Approved**: 2026-12-18 - user: "sim prossiga corrigindo conforme sua sugestão para o bom funcionamento"
**Previous approval**: 2026-12-18 - user: "implemente tudo que ainda falta nas specs" (revisão 8, substituída pela revisão 9)
**Previous approval**: 2026-12-18 - user: "aprovada" (revisão 7, substituída pela revisão 8)
**Previous approval**: 2026-12-17 - user: "pode implementar o que ta na spec" (revisão 6, substituída pela revisão 7)
**Previous approval**: 2026-12-17 - user: "aprovado" (revisão 5, substituída pela revisão 6)

## Problem Statement

A tirolesa precisa registrar cada lançamento (1 ou mais pessoas na mesma cadeira) com hora de saída, hora de chegada e os capacetes que estavam na cadeira, e enviar esse registro a uma API externa pelo Wi-Fi da partida. A partida é a LilyGO T-A7670E usada só pelo Wi-Fi, com o chip 4G sem alimentação; a chegada é uma ESP32 DevKit comum. A partida detecta a saída por uma fotocélula de feixe direto, lê as tags UHF dos capacetes e avisa a chegada via LoRa; a chegada detecta o fim do percurso, depois do freio, e responde via LoRa. Cada placa é ligada às 8h e desligada às 18h por um interruptor manual. As duas placas têm um portal de configuração, como um roteador: o operador conecta o celular na rede própria da placa e ajusta pela página a rede Wi-Fi e os parâmetros, sem regravar o firmware. Falta de internet ou de API nunca pode atrapalhar a contagem.

## Goals

- [ ] 100% dos lançamentos completos chegam à API, mesmo depois de horas offline ou de uma noite desligada.
- [ ] Do corte do feixe de chegada até o payload gravado na fila da partida: menos de 50 ms após a recepção do `ARRIVED`.
- [ ] Nenhuma operação de rede atrasa a detecção do feixe nem o enlace LoRa.
- [ ] Cada viagem leva o número de capacetes lidos na partida (`passengers`); os EPCs ficam no registro local.
- [ ] Viagens que ficam na fila quando a partida é desligada chegam à API com a hora real no dia seguinte.
- [ ] Rede Wi-Fi e parâmetros das duas placas mudam pelo celular, sem regravar o firmware.

## Out of Scope

| Feature | Reason |
| ------- | ------ |
| Painel web (dashboard) local | Decisão do usuário: fica fora do escopo |
| 4G (SIM, GPRS, comandos AT) | Decisão do usuário: "não precisamentos mais usar a A7670"; o chip 4G da T-A7670E fica sem alimentação (GPIO 12 em LOW); internet só por Wi-Fi |
| Cartão SD e bateria 18650 da T-A7670E | Os pinos do SD (13/14/15) vão para o R200 e o LoRa; a doc da LilyGO avisa que a placa reinicia ao trocar entre USB e bateria |
| Desligamento automático (DS3231 + MOSFET ou timer) | Substituído por interruptor manual (usuário, 2026-12-17: "interruptor manual") |
| DS3231 e API na chegada | Com o interruptor manual a chegada não precisa de hora: a hora das viagens vem da partida, e a chegada só mede `delay_ms`. A chegada usa o Wi-Fi só para o portal (CFG-13) |
| HTTPS no portal e token/URL da API pela página | Portal em HTTP como num roteador; token e URL da API ficam só no `config.h` (usuário, 2026-12-17: "tudo ok") |
| Fusível na entrada de 12 V | Usuário, 2026-12-17: "não vou incluir fusivel" |
| Proteção contra polaridade invertida, capacitor no 5 V e caixa | Usuário, 2026-12-17: "nao incluir protecao nem capacitor nem caixa" |
| Leitor RFID na chegada | Decisão do usuário: leitor só na partida |
| Leitor 125 kHz (RDM6300) | Lê a 2–5 cm, uma tag por vez; o usuário escolheu UHF |
| OTA, GPS, SMS | Fora do MVP |
| Aviso ativo de ausência (mensagem, e-mail, som) | O pedido é consulta na página |
| Mudança na API para viagem repetida ou atrasada | Usuário, 2026-12-18: "Se estamos mandando um UUID a API nao vai deixar registrar duas vezes"; "a API sempre ira aceitar viagens com dados validos" |
| Painel solar, bateria e controlador de carga (partida e chegada) | Projeto de energia fora deste repositório; esta spec só exige 12 V na entrada das duas placas. A spec `chegada-energia-solar` foi apagada pelo usuário em 2026-12-17 |
| Firmware antigo da raiz (`src/`, `include/`, `test/`, `platformio.ini`) | Será apagado; os dois firmwares novos vivem em `firmware/` |

---

## Assumptions & Open Questions

| Assumption / decision | Chosen default | Rationale | Confirmed? |
| --------------------- | -------------- | --------- | ---------- |
| Unidade de registro | 1 registro por lançamento (cadeira), com `passengers`; os EPCs ficam só no registro local | usuário: payload=one_trip_tags, com `tags` retirado do envio pelo contrato de produção de 2026-12-18 | y |
| Placas | partida: LilyGO T-A7670E (ESP32-WROVER-E) usada só pelo Wi-Fi; chegada: ESP32 DevKit comum | usuário: "eu ainda pretendo usar o Wifi da mesma placa LILYGO T-A7670E inicialmente dita que iria usar" | y |
| Chip 4G da T-A7670E | sem alimentação: o firmware mantém o GPIO 12 (liga modem e SD) em LOW e não envia comandos AT | resposta do formulário `modem_powered_off=true`; doc LilyGO: "The modem power switch must be set to HIGH for the modem to supply power" | y |
| Pinagem comum às duas placas | LoRa SCK/MISO/MOSI 18/19/23, NSS 32, RST 15, DIO0 39; sensor IR no 34 com pull-up externo de 10 kΩ | usuário, 2026-12-17: "ok tudo certo". Os pinos do modem (4, 5, 25, 26, 27, 33) ficam livres; 18/19/23/32/15/34/39/13/14 são os que a LilyGO usa na SimShield; o sensor fica fora do 39 por causa da errata de GPIO 36/39 | y |
| Pinos só da partida | R200 em RX2 = GPIO 13 e TX2 = GPIO 14; DS3231 em SDA 21 / SCL 22; GPIO 12 fixo em LOW | usuário, 2026-12-17 (substitui `r200_pins=25/33` e `reuse_modem_pins=true`) | y |
| Leitor RFID | YANPODO R200 UHF (EPC Gen2), variante com antena cerâmica de 4 dBi por SMA, ligado por UART TTL direto na ESP32, só na partida | usuário: "coloque na spec esse modelo de leitor de RFID" (print do anúncio); where=departure | y |
| Região e potência do R200 | região US (902–928 MHz) com a lista de canais limitada à faixa Anatel 902–907,5 / 915–928 MHz pelo comando `A9`; potência inicial 26 dBm em `RFID_TX_POWER_DBM`, ajustável na instalação. Se o módulo recusar a lista, o log mostra `rfid: invalid command` e a leitura segue na região inteira | usuário, 2026-12-18: "sim prossiga corrigindo conforme sua sugestão para o bom funcionamento", em resposta à proposta de mandar o `A9` com 37 canais. O texto atual do Ato Anatel 14448/2017 não foi conferido (site fora do ar) | y |
| Máximo de passageiros | 2 por lançamento; com mais EPCs na janela, ficam os 2 lidos primeiro e o log registra `rfid: tag overflow` | usuário, 2026-12-17: "o limite é de 2 capacetes pois querermos registrar no maximo 2 passageiros por vez na tirolesa". Quais 2 ficam, em 2026-12-18: "isso mantenha as 2 primeiras" | y |
| Janela das tags | de `RFID_WINDOW_MS` antes até `RFID_WINDOW_MS` depois do primeiro corte do feixe; padrão 2000 ms, ajustável no portal da partida de 500 a 5000 ms | usuário: window=pm2; ajuste pelo portal aceito em 2026-12-18 ("pode incluir") | y |
| Medições | valem desde que a placa ligou e não são gravadas; a página mostra o valor do momento em que foi aberta e é atualizada recarregando | servem para calibrar na instalação, não são histórico | n |
| Viagem acima do tempo máximo | não é medida; para calibrar, o tempo máximo começa em 600000 ms nas duas placas e depois é reduzido | a chegada se desarma no timeout (ARR-05) | n |
| Viagem sem tag lida | é registrada e enviada com `"passengers": 1`, o mínimo, e com o tipo "sem tag" | usuário, 2026-12-18: "podemos registrar uma viagem sem tag sendo de 1 passageiro no minimo" | y |
| Formato do EPC | hexadecimal maiúsculo, sem separadores (ex.: `E2801170200012345678ABCD`) | padrão de mercado para EPC Gen2 | n |
| Contrato da API | base `https://beachdunnas-gestur-api.vercel.app`; `POST /tirolesa/devices/heartbeat` sem corpo, 204; `POST /tirolesa/trips` com `id`, `start`, `end`, `passengers`, mais `identified` (RFID-09) | usuário, 2026-12-18: "Ajuste conforme essas informações aqui da API que sao de produção". A API não conhece `tags` | y |
| Portal de configuração | Nas duas placas, modelo de roteador: rede própria `<DEVICE_ID>-setup` sempre ligada com a senha `AP_PASSWORD` do `config.h`; página em `http://192.168.4.1` e no IP da placa na rede configurada; login `PORTAL_USER` (padrão `admin`) e `PORTAL_PASSWORD` do `config.h` | usuário: "eu preciso que esse portal de configuração esteja disponivel nos dois esp32"; "parecido quando a gente configura um roteador colocando o SSID da rede e senha"; proposta aceita: "tudo ok" | y |
| Campos do portal | SSID e senha da rede; `DEVICE_ID`, `NETWORK_ID`, `TRIP_TIMEOUT_MS`, `GROUP_WINDOW_MS`, `BEAM_DEBOUNCE_MS`; `RFID_TX_POWER_DBM` e `RFID_WINDOW_MS` só na partida; usuário e senha do login e senha da rede própria | proposta aceita pelo usuário ("tudo ok") | y |
| Onde ficam os valores do portal | NVS da placa, por cima dos padrões do `config.h`; sobrevivem ao interruptor | proposta aceita pelo usuário | y |
| Quando os parâmetros valem | SSID e senha da rede conectam na hora; os demais parâmetros e as credenciais do portal valem no próximo boot, e a página tem um botão "Reiniciar" | trocar timeout ou janela no meio de uma viagem aberta mudaria a regra dessa viagem | n |
| Faixas aceitas no portal | `BEAM_DEBOUNCE_MS` 5–500; `TRIP_TIMEOUT_MS` 5000–600000; `GROUP_WINDOW_MS` 500–10000; `NETWORK_ID` 1–65535; `RFID_TX_POWER_DBM` 15–26 (faixa do R200); `RFID_WINDOW_MS` 500–5000; `DEVICE_ID` 1–24 caracteres `a-z`, `0-9` e `-`; senhas com 8–63 caracteres (mínimo do WPA2) | um valor absurdo salvo pelo celular não pode parar a contagem | n |
| Volta aos padrões | segurar o botão BOOT (GPIO 0) por 10 s com a placa ligada apaga a configuração do portal, volta ao `config.h` e reinicia; fila, `seq` e `bootId` ficam | proposta aceita pelo usuário ("tudo ok") | y |
| Wi-Fi da chegada | entra na rede configurada só para a página ficar acessível pela rede local; nunca chama a API; sem rede no local, segue só com a rede própria | proposta aceita pelo usuário ("tudo ok") | y |
| Segurança do portal | HTTP sem certificado; a senha viaja protegida pelo WPA2 da rede própria; quem está na rede da tirolesa e sabe o login abre a página | proposta aceita pelo usuário ("tudo ok") | y |
| Wi-Fi caído | após 5 rodadas seguidas com falha, desliga e religa o Wi-Fi | usuário: wifi_fail=reconnect | y |
| Janela de agrupamento | 3000 ms na partida e na chegada | usuário | y |
| Timeout de chegada | padrão de 20 s no `config.h`, ajustado na instalação pelo portal das duas placas (`TRIP_TIMEOUT_MS`, 5000–600000 ms, CFG-05) | usuário, 2026-12-18: "coloque isso pra ser setado como configuração no portal, pois quando formos instalar no local teremos melhor noção de quanto tempo setar". O campo já existe | y |
| Tipo da viagem na API | campo `"identified"`: `true` com pelo menos 1 tag lida, `false` sem nenhuma. A API ignora o campo até ser ajustada para guardá-lo | usuário, 2026-12-18: opção "Enviar o tipo à API" | y |
| Cadeira com um capacete com tag e outro sem | viagem com tag, `"passengers": 1`; a placa não tem como perceber o segundo passageiro | a contagem vem só das tags; `passengers` é sempre um mínimo | n |
| Total de cada tipo | a página da partida mostra quantas viagens foram com tag e quantas sem tag desde que a placa ligou | usuário, 2026-12-18: opção "Enviar o tipo à API", que inclui o total de cada tipo na página | y |
| Timeout estourado | viagem incompleta só no log local, não enviada | usuário | y |
| Chegada sem viagem aberta | ignora e registra no log | usuário | y |
| Partida com viagem aberta | ignora e registra no log | usuário | y |
| Hora | DS3231 com CR2032 só na partida dá a hora no boot; o NTP (`pool.ntp.br`) ajusta o DS3231 quando há Wi-Fi. Sem hora válida, a partida guarda `millis` + id do boot e converte depois | usuário confirmou DS3231 em 2026-11-09; chegada sem DS3231 desde a escolha do interruptor manual (2026-12-17) | y |
| Hora não registrada | `start` vai como `1970-01-01T00:00:00-03:00` e `end` como esse valor mais a duração medida da viagem | usuário, 2026-12-18: "procure um padrao onde a API aceite que nao seja 00000". 1970 é a data zero usual dos computadores e nunca é uma viagem real; manter a duração deixa `end` depois de `start`. A validação do campo na API aceita a data (conferido em 2026-12-18, sem criar viagem) | n |
| Hora faltando em só um campo | não acontece: `start` e `end` são medidos no mesmo boot e convertidos juntos | código atual (`TripClock`, `DepartureMachine`) | y |
| Armazenamento cheio | para de contar e registra no log | usuário | y |
| Pastas | `firmware/departure-ta7670e/` e `firmware/arrival-devkit/`, cada uma um projeto PlatformIO independente (AD-001) | usuário (pastas separadas) | y |
| Painel web | fora do escopo | usuário: "retire o dashboard do escopo ele é pra ficar fora do escopo mesmo" | y |
| Protocolo LoRa compartilhado | header copiado nas duas pastas; o mesmo teste com vetores de referência roda em cada uma | usuário confirmou (AD-001) | y |
| HTTP 409 no `POST /trips` | conta como entregue e apaga da fila (`id` é UUID) | usuário confirmou | y |
| HTTP 400/422 no `POST /trips` | move para `deadletter` e não trava a fila | usuário confirmou | y |
| Heartbeat a cada 5 min | sai a cada 5 min mesmo com a fila vazia, contado do último heartbeat enviado | usuário: "a cada 5 minutos nos fazemos uma requisição para o heartbeat para dizer que estamos ativos" | y |
| Ausência de heartbeat | a placa da partida registra e mostra na página dela; a API não precisa mudar | usuário, 2026-12-18: "Vamos ver uma maneira de registrar a ausencia do heartbeat e deixar visivel no portal para consulta" | y |
| Placa desligada | não entra na lista de ausências | usuário, 2026-12-18: opção "Não entra" | y |
| O que conta como ausência | 5 min ou mais sem heartbeat aceito, com a última tentativa em falha | é o intervalo do heartbeat (SYNC-12); uma falha resolvida antes disso não aparece | n |
| Ausências guardadas | as 50 mais recentes, que continuam depois de desligar a placa | limita o espaço na flash, que é da fila de viagens | n |
| Heartbeat com a placa desligada | sem aviso de desligamento; o heartbeat para enquanto o interruptor estiver desligado e a API registra ausência | usuário: "não faremos validação, apenas desliga a placa e religa pela manhã" | y |
| Token de autenticação da API | string na constante `API_DEVICE_KEY` do `config.h`, enviada como header `X-Device-Key` em todo request | usuário: "teremos que enviar junto a requisição um token de autenticação que ficará guardado em uma constante no arquivo de config" | y |
| Token vazio ou placeholder | nenhum request sai; o log registra `config: API_DEVICE_KEY missing` a cada rodada; a fila acumula | usuário, 2026-12-17: "ok tudo certo" | y |
| HTTPS | `WiFiClientSecure` validando a CA raiz gravada no `config.h` | usuário escolheu HTTPS | y |
| Entrada de energia | 12 V nominal (12,0 V a 14,6 V) como única fonte de cada placa; a geração dos 12 V fica fora do repositório | usuário: "precisamos apenas alimentar uma fonte de 12v" | y |
| Liga e desliga | um interruptor manual no positivo de 12 V de cada placa, ligado às 8h e desligado às 18h pela equipe; corta juntos o emissor, o receptor da fotocélula e o conversor | usuário, 2026-12-17: "interruptor manual" | y |
| Conversor 12→5 V | módulo Snvi "Conversor DC-DC 24V 12V para 5V 5A Step Down Buck com Regulador USB" (chip não identificado), um por placa; precisa cumprir PWR-02 na bancada | usuário, 2026-12-17: "conversor vou usar o que eu comprei que enviei a foto" | y |
| Ligação do conversor às placas | partida: saída USB-A do módulo → cabo USB-A/USB-C curto na T-A7670E (a LilyGO recomenda USB-A para USB-C) e R200 nos bornes de saída; chegada: saída USB-A → cabo USB-A/micro-USB do DevKit. Se o módulo tiver ajuste, a saída fica em 5,1 V | evita soldar no VBUS; a doc da LilyGO diz que a placa desliga abaixo de 5 V | n |
| Fotocélula | kit de portão de feixe direto DC 12–24 V (Scimagic-RC): emissor e receptor alimentados pelos 12 V depois do interruptor; o receptor liga COM ao GND e NC ao GPIO 34 | usuário enviou o anúncio em 2026-12-17: "essa é a fotocelula" | y |
| Posição da fotocélula da chegada | depois do freio, onde a cadeira já está devagar | usuário, 2026-12-17: "a fotocelula fica depois do freio" | y |
| Filtro do feixe | um corte só conta se durar pelo menos `BEAM_DEBOUNCE_MS` (padrão 50 ms, no `config.h`), ajustado depois de medir uma descida real | o relé da fotocélula e a cadeira em velocidade podem dar cortes curtos; deixar o valor no `config.h` evita mudar código | n |
| Antena LoRa | a antena de mola que vem no Ra-01 SX1278 433 MHz; o teste de alcance em campo decide se troca | usuário, 2026-12-17: "eu vou usar a antena de mola mesmo" | y |
| Distância do enlace LoRa | 350 m entre a partida e a chegada | usuário, 2026-12-17: "distancia é de 350 metros" | y |
| Módulo DS3231 (partida) | ZS-042 (DS3231 + EEPROM AT24C32 + suporte de CR2032); na montagem sai o circuito de carga da bateria | usuário: "chip de memoria é AT24C32" | y |
| Janela de operação | 8h às 18h, hora local | usuário, 2026-11-13: "vamos por de 8 as 18 horas" | y |

**Open questions:** none. Os padrões com `n` estão registrados e não bloqueiam.

---

## User Stories

### P1: Registrar o lançamento na partida ⭐ MVP

**User Story**: Como operador da tirolesa, quero que cada saída seja registrada automaticamente para saber quantos lançamentos houve e quando.

**Why P1**: É a contagem em si.

**Acceptance Criteria**:

1. WHEN o feixe de partida é cortado e nenhuma viagem está aberta THEN o firmware de partida SHALL abrir uma viagem com um UUID v4 e um `start` (DEP-01)
2. WHEN o feixe de partida é cortado de novo em até 3000 ms após a abertura THEN o firmware de partida SHALL tratar o corte como o mesmo lançamento (DEP-02)
3. IF o feixe de partida é cortado depois da janela de 3000 ms com uma viagem aberta THEN o firmware de partida SHALL ignorar o corte e registrar `departure ignored: trip open` (DEP-03)
4. WHEN uma viagem é aberta THEN o firmware de partida SHALL enviar `DEPART(seq)` via LoRa (DEP-04)
5. IF nenhum `ARRIVED` válido chega em `TRIP_TIMEOUT_MS` THEN o firmware de partida SHALL fechar a viagem como incompleta no log local, sem colocá-la na fila de envio (DEP-05)
6. WHILE o armazenamento da fila estiver cheio the firmware de partida SHALL ignorar novas partidas e registrar `storage full` (DEP-06)

**Independent Test**: no ambiente `native`, a máquina de estados recebe cortes simulados com tempos controlados e produz abertura, agrupamento, rejeição e timeout.

---

### P1: Ler o feixe da fotocélula

**User Story**: Como operador, quero que só uma passagem real pelo feixe conte, nas duas pontas.

**Why P1**: Um ruído no fio vira um lançamento falso; um corte rápido demais perdido vira uma viagem incompleta.

**Acceptance Criteria**:

1. The firmware de partida e o de chegada SHALL ler o contato NC do receptor da fotocélula no GPIO 34, com o feixe cortado lido como nível HIGH (BEAM-01)
2. WHEN o contato fica aberto por pelo menos `BEAM_DEBOUNCE_MS` THEN o firmware SHALL registrar um único corte do feixe com o instante da abertura (BEAM-02)
3. IF o contato abre por menos de `BEAM_DEBOUNCE_MS` THEN o firmware SHALL descartar o corte (BEAM-03)

**Independent Test**: no `native`, o filtro recebe pulsos simulados de 10, 49, 50 e 200 ms com `BEAM_DEBOUNCE_MS` = 50 e só os dois últimos viram corte.

---

### P1: Identificar os capacetes da cadeira

**User Story**: Como dono da tirolesa, quero saber quantas pessoas e quais capacetes desceram em cada cadeira.

**Why P1**: Pedido do usuário: "identificar mais de uma pessoa na mesma cadeira".

**Acceptance Criteria**:

1. The firmware de partida SHALL ler continuamente o leitor UHF pela UART2 (RX2 = GPIO 13, TX2 = GPIO 14) e guardar cada EPC lido com o instante da leitura em `millis` (RFID-01)
2. WHEN uma viagem é aberta THEN o firmware de partida SHALL associar a ela cada EPC lido de `RFID_WINDOW_MS` antes até `RFID_WINDOW_MS` depois do primeiro corte do feixe (RFID-02)
3. WHEN o mesmo EPC é lido várias vezes na janela THEN o firmware de partida SHALL contá-lo uma vez só (RFID-03)
4. WHEN uma viagem com pelo menos 1 EPC é gravada THEN o firmware de partida SHALL enviar `"passengers"` com o número de EPCs distintos, sem enviar `tags`, e guardar os EPCs em hexadecimal maiúsculo no registro local (RFID-04)
5. IF nenhum EPC é lido na janela, ou o leitor não responde THEN o firmware de partida SHALL gravar e enviar a viagem com `"passengers": 1` e nenhum EPC (RFID-05)
6. IF o `ARRIVED` chega antes do fim da janela `RFID_WINDOW_MS` THEN o firmware de partida SHALL gravar a viagem só quando a janela terminar (RFID-06)
7. WHEN o firmware de partida inicia THEN ele SHALL configurar o R200 na região 902–928 MHz com a potência `RFID_TX_POWER_DBM` e pôr o leitor em inventário contínuo (RFID-07)
8. IF mais de 2 EPCs distintos são lidos na janela THEN o firmware de partida SHALL gravar a viagem com `"passengers": 2` e os 2 EPCs lidos primeiro no registro local, e registrar `rfid: tag overflow` (RFID-08)
9. WHEN uma viagem é enviada THEN o firmware de partida SHALL incluir `"identified": true` se ela tem pelo menos 1 EPC e `"identified": false` se não tem nenhum (RFID-09)
10. WHEN uma viagem sem EPC é concluída THEN o firmware de partida SHALL registrar `trip without tag` (RFID-10)
11. WHEN o firmware de partida configura o R200 THEN ele SHALL limitar os canais de salto a 902,25–907,25 MHz (canais 0–10) e 915,25–927,75 MHz (canais 26–51), depois da região e antes do inventário contínuo (RFID-11)
12. WHEN o R200 aceita a lista de canais THEN o firmware de partida SHALL registrar `rfid: channels set` (RFID-12)

**Independent Test**: no `native`, o agregador de tags recebe leituras simuladas com tempos controlados (antes, dentro e depois da janela, repetidas) e um parser recebe quadros de referência do leitor.

---

### P1: Detectar a chegada

**User Story**: Como operador, quero que a chegada confirme o fim do percurso para que cada viagem tenha hora de término.

**Why P1**: Sem chegada não há payload.

**Acceptance Criteria**:

1. WHEN a placa de chegada recebe `DEPART(seq)` THEN o firmware de chegada SHALL ficar armado para esse `seq` por `TRIP_TIMEOUT_MS` (ARR-01)
2. WHEN o feixe de chegada é cortado com a placa armada THEN o firmware de chegada SHALL enviar `ARRIVED(seq, delay_ms)` e se desarmar (ARR-02)
3. IF o feixe de chegada é cortado com a placa desarmada THEN o firmware de chegada SHALL ignorar o corte e registrar `orphan arrival` (ARR-03)
4. WHEN o feixe de chegada é cortado de novo em até 3000 ms após um `ARRIVED` THEN o firmware de chegada SHALL ignorar o corte (ARR-04)
5. IF a placa está armada há mais de `TRIP_TIMEOUT_MS` sem corte THEN o firmware de chegada SHALL se desarmar e registrar `arrival timeout` (ARR-05)

**Independent Test**: no `native`, a máquina de estados da chegada recebe `DEPART` e cortes simulados; na bancada, um `DEPART` enviado manualmente arma a placa.

---

### P1: Enlace LoRa confiável

**User Story**: Como operador, quero que as mensagens entre as placas não se percam nem dupliquem viagens.

**Why P1**: Uma perda de mensagem é uma viagem perdida.

**Acceptance Criteria**:

1. WHEN um `DEPART` ou `ARRIVED` é recebido com CRC válido THEN o receptor SHALL responder `ACK(seq)` (LORA-01)
2. IF não chega `ACK(seq)` em 1500 ms THEN o emissor SHALL reenviar a mensagem, até 5 tentativas no total (LORA-02)
3. WHEN chega um `ARRIVED` com `seq` já processado THEN o firmware de partida SHALL responder `ACK(seq)` sem criar uma segunda chegada (LORA-03)
4. WHEN chega um `DEPART` com `seq` já processado THEN o firmware de chegada SHALL responder `ACK(seq)` sem reiniciar o timeout (LORA-04)
5. IF chega uma mensagem com outro `NETWORK_ID` ou com CRC inválido THEN o receptor SHALL descartá-la sem responder (LORA-05)
6. The firmware de partida e o de chegada SHALL ligar o rádio LoRa em SCK 18, MISO 19, MOSI 23, NSS 32, RST 15 e DIO0 39 (LORA-06)

**Independent Test**: no `native`, o codec codifica/decodifica vetores de referência, rejeita CRC e `NETWORK_ID` errados; o agendador de reenvio é testado com relógio simulado.

---

### P1: Payload durável

**User Story**: Como dono da tirolesa, quero que nenhuma viagem completa se perca por falta de rede ou por desligar a placa.

**Why P1**: Regra de integridade do projeto.

**Acceptance Criteria**:

1. WHEN chega um `ARRIVED` válido THEN o firmware de partida SHALL calcular `end = instante de recepção − delay_ms` e gravar `{"id","start","end","passengers","tags"}` na fila do LittleFS antes de qualquer tentativa de rede (STO-01)
2. The firmware de partida SHALL formatar `start` e `end` em ISO-8601 com offset `-03:00` (ex.: `2026-11-05T14:00:00-03:00`) (STO-02)
3. The firmware de partida SHALL manter a fila depois de desligar no interruptor, de queda de energia e de reinício (STO-03)
4. IF a viagem foi registrada sem hora válida THEN o firmware de partida SHALL guardar os `millis` com o id do boot e convertê-los para ISO-8601 quando a hora válida do DS3231 ou do NTP for obtida no mesmo boot, antes de enviar (STO-04)
5. IF no envio a hora da viagem não pode ser convertida (registrada em outro boot sem hora, ou sem hora válida do DS3231 nem do NTP na rodada) THEN o firmware de partida SHALL enviar `start` como `1970-01-01T00:00:00-03:00` e `end` como esse valor mais a duração da viagem em segundos (ex.: 90 s = `1970-01-01T00:01:30-03:00`) (STO-05)
6. WHEN uma viagem é gravada com hora válida THEN o firmware de partida SHALL guardar no registro o epoch de `start` e `end`, de modo que o envio num boot posterior use a hora real (STO-06)

**Independent Test**: no `native`, a fila sobre um sistema de arquivos em memória grava, relê após "reinício" e remove; o formatador ISO-8601 é testado com datas fixas.

---

### P1: Sincronização com a API

**User Story**: Como dono da tirolesa, quero que as viagens cheguem à API sozinhas, com reenvio a cada 5 minutos enquanto não houver conexão.

**Why P1**: É o destino dos dados.

**Acceptance Criteria**:

1. WHEN um payload é gravado na fila THEN o firmware de partida SHALL iniciar uma rodada de sincronização (SYNC-01)
2. WHILE a fila não estiver vazia the firmware de partida SHALL iniciar uma rodada de sincronização a cada 5 min contados da última tentativa (SYNC-02)
3. WHEN uma rodada começa THEN o firmware de partida SHALL chamar `POST /tirolesa/devices/heartbeat` com o header `X-Device-Key` (SYNC-03)
4. IF o heartbeat falha por falta de rede, timeout de 10 s ou status fora de 2xx THEN o firmware de partida SHALL encerrar a rodada sem enviar nenhuma viagem (SYNC-04)
5. WHEN o heartbeat retorna 2xx THEN o firmware de partida SHALL enviar as viagens da mais antiga para a mais nova, uma por `POST /tirolesa/trips` com `X-Device-Key` e `Content-Type: application/json` (SYNC-05)
6. WHEN um `POST /tirolesa/trips` retorna 2xx ou 409 THEN o firmware de partida SHALL apagar aquele payload da fila (SYNC-06)
7. IF um `POST /tirolesa/trips` retorna 400 ou 422 THEN o firmware de partida SHALL mover o payload para `deadletter` e seguir para o próximo (SYNC-07)
8. IF um `POST /tirolesa/trips` falha por rede, timeout de 10 s ou 5xx THEN o firmware de partida SHALL encerrar a rodada e manter o payload na fila (SYNC-08)
9. The firmware de partida SHALL fazer o heartbeat e os POSTs por HTTPS pelo Wi-Fi, validando a CA raiz do `config.h` (SYNC-09)
10. The firmware de partida SHALL executar a rede numa task FreeRTOS separada, de modo que nenhuma operação de rede atrase a detecção do feixe ou o LoRa (SYNC-10)
11. WHEN o firmware de partida envia qualquer request à API (heartbeat ou trip) THEN ele SHALL incluir o header `X-Device-Key` com o valor da constante `API_DEVICE_KEY` do `config.h`; o token nunca vai no corpo do JSON nem nos logs, e o `config.h` fica fora do git, com um `config.example.h` que traz só o placeholder (SYNC-11)
12. The firmware de partida SHALL enviar `POST /tirolesa/devices/heartbeat` a cada 5 min contados do último heartbeat enviado, com a fila vazia ou não e mesmo que a rodada anterior tenha falhado (SYNC-12)
13. IF `API_DEVICE_KEY` está vazio ou igual ao placeholder do `config.example.h` THEN o firmware de partida SHALL não enviar nenhum request, manter a fila e registrar `config: API_DEVICE_KEY missing` a cada rodada (SYNC-13)

**Independent Test**: no `native`, o orquestrador de sincronização recebe um cliente HTTP falso com respostas roteirizadas (falha de heartbeat, 2xx, 409, 422, 503) e um relógio simulado.

---

### P1: Configurar a placa pelo portal

> Desde a spec [`portal-ui`](../portal-ui/spec.md): CFG-02 e CFG-03 valem pela tela de login (UI-01 a UI-04), e CFG-06 pelo campo marcado (UI-24).

**User Story**: Como operador, quero conectar o celular em cada placa e configurar a rede Wi-Fi e os parâmetros numa página, como num roteador, sem regravar o firmware.

**Why P1**: Pedido do usuário: "eu preciso que esse portal de configuração esteja disponivel nos dois esp32". Sem Wi-Fi nenhuma viagem chega à API, e `BEAM_DEBOUNCE_MS` só é acertado depois de medir descidas reais.

**Acceptance Criteria**:

1. The firmware de partida e o de chegada SHALL manter ligada a rede própria `<DEVICE_ID>-setup`, protegida pela senha `AP_PASSWORD`, também enquanto estiverem conectados à rede configurada (CFG-01)
2. WHEN alguém abre `http://192.168.4.1` pela rede própria, ou o IP da placa na rede configurada THEN o firmware SHALL pedir usuário e senha antes de mostrar qualquer página (CFG-02)
3. IF o usuário ou a senha do login estão errados THEN o firmware SHALL responder HTTP 401 sem mostrar nenhuma configuração (CFG-03)
4. WHEN o operador salva SSID e senha da rede THEN o firmware SHALL gravá-los no NVS e conectar a essa rede (CFG-04)
5. WHEN o operador salva parâmetros dentro das faixas aceitas THEN o firmware SHALL gravá-los no NVS e usá-los a partir do próximo boot no lugar dos padrões do `config.h` (CFG-05)
6. IF um parâmetro salvo está fora da faixa aceita THEN o firmware SHALL recusar o salvamento inteiro e mostrar o nome do campo recusado (CFG-06)
7. WHEN o operador salva um novo usuário ou senha do login, ou uma nova senha da rede própria THEN o firmware SHALL gravá-los no NVS e exigi-los a partir do próximo boot (CFG-07)
8. WHEN o botão BOOT (GPIO 0) fica pressionado por 10 s com a placa ligada THEN o firmware SHALL apagar a configuração do portal no NVS, manter a fila, o `seq` e o `bootId`, e reiniciar com os padrões do `config.h` (CFG-08)
9. The página de status SHALL mostrar a rede conectada, o IP, os últimos 20 eventos do log e, na partida, a hora e o tamanho da fila (CFG-09)
10. The firmware SHALL servir o portal numa task separada, sem atrasar a detecção do feixe nem o LoRa (CFG-10)
11. The portal SHALL não mostrar nem aceitar `API_DEVICE_KEY` e `API_BASE_URL` (CFG-11)
12. IF a placa não conecta à rede configurada em 30 s THEN o firmware SHALL manter a rede própria ligada e tentar de novo a cada 5 min (CFG-12)
13. The firmware de chegada SHALL não enviar nenhum request à API (CFG-13)
14. The página da partida SHALL mostrar o número de viagens concluídas com tag e o número de viagens concluídas sem tag desde que a placa ligou (CFG-14)
15. WHEN o operador salva `RFID_WINDOW_MS` entre 500 e 5000 no portal da partida THEN o firmware de partida SHALL usá-lo como janela das tags a partir do próximo boot (CFG-15)

**Independent Test**: na bancada, o celular entra em `<DEVICE_ID>-setup` de cada placa, abre `http://192.168.4.1`, faz login, salva o SSID da rede e um `BEAM_DEBOUNCE_MS` novo, reinicia pela página e vê os valores novos na página de status, enquanto o serial continua mostrando os cortes do feixe.

---

### P2: Medir para calibrar

> Desde a spec [`portal-ui`](../portal-ui/spec.md): as medições ficam na aba Medições e não exigem recarregar a página (UI-15, UI-19, UI-20). Os textos de CAL-01 a CAL-06 continuam.

**User Story**: Como operador, quero ver no portal as medidas de uma descida real para escolher os valores dos ajustes no local.

**Why P2**: Os ajustes já existem; sem as medidas, cada valor é um palpite.

**Acceptance Criteria**:

1. WHEN uma viagem é concluída THEN a página da partida SHALL mostrar a duração dela em segundos com uma casa decimal (ex.: `31,4 s`) (CAL-01)
2. The página das duas placas SHALL mostrar os últimos 5 cortes do feixe, do mais recente para o mais antigo, cada um com a duração em ms e `contou` ou `não contou`, inclusive os mais curtos que `BEAM_DEBOUNCE_MS` (CAL-02)
3. The página da partida SHALL mostrar as últimas 5 tags distintas lidas, cada uma com o EPC e há quantos segundos foi lida, mesmo fora de uma viagem (CAL-03)
4. The página da partida SHALL mostrar `Leitor: respondendo` se chegou um quadro válido do R200 nos últimos 5000 ms, e `Leitor: sem resposta` caso contrário (CAL-04)
5. WHEN uma mensagem LoRa válida é recebida THEN a página da placa que a recebeu SHALL mostrar a potência do sinal dela em dBm e há quantos segundos chegou (CAL-05)
6. WHILE uma medição ainda não existe the página SHALL mostrar `sem medição` no lugar dela (CAL-06)

**Independent Test**: no `native`, a página recebe medidas simuladas; na bancada, uma descida simulada mostra a duração, os cortes, a tag lida e o sinal LoRa nas páginas.

---

### P2: Consultar as ausências de heartbeat

**User Story**: Como dono da tirolesa, quero ver na página da partida quando ela ficou sem falar com a API, e por quê.

**Why P2**: A contagem funciona sem isto; a lista serve para investigar falhas de internet ou da API.

**Acceptance Criteria**:

1. IF passam 5 min ou mais desde o último heartbeat aceito, ou desde o boot quando ainda não houve nenhum, e a última tentativa falhou THEN o firmware de partida SHALL registrar uma ausência com início nesse instante (HB-01)
2. WHEN um heartbeat recebe 2xx com uma ausência aberta THEN o firmware de partida SHALL encerrá-la com o instante desse heartbeat (HB-02)
3. WHEN uma ausência é registrada THEN o firmware de partida SHALL guardar o motivo da última tentativa: `sem Wi-Fi`, `sem resposta da API`, `API respondeu <status>` ou `API não configurada` (HB-03)
4. The página da partida SHALL listar as ausências da mais recente para a mais antiga, cada uma com início, fim, duração e motivo (HB-04)
5. WHILE uma ausência está aberta the página da partida SHALL mostrar `em andamento` no lugar do fim (HB-05)
6. WHILE não há ausência registrada the página da partida SHALL mostrar `Nenhuma ausência registrada` (HB-06)
7. The firmware de partida SHALL manter as 50 ausências mais recentes depois de desligar no interruptor, apagando a mais antiga quando surge outra (HB-07)
8. WHEN a partida liga com uma ausência que ficou aberta THEN o firmware de partida SHALL encerrá-la no instante da última tentativa que falhou antes de desligar (HB-08)
9. IF a placa não tem hora válida para o início ou o fim THEN a página da partida SHALL mostrar `sem hora` nesse campo e manter a duração (HB-09)
10. WHEN a hora válida é obtida no mesmo boot THEN o firmware de partida SHALL converter o início e o fim das ausências desse boot para a hora real (HB-10)

**Independent Test**: no `native`, o registro recebe heartbeats aceitos e recusados com relógio simulado, reinicia sobre o sistema de arquivos em memória e gera a página; na bancada, desligar o roteador por 10 min faz surgir uma ausência com o motivo `sem Wi-Fi`.

---

### P1: Hora certa na partida

**User Story**: Como dono da tirolesa, quero que as viagens tenham hora real mesmo quando a partida liga sem Wi-Fi.

**Why P1**: Sem hora no boot, as viagens da manhã sem Wi-Fi iriam com a data de 1970 (STO-05).

**Acceptance Criteria**:

1. WHEN a partida obtém a hora pelo NTP THEN o firmware de partida SHALL gravá-la no DS3231 e limpar a flag OSF, no máximo uma vez por hora (CLK-01)
2. WHEN a partida liga THEN o firmware de partida SHALL ler a hora do DS3231 antes de gravar qualquer viagem e usá-la como hora válida se a flag OSF estiver em 0 (CLK-02)
3. IF a flag OSF do DS3231 está em 1 THEN o firmware de partida SHALL tratar a hora como inválida até o NTP responder e registrar `rtc: time invalid` (CLK-03)

**Independent Test**: no `native`, o relógio recebe uma leitura do DS3231 com OSF em 0 e em 1 e uma hora NTP depois; na bancada, uma partida ligada sem Wi-Fi grava a viagem com a hora do DS3231.

---

### P1: Alimentar as placas com 12 V ⭐ MVP

**User Story**: Como dono da tirolesa, quero que cada placa funcione com a mesma fonte de 12 V da fotocélula e seja ligada e desligada por um interruptor.

**Why P1**: Sem energia estável a contagem para; todas as outras histórias dependem disto.

**Acceptance Criteria**:

1. The partida SHALL receber energia só da entrada de 12 V nominal (12,0 V a 14,6 V), através do conversor Snvi 12→5 V ligado à T-A7670E e ao VCC do R200, nunca ao pino 3V3 (PWR-01)
2. WHILE o R200 está em 26 dBm e lendo tags, a tensão de 5 V na entrada da T-A7670E SHALL ficar entre 5,0 V e 5,25 V (PWR-02)
3. WHEN uma placa liga THEN o firmware SHALL gravar no log o motivo do último reinício e o `bootId` (PWR-03)
4. The chegada SHALL receber energia só da entrada de 12 V nominal (12,0 V a 14,6 V), através do conversor Snvi 12→5 V ligado ao DevKit, nunca ao pino 3V3 (PWR-04)
5. WHEN o interruptor de uma placa é desligado THEN o emissor e o receptor da fotocélula e o conversor dessa placa SHALL ficar sem energia juntos (PWR-05)
6. The firmware de partida SHALL configurar o GPIO 12 como saída em LOW logo no início do boot, mantendo o chip 4G e o SD sem energia (PWR-06)

**Independent Test**: na bancada, com 12 V no conversor e o R200 em 26 dBm, a tensão de 5 V na entrada da T-A7670E é medida com multímetro; desligar o interruptor apaga a fotocélula e a placa; o log mostra o motivo do reinício ao religar.

---

## Edge Cases

- IF 5 rodadas seguidas falham por falta de rede THEN o firmware de partida SHALL desligar e religar o Wi-Fi (EDGE-01)
- WHEN o `millis()` dá a volta (a cada ~49 dias) THEN o firmware SHALL manter timeouts e janelas corretos usando aritmética sem sinal (EDGE-02)
- IF o LittleFS não monta no boot THEN o firmware de partida SHALL formatá-lo uma vez e registrar `storage formatted` (EDGE-03)
- IF o DS3231 não responde no I2C THEN o firmware de partida SHALL seguir contando só com a hora do NTP e registrar `rtc: not found` (EDGE-04)

---

## Implicit-requirement sweep

| Dimension | Coverage |
| --------- | -------- |
| Input validation & bounds | LORA-05 (CRC, `NETWORK_ID`), DEP-06 (fila cheia), RFID-03 (EPC repetido), BEAM-03 (corte curto), SYNC-13 (token vazio), CFG-06 e CFG-15 (faixas do portal) |
| Failure / partial-failure | STO-05, DEP-05, ARR-05, RFID-05, SYNC-04, SYNC-08, CFG-12, CLK-03, EDGE-01, EDGE-03, EDGE-04 |
| Idempotency / retry / duplicates | LORA-02..04, SYNC-06 (409 com UUID), BEAM-02 (um corte por abertura) |
| Auth boundaries & rate limits | SYNC-03/05/11 (`X-Device-Key`), SYNC-09 (CA validada), SYNC-13, CFG-01 (senha da rede própria), CFG-02/03 (login do portal), CFG-11 (token fora do portal); rate limit N/A porque o volume é de uma viagem por vez e o portal tem um operador |
| Concurrency / ordering | SYNC-05 (mais antiga primeiro), SYNC-10 e CFG-10 (tasks separadas), DEP-03 (uma viagem aberta), RFID-06 (grava após a janela), CFG-05 (parâmetros só no próximo boot) |
| Data lifecycle / expiry | SYNC-06 (apaga após entrega), SYNC-07 (`deadletter`), STO-03 e STO-06 (fila e hora sobrevivem ao interruptor), CFG-08 (volta aos padrões sem apagar a fila), HB-07 (50 ausências) |
| Observability | mensagens de log nomeadas em DEP-03, DEP-05, DEP-06, ARR-03, ARR-05, CLK-03, PWR-03, SYNC-13, EDGE-03, EDGE-04, RFID-10; página de status (CFG-09, CFG-14, HB-04..06, CAL-01..06) |
| External-dependency failure | SYNC-04, SYNC-08, HB-01..03, RFID-05 (leitor mudo), CFG-12, EDGE-01, EDGE-04 (DS3231 ausente) |
| State-transition integrity | DEP-01..05, ARR-01..05, HB-02, HB-08 |

---

## Requirement Traceability

| Requirement ID | Story | Phase | Status |
| -------------- | ----- | ----- | ------ |
| DEP-01 | P1: Registrar o lançamento | Design | Implementing |
| DEP-02 | P1: Registrar o lançamento | Design | Implementing |
| DEP-03 | P1: Registrar o lançamento | Design | Implementing |
| DEP-04 | P1: Registrar o lançamento | Design | Implementing |
| DEP-05 | P1: Registrar o lançamento | Design | Implementing |
| DEP-06 | P1: Registrar o lançamento | Design | Implementing |
| BEAM-01 | P1: Ler o feixe | Design | Implementing |
| BEAM-02 | P1: Ler o feixe | Design | Implementing |
| BEAM-03 | P1: Ler o feixe | Design | Implementing |
| RFID-01 | P1: Identificar os capacetes | Design | Implementing |
| RFID-02 | P1: Identificar os capacetes | Design | Implementing |
| RFID-03 | P1: Identificar os capacetes | Design | Implementing |
| RFID-04 | P1: Identificar os capacetes | Design | Implementing |
| RFID-05 | P1: Identificar os capacetes | Design | Implementing |
| RFID-06 | P1: Identificar os capacetes | Design | Implementing |
| RFID-07 | P1: Identificar os capacetes | Design | Implementing |
| RFID-08 | P1: Identificar os capacetes | Design | Implementing |
| RFID-09 | P1: Identificar os capacetes | Tasks | In Tasks |
| RFID-10 | P1: Identificar os capacetes | Tasks | In Tasks |
| RFID-11 | P1: Identificar os capacetes | Tasks | Implementing |
| RFID-12 | P1: Identificar os capacetes | Tasks | Implementing |
| ARR-01 | P1: Detectar a chegada | Design | Implementing |
| ARR-02 | P1: Detectar a chegada | Design | Implementing |
| ARR-03 | P1: Detectar a chegada | Design | Implementing |
| ARR-04 | P1: Detectar a chegada | Design | Implementing |
| ARR-05 | P1: Detectar a chegada | Design | Implementing |
| LORA-01 | P1: Enlace LoRa | Design | Implementing |
| LORA-02 | P1: Enlace LoRa | Design | Implementing |
| LORA-03 | P1: Enlace LoRa | Design | Implementing |
| LORA-04 | P1: Enlace LoRa | Design | Implementing |
| LORA-05 | P1: Enlace LoRa | Design | Implementing |
| LORA-06 | P1: Enlace LoRa | Design | Implementing |
| STO-01 | P1: Payload durável | Design | Implementing |
| STO-02 | P1: Payload durável | Design | Implementing |
| STO-03 | P1: Payload durável | Design | Implementing |
| STO-04 | P1: Payload durável | Design | Implementing |
| STO-05 | P1: Payload durável | Design | Implementing |
| STO-06 | P1: Payload durável | Design | Implementing |
| SYNC-01 | P1: Sincronização | Design | Implementing |
| SYNC-02 | P1: Sincronização | Design | Implementing |
| SYNC-03 | P1: Sincronização | Design | Implementing |
| SYNC-04 | P1: Sincronização | Design | Implementing |
| SYNC-05 | P1: Sincronização | Design | Implementing |
| SYNC-06 | P1: Sincronização | Design | Implementing |
| SYNC-07 | P1: Sincronização | Design | Implementing |
| SYNC-08 | P1: Sincronização | Design | Implementing |
| SYNC-09 | P1: Sincronização | Design | Implementing |
| SYNC-10 | P1: Sincronização | Design | Pending |
| SYNC-11 | P1: Sincronização | Design | Implementing |
| SYNC-12 | P1: Sincronização | Design | Implementing |
| SYNC-13 | P1: Sincronização | Design | Implementing |
| CFG-01 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-02 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-03 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-04 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-05 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-06 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-07 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-08 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-09 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-10 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-11 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-12 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-13 | P1: Configurar a placa pelo portal | Design | Implementing |
| CFG-14 | P1: Configurar a placa pelo portal | Tasks | In Tasks |
| CFG-15 | P1: Configurar a placa pelo portal | Tasks | In Tasks |
| CLK-01 | P1: Hora certa na partida | Design | Implementing |
| CLK-02 | P1: Hora certa na partida | Design | Implementing |
| CLK-03 | P1: Hora certa na partida | Design | Implementing |
| HB-01 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-02 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-03 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-04 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-05 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-06 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-07 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-08 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-09 | P2: Consultar as ausências | Tasks | In Tasks |
| HB-10 | P2: Consultar as ausências | Tasks | In Tasks |
| CAL-01 | P2: Medir para calibrar | Tasks | In Tasks |
| CAL-02 | P2: Medir para calibrar | Tasks | In Tasks |
| CAL-03 | P2: Medir para calibrar | Tasks | In Tasks |
| CAL-04 | P2: Medir para calibrar | Tasks | In Tasks |
| CAL-05 | P2: Medir para calibrar | Tasks | In Tasks |
| CAL-06 | P2: Medir para calibrar | Tasks | In Tasks |
| PWR-01 | P1: Alimentar as placas | Design | Pending |
| PWR-02 | P1: Alimentar as placas | Design | Pending |
| PWR-03 | P1: Alimentar as placas | Design | Implementing |
| PWR-04 | P1: Alimentar as placas | Design | Pending |
| PWR-05 | P1: Alimentar as placas | Design | Pending |
| PWR-06 | P1: Alimentar as placas | Design | Pending |
| EDGE-01 | Edge Cases | Design | Implementing |
| EDGE-02 | Edge Cases | Design | Implementing |
| EDGE-03 | Edge Cases | Design | Implementing |
| EDGE-04 | Edge Cases | Design | Implementing |

**Coverage:** 95 total, 95 mapped to tasks (revisões 7 e 8 em T34–T48: RFID-02, RFID-05, RFID-06, RFID-09, RFID-10, STO-05, CFG-14, CFG-15, HB-01..10, CAL-01..06; revisão 9 em T49–T50: RFID-11, RFID-12)

---

## Hardware & Stack (input para o Design)

| Item | Escolha | Motivo / alternativa |
| ---- | ------- | -------------------- |
| Toolchain | PlatformIO + Arduino; testes `native` com Unity | Já usado no repo |
| LoRa | Ra-01 SX1278 433 MHz com a antena de mola de fábrica, `sandeepmistry/LoRa`, SF10/BW125 | Escolha do usuário; o teste de alcance decide se troca por Ra-02 + antena externa |
| Placas | Partida: LilyGO T-A7670E (ESP32-WROVER-E, 8 MB PSRAM), só Wi-Fi. Chegada: ESP32 DevKit (ESP32-WROOM-32) | Decisão do usuário (2026-11-06) |
| Wi-Fi e portal | Nas duas placas: rede própria sempre ligada + conexão à rede configurada ao mesmo tempo; portal web com login. Só a partida chama a API, por `WiFiClientSecure`/`HTTPClient` | Tudo no core Arduino-ESP32, sem modem; o WiFiManager sai |
| Hora | DS3231 ZS-042 só na partida (I2C 21/22, CR2032, sem o circuito de carga); NTP `pool.ntp.br` a cada conexão | Decisões de 2026-11-09 e 2026-12-17 |
| RFID | YANPODO R200 UHF (15–26 dBm, 860–960 MHz, antena 4 dBi por SMA), UART TTL 3,3 V na UART2 da partida (RX2 = 13, TX2 = 14), VCC nos 5 V do conversor | Protocolo serial conferido no Design |
| Tags | inlay UHF (Alien Higgs-9 ALN-9662 ou Impinj Monza R6/M700) na casca externa do capacete | A água da cabeça atenua o sinal |
| Fila | LittleFS, um arquivo JSON por viagem com rename atômico; contadores no NVS | Uma queda de energia nunca deixa um JSON pela metade |
| Fotocélula | kit de portão de feixe direto DC 12–24 V (Scimagic-RC), emissor e receptor nos 12 V depois do interruptor; receptor: COM→GND, NC→GPIO 34 com pull-up externo de 10 kΩ para 3V3 + filtro RC (10 kΩ/100 nF) | O GPIO 34 não tem pull-up interno; o 12 V nunca toca a ESP32; na chegada fica depois do freio |
| Alimentação | 12 V (12,0–14,6 V) → interruptor manual → emissor e receptor da fotocélula + conversor Snvi 12→5 V → T-A7670E (USB-C) + R200 (partida) ou DevKit (chegada) | Escolhas do usuário em 2026-12-17 |

### Pinagem

| Sinal | Partida (T-A7670E) | Chegada (DevKit) |
| ----- | ------------------ | ---------------- |
| LoRa SCK / MISO / MOSI | 18 / 19 / 23 | 18 / 19 / 23 |
| LoRa NSS / RST / DIO0 | 32 / 15 / 39 | 32 / 15 / 39 |
| Fotocélula (NC do receptor) | 34 + pull-up externo de 10 kΩ | 34 + pull-up externo de 10 kΩ |
| DS3231 SDA / SCL | 21 / 22 | — |
| R200 RX2 / TX2 | 13 / 14 | — |
| GPIO 12 | saída fixa em LOW (modem e SD sem energia) | não usar (strapping) |
| BOOT (GPIO 0) | volta aos padrões com 10 s pressionado (CFG-08) | volta aos padrões com 10 s pressionado (CFG-08) |
| Não usar | 2, 4, 5, 25, 26, 27, 33, 35, 36 (modem, SD, ADC da bateria e do solar) | — |

## Plano em fases (vira `tasks.md` após o Design)

1. **Base**: apagar o firmware antigo, criar `firmware/departure-ta7670e/` e `firmware/arrival-devkit/` (PlatformIO independentes), `config.example.h`, `config.h` no `.gitignore`, ambiente `native`, CI em matriz.
2. **Lógica pura com testes**: filtro do feixe, máquinas de estados de partida e chegada, codec LoRa com CRC, reenvio, agregador de tags e parser do R200, fila, relógio e ISO-8601, orquestrador de sincronização.
3. **Chegada (DevKit)**: fotocélula, LoRa e portal. Resultado: na bancada, `DEPART` arma, corte envia `ARRIVED`, 20 s desarma; a página abre pelo celular.
4. **Partida (T-A7670E)**: GPIO 12 em LOW, fotocélula, LoRa, R200, LittleFS, DS3231, portal, task de rede com Wi-Fi, NTP, heartbeat e trips.
5. **Gravação e campo**: gravar as duas placas, teste de alcance LoRa com a antena de mola, medir a duração do corte do feixe numa descida real para ajustar `BEAM_DEBOUNCE_MS`, ajustar o timeout real e a potência do R200.

## Risks

- O RFID conta capacetes, não pessoas: capacete no colo conta, cabeça mal posicionada pode não ser lida. Quem espera na fila pode ser lido na janela de ±2 s; potência do leitor, mira da antena e posição na plataforma resolvem isso na instalação.
- O Wi-Fi precisa alcançar a plataforma de partida; sem cobertura, as viagens acumulam até a fila encher.
- Rede própria sempre ligada: ela aparece para quem estiver perto e gasta um pouco mais de energia; a senha `AP_PASSWORD` e o login da página precisam sair do padrão antes da instalação.
- Rede própria e rede configurada ao mesmo tempo: o ESP32 usa um só canal, então a rede própria muda de canal quando a placa conecta na rede da tirolesa, e o celular pode cair por alguns segundos.
- Portal em HTTP: quem estiver na rede da tirolesa pode ver o login trafegando; aceito pelo usuário.
- A antena de mola do Ra-01 é a opção de menor alcance, mas 350 m em SF10 fica folgado; a antena fica na vertical, no alto e longe de metal. Se o teste de campo falhar, a troca é Ra-02 + antena externa, sem mudar o firmware.
- Interruptor manual: se a equipe esquecer de ligar, nenhuma viagem é contada; se desligar a partida com uma viagem em curso, essa viagem se perde. Desligar só depois da última chegada.
- A fotocélula é feita para portão; o tempo de resposta do relé não está no anúncio. Na chegada ela fica depois do freio, e `BEAM_DEBOUNCE_MS` é ajustado depois de medir uma descida real.
- O emissor da fotocélula fica do outro lado da passagem e precisa de um cabo de 12 V até lá; um suporte que vibra desalinha o feixe e gera cortes falsos.
- O chip do conversor Snvi não foi identificado; ele só fica se cumprir PWR-02 na bancada. A T-A7670E desliga abaixo de 5 V.
- Sem fusível e sem proteção de polaridade (decisão do usuário): um curto no conversor ou no R200 fica limitado só pela fonte de 12 V, e ligar os 12 V invertidos queima o conversor e o que estiver depois dele.
- Sem capacitor no 5 V (decisão do usuário): os picos do R200 em 26 dBm podem derrubar a tensão abaixo de 5 V e desligar a T-A7670E; o PWR-02 mede isso na bancada, e baixar `RFID_TX_POWER_DBM` é a primeira saída se falhar.
- Sem caixa na spec (decisão do usuário): chuva e poeira nas placas e nos bornes ficam por conta da instalação.
- A doc da LilyGO não lista os pinos do header um a um; a pinagem nova vem dos pinos que a SimShield usa e é conferida com multímetro antes de ligar.
- O GPIO 12 é pino de strapping: nada externo pode puxá-lo para HIGH no boot, senão a flash entra em 1,8 V e a placa não liga.
- Módulo ZS-042: o circuito de carga estraga uma CR2032 comum e sai na montagem.
- Viagens na fila têm o epoch gravado (STO-06), então saem com a hora real na manhã seguinte. Só uma viagem gravada sem hora (DS3231 nunca ajustado e sem NTP) vai com a data de 1970 (STO-05).
- A API aceita a data de 1970 na validação do campo. Uma regra que compare a data com hoje só aparece ao enviar uma viagem real; a bancada confere.
- Se o leitor falhar, todas as viagens saem como "sem tag" com 1 passageiro. O total de cada tipo na página (CFG-14) e `rfid: reader silent` mostram a falha.
- Um corte falso na partida (alguém passando na frente do feixe) abre uma viagem e bloqueia outras até `TRIP_TIMEOUT_MS` (DEP-03). Sem chegada, ela não é enviada; quanto maior o timeout, maior o bloqueio.
- Com `TRIP_TIMEOUT_MS` em 20 s, uma descida mais longa é perdida. O valor é ajustado nas duas placas na instalação, antes da primeira descida real.
- O R200 anuncia 0–5 m; com a antena de 4 dBi o alcance real em capacete deve ficar em 1–3 m. A antena precisa ficar a até ~2 m dos capacetes.
- O protocolo serial do R200 vem de fontes de terceiros; o parser só fica certo depois de conferido com o módulo na bancada.
- Parar de contar com a fila cheia contradiz "nunca perder contagem" do `copilot-instructions.md`; decisão do usuário. ~1,5 MB de LittleFS ≈ 15 mil viagens.
- Heartbeat com a placa desligada: a API registra ausência toda noite (decisão de 2026-11-09).

## Sources

- Revisão geral de 2026-12-17: "vamos refazer uma analise de tudo que foi implementado até agora nas specs ... lembrando que uma delas é uma lilygo ttgo a7670E onde não vamos utilizar o 4G"; "pode apagar a spec sobre energia-solar"; "ok tudo certo o modulo é o ds3231"; "chip de memoria é AT24C32"; "distancia é de 350 metros, nao incluir protecao nem capacitor nem caixa"; "eu preciso que esse portal de configuração esteja disponivel nos dois esp32"; "o portal precisa configurar os parametros e principalmente a conexao com a wifi ... parecido quando a gente configura um roteador colocando o SSID da rede e senha"; "tudo ok valide as specs e pare" (CFG-01..13); "interruptor manual, conversor vou usar o que eu comprei que enviei a foto, eu vou usar a antena de mola mesmo a que vem nele pequena tem problema? não vou incluir fusivel a fotocelula fica depois do freio" - pinagem, BEAM-01..03, LORA-06, CLK-01..03, PWR-01..06, SYNC-13, STO-06, EDGE-04.
- Anúncio Snvi "Módulo Conversor DC-DC 24V 12V para 5V 5A Step Down Buck com Regulador USB Ajustável Substitui Módulo de Carregamento LM2596" (print enviado em 2026-12-17) - non-binding - referência de hardware, não é tela.
- Anúncio "DC12-24V kit sensor infravermelho para abridor de portão ao ar livre fotocélula ir feixe" (Scimagic-RC, print enviado em 2026-12-17) - non-binding - referência de hardware, não é tela.
- LilyGO-T-A76XX: `examples/ATdebug/utilities.h` (bloco `LILYGO_T_A7670`: modem em 4/5/25/26/27/33, POWERON 12, SD em 2/13/14/15, ADC 35/36, SimShield em 18/19/23/32/15/34/39/13/14/21/22) e `docs/en/esp32/a7670-esp32/README.MD` (VBUS 5 V máximo, picos de 2 A, não ligar nada no GPIO 4 e 5, usar cabo USB-A para USB-C) - pinagem e PWR-01/02/06.
- Aditivo do usuário de 2026-11-09 (alimentação única de 12 V e conversor 12→5 V) - PWR-01, janela de operação.
- Pedido do usuário, com o contrato da API (`POST /tirolesa/trips`, `POST /tirolesa/devices/heartbeat`, header `X-Device-Key`).
- Respostas do usuário às rodadas de perguntas (concorrência, timeout, hora, armazenamento, pastas) e: "retire o dashboard do escopo ele é pra ficar fora do escopo mesmo".
- Fotos do pedido (LilyGO T-A7670E, Ra-01 SX1278 433 MHz, ESP32 DevKit) - non-binding - referência de hardware, não são telas.
- Anúncio AliExpress "Módulo Leitor RFID UHF R200 com Antena", YANPODO, variante "board-4dbi antenna" - non-binding - referência de hardware, não é tela.
- Aditivo do usuário de 2026-12-18 (viagens com e sem tag, hora não registrada, ausência de heartbeat, timeout pelo portal, medições e janela das tags; palavras em `context.md`) - RFID-02, RFID-05, RFID-06, RFID-09, RFID-10, STO-05, CFG-14, CFG-15, HB-01..10, CAL-01..06.
- Aditivo do usuário de 2026-12-18 (canais do R200 na faixa brasileira) e `R200 user protocol V2.3.3.pdf`, seções 14 e 17 (`CH_Index = (f − 902,25 MHz) / 0,5 MHz`; comando `A9`) - RFID-11, RFID-12.
- Aditivos de 2026-11-05 (tags RFID), 2026-11-06 (T-A7670E só Wi-Fi, heartbeat de 5 min, token `X-Device-Key`).

---

## Success Criteria

- [ ] Em teste de bancada com o Wi-Fi desligado por 1 h e 50 viagens, as 50 chegam à API em até 5 min após religar o Wi-Fi.
- [ ] Em 20 descidas de bancada com 2 capacetes, `passengers` = 2 em pelo menos 19.
- [ ] Zero viagens duplicadas na API após reenvios LoRa e HTTP.
- [ ] Viagens gravadas antes de desligar a partida no interruptor saem com a hora real no dia seguinte.
- [ ] Em 20 descidas reais, a chegada registra as 20 passagens pelo feixe depois do freio.
- [ ] O enlace LoRa com a antena de mola entrega `DEPART` e `ARRIVED` em 20 de 20 descidas reais.
- [ ] Pelo celular, o SSID e o `BEAM_DEBOUNCE_MS` das duas placas mudam pela página, sem regravar o firmware, e a contagem não para durante o uso do portal.
