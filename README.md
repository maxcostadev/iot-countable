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
| `RFID_WINDOW_MS` | partida | janela das tags antes e depois do corte, 500 a 5000 (2000) |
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

Compilar o firmware não precisa de Node: a interface do portal já vem gerada em `src/portal.html.gz`. As conferências dela estão em [Alterar a interface do portal](#alterar-a-interface-do-portal).

Para gravar, ligue a placa ao computador pelo cabo USB (USB-C na T-A7670E, micro-USB no DevKit), com **nada ligado no GPIO 12**: ele é lido no boot e um nível errado impede a placa de iniciar.

```bash
pio run -d firmware/departure-ta7670e -e t-a7670e -t upload
pio device monitor -d firmware/departure-ta7670e

pio run -d firmware/arrival-devkit -e esp32dev -t upload
pio device monitor -d firmware/arrival-devkit
```

## Portal de configuração

As duas placas têm o mesmo portal, como um roteador. Ele abre no celular ou no computador, sem internet.

1. No celular, entre na rede `<DEVICE_ID>-setup` com a `AP_PASSWORD`.
2. Abra `http://192.168.4.1`. Na tela de login, entre com `PORTAL_USER` e `PORTAL_PASSWORD`.
3. Na aba **Configurações**, informe o nome e a senha da rede Wi-Fi do local e toque em **Salvar e conectar**. A conexão começa na hora.

Depois de conectada, o portal também abre pelo IP da placa na rede do local. A rede própria continua ligada. Se a rede do local não conectar em 30 s, há nova tentativa a cada 5 min.

### Abas

| Aba | O que tem |
|---|---|
| **Início** | se a placa está conectada, a rede e o IP; na partida, a hora, a fila, a última viagem, os totais com e sem tag, o leitor, o sinal LoRa e o aviso `Sem contato com a API`; na chegada, o sinal LoRa e o último corte |
| **Medições** | os valores para calibrar (abaixo) |
| **Configurações** | a rede Wi-Fi do local, os ajustes e o botão **Reiniciar a placa** |
| **Histórico** | os últimos 20 eventos, com a mensagem do log e uma frase; na partida, também as ausências |

Os dados se atualizam a cada 2 s, sem recarregar a página. Se a placa para de responder, a tela mantém os últimos dados e mostra `A placa não está respondendo`.

### Login

Há **um acesso por vez**: quem entra encerra o acesso anterior. Ele termina no botão **Sair**, quando a placa reinicia ou depois de 30 min sem nenhum request. Com a página aberta e visível, a própria atualização mantém o acesso.

### Ajustes e reinício

Na aba Configurações ficam o nome da placa (`DEVICE_ID`), o código do par de placas (`NETWORK_ID`), o tempo máximo da viagem, a janela de agrupamento, o menor corte que conta, a potência do leitor e a janela das tags (`rfid_window_ms`, só na partida), o usuário, a senha do portal e a senha da rede própria. Senha em branco mantém a atual. Um valor fora da faixa marca o campo, e nada é salvo.

Esses valores **só valem depois de reiniciar**. Enquanto algum ajuste salvo não está em uso, a aba mostra `Falta reiniciar`. O botão **Reiniciar** pede confirmação: a contagem para por alguns segundos e uma viagem em andamento é perdida; a fila fica guardada. Quando a placa volta, o portal pede o login de novo. `API_BASE_URL` e `API_DEVICE_KEY` só mudam regravando o firmware.

O que é salvo no portal tem prioridade sobre o `config.h`. Para voltar aos padrões do `config.h`, segure o botão **BOOT por 10 s** com a placa ligada. A fila de viagens não é apagada.

O portal usa HTTP sem certificado. Quem protege a senha é a criptografia da rede Wi-Fi.

## Operação diária

Ligue o interruptor das duas placas na abertura e desligue no fim do dia. Viagens que ficaram na fila são enviadas quando houver rede, com a hora real. Uma viagem cuja hora não pode ser convertida (sem DS3231 válido e sem internet desde que a placa ligou, ou gravada num boot anterior sem hora) sai com `start` em `1970-01-01T00:00:00-03:00` e `end` igual a esse valor mais a duração da viagem (90 s = `1970-01-01T00:01:30-03:00`).

Há dois tipos de viagem. Com capacete lido, a viagem leva as tags e `"identified":true`. Sem nenhuma tag na janela, ou com o leitor mudo, ela é gravada e enviada com `"passengers":1` e `"identified":false`, e o log registra `trip without tag`. Os dois totais aparecem na aba Início da partida.

A API recebe `POST /tirolesa/devices/heartbeat` a cada 5 min e `POST /tirolesa/trips`:

```json
{"id":"<uuid>","start":"2026-11-05T14:00:00-03:00","end":"2026-11-05T14:00:31-03:00",
 "passengers":2,"identified":true}
```

Uma resposta 400 ou 422 da API tira a viagem da fila: ela fica em `deadletter` na placa e não é reenviada.

### Ausências de heartbeat

Se passam 5 min sem heartbeat aceito pela API, a partida registra uma ausência: início, fim (`em andamento` enquanto dura), duração e motivo (`sem Wi-Fi`, `sem resposta da API`, `API respondeu <status>` ou `API não configurada`). A aba Histórico da partida lista as ausências da mais recente para a mais antiga, ou `Nenhuma ausência registrada`. As 50 mais recentes ficam gravadas e sobrevivem ao interruptor. Sem hora válida o início aparece como `sem hora`.

## Calibração no local

A aba **Medições** mostra os valores ao vivo, atualizados a cada 2 s. Nada é gravado: os valores valem desde que a placa ligou, e `sem medição` aparece enquanto um deles não existe.

| Medição | Placas | Ajusta |
|---|---|---|
| Última viagem, em segundos (ex.: `31,4 s`) | partida | `Tempo máximo da viagem` |
| Últimos 5 cortes do feixe, em ms, com `contou` ou `não contou` | as duas | `Menor corte que conta` e `Janela de agrupamento` |
| Últimas 5 tags lidas, com o EPC e há quantos segundos | partida | `Janela das tags` e a potência do leitor |
| Leitor `respondendo` ou `sem resposta` | partida | fiação e alimentação do R200 |
| Sinal LoRa em dBm e há quantos segundos | as duas | antena e distância |

Ordem sugerida na instalação:

1. **Tempo máximo.** Nas duas placas, comece com `Tempo máximo da viagem` em 600000 ms (portal, depois reiniciar). Uma viagem acima do tempo máximo não é medida; com 600000 ms nenhuma é cortada.
2. Faça algumas descidas e leia a duração da última viagem na partida. Depois reduza o tempo máximo para um pouco acima da maior duração, nas duas placas.
3. Corte o feixe a mão e veja os cortes: os que não contaram e foram reais pedem `Menor corte que conta` menor; os falsos pedem maior.
4. Passe um capacete pela partida e confira as tags lidas e o leitor. Se faltam tags, aumente a `Janela das tags`; se entram tags de outras pessoas, reduza.
5. Confira o sinal LoRa de cada lado com as placas nos pontos finais.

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
- [ ] Ao ligar a partida pelo interruptor, o log mostra `rfid: channels set`, não mostra `rfid: invalid command`, e uma tag na antena é lida.
- [ ] Um EPC lido pelo sistema confere com a etiqueta.
- [ ] O alcance do LoRa cobre os 350 m entre partida e chegada.

## Problemas, pelo log

O log aparece no monitor serial (115200) e os últimos 20 eventos aparecem na aba Histórico do portal.

| Mensagem | O que fazer |
|---|---|
| `lora: begin failed` | Confira a fiação SPI, o 3V3 e o GND do Ra-01 |
| `lora: no ack` | A outra placa não respondeu: veja se está ligada, o `NETWORK_ID`, a antena e a distância |
| `orphan arrival` | Corte na chegada sem viagem aberta: passagem sem lançamento, ou o `DEPART` não chegou |
| `arrival timeout`, `departure incomplete: trip timeout` | A viagem passou de `TRIP_TIMEOUT_MS`; aumente o tempo se a descida for mais longa |
| `departure ignored: trip open` | Novo corte na partida antes de a viagem anterior terminar |
| `rfid: reader silent` | Confira os 5 V do R200 e os fios nos GPIOs 13 e 14 |
| `rfid: channels set` | Normal ao ligar: o leitor aceitou a lista de canais que exclui 907,5–915 MHz, trecho fora da faixa brasileira |
| `rfid: invalid command` | O leitor recusou um comando: anote o modelo do leitor. Se `rfid: channels set` não aparece, ele está usando também 907,5–915 MHz |
| `trip without tag` | Viagem concluída sem tag: veja as tags lidas e o leitor na aba Medições, a `Janela das tags` e a potência |
| `heartbeat log: unreadable file ignored` | O arquivo de ausências estava ilegível e foi ignorado; o registro recomeça vazio |
| `heartbeat log: write failed` | A ausência não foi gravada no sistema de arquivos; ela continua no portal até reiniciar |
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

`lib/core/` de cada placa é C++ sem Arduino e tem testes em `test/`. `src/` tem os adaptadores de hardware e o `main.cpp`. Arquivos comuns às duas placas são copiados sem alteração e conferidos por `scripts/check-shared-copies.sh`. A especificação e o design estão em `.specs/features/tirolesa-trips/`; os do portal, em `.specs/features/portal-ui/`.

### Alterar a interface do portal

A interface é um projeto Preact em `portal-ui/` (Node 20 ou mais novo). A placa só responde JSON em `/api/*`.

```bash
cd portal-ui
npm ci
npx playwright install chromium     # uma vez
npm run mock                        # placa simulada em http://127.0.0.1:4173 (admin / senha-exemplo)
npx vitest run                      # testes dos componentes
npx playwright test                 # testes no navegador
npm run build                       # gera portal.html.gz nas duas placas
cd .. && bash scripts/check-portal-page.sh
```

A placa simulada serve a página gerada: depois de mudar o código, rode `npm run build` e recarregue. As opções `--arrival`, `--offline`, `--down` e `--fail-save` simulam a chegada e as falhas (`npm run mock -- --offline`). Versione o `portal.html.gz` junto com o código: o CI recusa uma página diferente do código-fonte, e ela precisa ter no máximo 40960 bytes.

## Licença

Veja [LICENSE](LICENSE).
