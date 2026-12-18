# Contador de viagens da tirolesa

Cada lançamento da tirolesa vira um registro com hora de saída, hora de chegada e os capacetes que estavam na cadeira. O registro é enviado a uma API externa pelo Wi-Fi da partida. Falta de internet ou de API não atrapalha a contagem: as viagens ficam numa fila na placa e saem depois.

São duas placas, cada uma com o próprio projeto PlatformIO:

| Placa | Pasta | Faz |
|---|---|---|
| Partida: LilyGO T-A7670E | `firmware/departure-ta7670e/` | fotocélula, leitor RFID, LoRa, relógio, fila e envio à API |
| Chegada: ESP32 DevKit (ESP32-WROOM-32) | `firmware/arrival-devkit/` | fotocélula e LoRa |

A placa da partida é usada só pelo Wi-Fi. O modem celular dela fica desligado (GPIO 12 em LOW).

> O firmware tem testes no computador, mas a montagem ainda não foi conferida em bancada. Faça a [conferência na bancada](#conferência-na-bancada) antes de instalar.

## Componentes

| Item | Partida | Chegada |
|---|---|---|
| Placa | LilyGO T-A7670E | ESP32 DevKit |
| Rádio LoRa Ra-01 (SX1278, 433 MHz) com a antena de mola | 1 | 1 |
| Fotocélula de feixe direto, 12–24 V, saída em contato seco (kit de portão) | 1 | 1 |
| Conversor Snvi 12 V → 5 V, 5 A, com saída USB | 1 | 1 |
| Interruptor manual no positivo de 12 V | 1 | 1 |
| Resistores de 10 kΩ (2) e capacitor de 100 nF (1) para a fotocélula | 1 jogo | 1 jogo |
| Leitor UHF R200 com antena cerâmica | 1 | - |
| Relógio DS3231, módulo ZS-042, com bateria CR2032 | 1 | - |
| Cabo | USB-A / USB-C curto | USB-A / micro-USB |

A fonte de 12 V (12,0 V a 14,6 V) fica fora deste repositório.

## Fiação

### Energia (nas duas placas)

```
12 V (+) -> interruptor -> emissor da fotocélula
                        -> receptor da fotocélula
                        -> entrada do conversor 12 V -> 5 V

conversor, saída USB-A -> cabo -> placa
conversor, bornes 5 V  -> R200 (só na partida)
```

Una os GNDs do conversor, da placa, do R200 e o COM da fotocélula. Não alimente nada pelo pino 3V3 além do LoRa e do DS3231. Se o conversor tiver ajuste de saída, deixe em 5,1 V: a T-A7670E desliga abaixo de 5 V.

### Sinais, pino a pino

| Sinal | GPIO na partida | GPIO na chegada |
|---|---|---|
| LoRa SCK | 18 | 18 |
| LoRa MISO | 19 | 19 |
| LoRa MOSI | 23 | 23 |
| LoRa NSS | 32 | 32 |
| LoRa RST | 15 | 15 |
| LoRa DIO0 | 39 | 39 |
| LoRa VCC / GND | 3V3 / GND | 3V3 / GND |
| Fotocélula (contato NC) | 34 | 34 |
| Botão BOOT (já na placa) | 0 | 0 |
| DS3231 SDA | 21 | - |
| DS3231 SCL | 22 | - |
| DS3231 VCC / GND | 3V3 / GND | - |
| R200 TX -> placa (RX2) | 13 | - |
| R200 RX <- placa (TX2) | 14 | - |
| Desliga o modem e o SD | 12 (o firmware mantém em LOW) | não usar |

Na partida, não ligue nada nos GPIOs 2, 4, 5, 25, 26, 27, 33, 35 e 36, nem no GPIO 12. Não use cartão SD.

### Fotocélula

```
3V3 --[10 kΩ]--+--[10 kΩ]--+---- GPIO 34
               |           |
          NC do receptor  [100 nF]
                           |
COM do receptor ---------- GND
```

O pull-up externo de 10 kΩ é obrigatório: o GPIO 34 não tem pull-up interno e, sem ele, o pino flutua e conta viagens falsas. Feixe livre deixa o contato fechado (LOW); feixe cortado abre o contato (HIGH).

Na chegada, a fotocélula fica depois do freio.

### DS3231 (ZS-042)

Antes de colocar a CR2032, **retire o resistor de 200 Ω (ou o diodo) do circuito de carga** ao lado do suporte da bateria. A CR2032 não é recarregável e o módulo tenta carregá-la.

## Configuração (`config.h`)

Cada pasta tem um `include/config.example.h`. Copie para `include/config.h`, que fica fora do git:

```bash
cp firmware/departure-ta7670e/include/config.example.h firmware/departure-ta7670e/include/config.h
cp firmware/arrival-devkit/include/config.example.h firmware/arrival-devkit/include/config.h
```

| Constante | Placas | O que é |
|---|---|---|
| `DEVICE_ID` | as duas | 1 a 24 caracteres: `a-z`, `0-9` e `-` |
| `AP_PASSWORD` | as duas | senha da rede própria, 8 a 63 caracteres |
| `PORTAL_USER`, `PORTAL_PASSWORD` | as duas | login da página |
| `NETWORK_ID` | as duas | 1 a 65535, **igual nas duas placas** |
| `TRIP_TIMEOUT_MS` | as duas | tempo máximo de uma viagem (20000) |
| `GROUP_WINDOW_MS` | as duas | cortes nessa janela são o mesmo lançamento (3000) |
| `BEAM_DEBOUNCE_MS` | as duas | menor corte que conta (50) |
| `API_BASE_URL` | partida | endereço da API, com `https://` e sem barra no fim |
| `API_DEVICE_KEY` | partida | token enviado no header `X-Device-Key`; com o placeholder, nada é enviado |
| `API_ROOT_CA` | partida | certificado da CA raiz da API, em PEM |
| `RFID_TX_POWER_DBM` | partida | potência do leitor, 15 a 26 |
| `MAX_QUEUED_TRIPS` | partida | limite da fila (10000) |

**Troque `AP_PASSWORD` e `PORTAL_PASSWORD` antes de instalar.** O valor de exemplo (`troque-esta-senha`) é público: a rede própria fica sempre ligada e quem souber a senha abre a página.

## Compilar, testar e gravar

Requer o [PlatformIO](https://platformio.org/). Estes são os comandos de conferência do projeto:

```bash
pio run -d firmware/departure-ta7670e -e t-a7670e
pio run -d firmware/arrival-devkit -e esp32dev
pio test -d firmware/departure-ta7670e -e native
pio test -d firmware/arrival-devkit -e native
bash scripts/check-shared-copies.sh
bash scripts/check-arrival-no-api.sh
```

Para gravar, ligue a placa ao computador pelo cabo USB (USB-C na T-A7670E, micro-USB no DevKit), com **nada ligado no GPIO 12**: ele é lido no boot e um nível errado impede a placa de iniciar.

```bash
pio run -d firmware/departure-ta7670e -e t-a7670e -t upload
pio device monitor -d firmware/departure-ta7670e

pio run -d firmware/arrival-devkit -e esp32dev -t upload
pio device monitor -d firmware/arrival-devkit
```

## Portal de configuração

As duas placas têm uma página de configuração, como um roteador.

1. No celular, entre na rede `<DEVICE_ID>-setup` com a `AP_PASSWORD`.
2. Abra `http://192.168.4.1` e faça login com `PORTAL_USER` e `PORTAL_PASSWORD`.
3. Informe o nome (SSID) e a senha da rede Wi-Fi do local. A conexão começa na hora.

Depois de conectada, a página também abre pelo IP da placa na rede do local. A rede própria continua ligada. Se a rede do local não conectar em 30 s, há nova tentativa a cada 5 min.

A página mostra a rede, o IP e os últimos 20 eventos; na partida, também a hora e o tamanho da fila. Ela permite mudar `DEVICE_ID`, `NETWORK_ID`, os três tempos, a potência do leitor (partida), o login e a senha da rede própria. Esses valores **só valem depois de reiniciar** (há um botão na página). `API_BASE_URL` e `API_DEVICE_KEY` só mudam regravando o firmware.

O que é salvo na página tem prioridade sobre o `config.h`. Para voltar aos padrões do `config.h`, segure o botão **BOOT por 10 s** com a placa ligada. A fila de viagens não é apagada.

A página usa HTTP sem certificado. Quem protege a senha é a criptografia da rede Wi-Fi.

## Operação diária

Ligue o interruptor das duas placas na abertura e desligue no fim do dia. Viagens que ficaram na fila são enviadas quando houver rede, com a hora real. Uma viagem sem hora conhecida (sem DS3231 válido e sem internet desde que a placa ligou) sai com `0000-00-00T00:00:00-03:00` no campo que não pôde ser calculado.

A API recebe `POST /tirolesa/devices/heartbeat` a cada 5 min e `POST /tirolesa/trips`:

```json
{"id":"<uuid>","start":"2026-11-05T14:00:00-03:00","end":"2026-11-05T14:00:31-03:00",
 "passengers":2}
```

A API recusa com 422 uma viagem com `passengers` 0 (nenhum capacete lido) ou com hora zerada. Essa viagem sai da fila, fica em `deadletter` na placa e não é reenviada.

A fila para de aceitar viagens ao chegar em `MAX_QUEUED_TRIPS` ou com menos de 64 KB livres. A área de dados tem cerca de 1,4 MB, então o espaço acaba antes de 10000 viagens: a estimativa, ainda não medida, é de algumas centenas quando todas levam várias tags.

## Conferência na bancada

- [ ] Ao ligar, o serial das duas mostra `boot: reason=` (na partida, também `bootId=`, que aumenta a cada vez).
- [ ] As duas mostram `lora: begin ok` e uma viagem completa termina em `trip stored` na partida.
- [ ] Cortar o feixe mostra `beam` nas duas.
- [ ] Na partida, `beam` e `lora tx DEPART` ficam a menos de 50 ms um do outro, mesmo com a API inacessível (durante `net: heartbeat`).
- [ ] A rede `<DEVICE_ID>-setup` continua visível com a placa conectada ao roteador.
- [ ] Com o R200 lendo tags em 26 dBm, o 5 V na entrada da T-A7670E fica entre 5,0 e 5,25 V.
- [ ] O GPIO 12 fica em 0 V e o LED do modem apagado.
- [ ] O interruptor desligado apaga emissor, receptor e conversor.
- [ ] Um EPC lido pelo sistema confere com a etiqueta.
- [ ] O alcance do LoRa cobre os 350 m entre partida e chegada.

## Problemas, pelo log

O log aparece no monitor serial (115200) e os últimos 20 eventos aparecem na página.

| Mensagem | O que fazer |
|---|---|
| `lora: begin failed` | Confira a fiação SPI, o 3V3 e o GND do Ra-01 |
| `lora: no ack` | A outra placa não respondeu: veja se está ligada, o `NETWORK_ID`, a antena e a distância |
| `orphan arrival` | Corte na chegada sem viagem aberta: passagem sem lançamento, ou o `DEPART` não chegou |
| `arrival timeout`, `departure incomplete: trip timeout` | A viagem passou de `TRIP_TIMEOUT_MS`; aumente o tempo se a descida for mais longa |
| `departure ignored: trip open` | Novo corte na partida antes de a viagem anterior terminar |
| `rfid: reader silent` | Confira os 5 V do R200 e os fios nos GPIOs 13 e 14 |
| `rfid: invalid command` | O leitor recusou um comando: anote o modelo do leitor |
| `rfid: tag overflow` | Mais de 2 tags na janela (o registro guarda as 2 primeiras); reduza `RFID_TX_POWER_DBM` |
| `rtc: not found` | DS3231 sem resposta: confira SDA 21, SCL 22 e a alimentação |
| `rtc: time invalid` | O relógio perdeu a hora (troque a CR2032); o NTP acerta quando houver internet |
| `config: API_DEVICE_KEY missing` | Preencha o token no `config.h` e regrave |
| `config: API_BASE_URL must be https` | Corrija o endereço no `config.h` e regrave |
| `tls: verify failed` | A `API_ROOT_CA` não confere com o servidor |
| `net: heartbeat failed`, `net: trip send failed` | Sem internet ou API fora; as viagens ficam na fila |
| `sync: trip rejected, moved to deadletter` | A API respondeu 400 ou 422; confira o contrato da API |
| `storage full` | Fila cheia: restabeleça a internet; novas partidas não são contadas |
| `storage formatted` | A área de dados não montou e foi formatada; a fila anterior se perdeu |
| `storage: write failed`, `storage: unavailable` | Falha no sistema de arquivos; a viagem não foi gravada |
| `wifi: ap failed` | A rede própria não subiu: confira a `AP_PASSWORD` (8 a 63 caracteres) |

Se cortes reais não são contados, reduza `BEAM_DEBOUNCE_MS`. Se há contagens falsas, confira o pull-up de 10 kΩ e aumente o valor.

## Desenvolvimento

`lib/core/` de cada placa é C++ sem Arduino e tem testes em `test/`. `src/` tem os adaptadores de hardware e o `main.cpp`. Arquivos comuns às duas placas são copiados sem alteração e conferidos por `scripts/check-shared-copies.sh`. A especificação e o design estão em `.specs/features/tirolesa-trips/`.

## Licença

Veja [LICENSE](LICENSE).
