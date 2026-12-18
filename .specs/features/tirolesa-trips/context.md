# Tirolesa Trips Context

**Gathered:** 2026-11-05
**Spec:** `.specs/features/tirolesa-trips/spec.md`
**Status:** Spec revisão 6 aprovada em 2026-12-17 (usuário: "pode implementar o que ta na spec"); aditivos até 2026-12-17 no fim do arquivo

---

## Feature Boundary

Dois firmwares independentes: partida na LilyGO T-A7670E (ESP32-WROVER-E, só Wi-Fi, chip 4G sem alimentação) com feixe IR, LoRa, leitor RFID, Wi-Fi, fila durável e sincronização com a API; chegada em ESP32 DevKit comum com feixe IR, LoRa e Wi-Fi só para acertar o DS3231. As duas placas cortam o próprio 12 V às 18h e religam às 8h pelo alarme do DS3231. Sem painel web e sem 4G.

---

## Implementation Decisions

### Registro e concorrência
- 1 registro por lançamento (cadeira). O número de pessoas vem das tags RFID (ver "Tags RFID nos capacetes").
- Janela de agrupamento de 3000 ms nos dois feixes.
- Uma viagem aberta por vez; partida com viagem aberta e chegada sem viagem aberta são ignoradas e logadas.

### Timeout
- `TRIP_TIMEOUT_MS` = 20 s (bancada), configurável; estouro vira viagem incompleta só no log local.

### Hora
- Só hora da rede, sem RTC. Sem hora válida guarda `millis` + id do boot e converte depois.
- Campo não conversível (outro boot ou sem hora na rodada) vai como `0000-00-00T00:00:00-03:00`; a API identifica e corrige. Só o campo afetado é zerado. Usuário: "mande uma string no mesmo formato necessario so que preenchida com 000000000 isso fará a API externa identificar esse erro e ela mesma fará o update desse registro".

### Armazenamento
- Fila cheia: para de contar e loga.

### Estrutura
- `firmware/departure-ta7670e/` e `firmware/arrival-devkit/`, projetos PlatformIO separados; firmware antigo da raiz será apagado.

### Alimentação 12 V (aditivo 2026-11-09)
- Entrada única de 12 V (faixa 12,0 V a 14,6 V; unificada com a chegada em 2026-11-13). O projeto de energia gera só os 12 V. Usuário: "precisamos apenas alimentar uma fonte de 12v, se necessario o proprio projeto de energia pode gerar apenas os 12v necessarios".
- Sensor IR e conversor DC-DC 12→5 V na mesma fonte de 12 V. ESP32 e R200 saem do 5 V do conversor. Usuário: "quero aproveitar a mesma fonte dos infra vermelhos para alimentar a nossa placa esp32".
- Operação 8h–18h (decisão de 2026-11-13, substitui 7h–19h). Usuário: "a tirolesa não funcionará a noite so apenas das 7h da manha as 19h".
- Respostas de 2026-11-09: fora da janela, placa desligada ("Desligar tudo"); hora só NTP, sem RTC (recomendação do DS3231 recusada); conversor XL4016 8 A em 5,0 V; chegada com projeto solar próprio, fora desta spec. Usuário: "A Energia própria é só na saida, na chegada teremos que adicionar um projeto de energia independente com placa solar".
- Resposta à pergunta 6 (2026-11-09): "A placa corta o próprio 12 V com MOSFET e acorda por alarme do DS3231". Conflito a confirmar: o DS3231 exige RTC, o que reverte "Só NTP"; e a ESP32 não religa o próprio 12 V depois de cortado, então o alarme do DS3231 precisa acionar um circuito de chaveamento sempre ligado (bateria de backup no RTC).
- Decisão de 2026-11-09: sem campo `event` e sem validação da API. A placa não avisa o desligamento; desliga às 18h e religa às 8h pelo alarme do DS3231 (janela alterada em 2026-11-13). Consequência aceita: a API registra ausência no heartbeat todas as noites.

### Painel web
- Fora do escopo. Usuário: "retire o dashboard do escopo ele é pra ficar fora do escopo mesmo".

---

### API e protocolo
- HTTPS em produção (usuário: protocol=HTTPS).
- 409 = entregue, apaga da fila (usuário confirmou).
- 400/422 = `deadletter`, segue a fila (usuário confirmou).
- Header do protocolo LoRa copiado nas duas pastas com o mesmo teste de vetores (usuário confirmou).

### Tags RFID nos capacetes (aditivo 2026-11-05)
- Pedido do usuário: "vamos adicionar na spec a utilização das tags para identificar mais de uma pessoa na mesma cadeira da tirolesa ... leitor de curto alcance RFID (5 - 10m) + tags RFIDs que podemos por nos capacetes".
- Payload: uma viagem por cadeira, com `"passengers": N` e `"tags": [EPCs]` no mesmo JSON (usuário: payload=one_trip_tags).
- Feixe cortado sem tag lida: envia `"passengers": 0` e `"tags": []`, e a API decide (usuário: no_tag=count_zero).
- Leitor só na partida (usuário: where=departure).
- Janela de leitura: de 2 s antes até 2 s depois do corte do feixe (usuário: window=pm2).
- Faixa do leitor: ver "Placas e conectividade" (UHF intermediário).

### Placas e conectividade (aditivo 2026-11-05)
- As duas placas passam a ser ESP32 DevKit comum; a LilyGO T-A7670E e o 4G saem do escopo. Internet só na partida, via Wi-Fi. Usuário: "agora as duas placas ambas serão igualmente ESP32 dev kit comum e a conexão com a internet será via wifi apenas na do ponto de partida, não precisamentos mais usar a A7670".
- Wi-Fi: portal de configuração (WiFiManager) quando não conecta (usuário: wifi_cfg=portal).
- Wi-Fi caído: após 5 rodadas seguidas com falha, desliga e religa o Wi-Fi; substitui o reinício do modem (usuário: wifi_fail=reconnect).
- Hora: só NTP pelo Wi-Fi, sem RTC; a regra das horas zeradas fica como está (usuário, após esclarecimento: rtc=ntp_only; "sobre o item 2 mantem como ta").
- Leitor RFID: UHF EPC Gen2 intermediário, antena integrada, RS485/RS232, 12 V, leitura sem encostar (usuário: tier=uhf_mid, após saber que o RDM6300 lê a 2-5 cm e não 2-5 m).
- Modelo do leitor: YANPODO "Módulo Leitor RFID UHF R200 com Antena", variante "board-4dbi antenna" (chip R200, USB + UART TTL, 15–26 dBm, 860–960 MHz, antena cerâmica 4 dBi por SMA, alcance anunciado 0–5 m). Substitui o tier=uhf_mid. Usuário: "coloque na spec esse modelo de leitor de RFID" (com print do anúncio, R$ 315,71).

### Placas e pinagem (aditivo 2026-11-06)
- Partida volta a ser a LilyGO T-A7670E, usada só pelo Wi-Fi. Usuário: "eu ainda pretendo usar o Wifi da mesma placa LILYGO T-A7670E inicialmente dita que iria usar". Supera o aditivo de 2026-11-05 quanto às placas.
- Chegada continua em ESP32 DevKit comum.
- Pastas: `firmware/departure-ta7670e/` e `firmware/arrival-devkit/`. Usuário: "aquela divisão de pastas ainda vamos manter".
- Chip 4G: sem alimentação e sem comandos AT no firmware (resposta do formulário: `modem_powered_off=true`).
- R200 na partida: RX2 = GPIO 25, TX2 = GPIO 33 (resposta do formulário: `r200_pins=25/33`). Na T-A7670E (ESP32-WROVER-E) os GPIO 16/17 são da PSRAM.
- Pinos do modem reaproveitados para LoRa e sensor com o modem desligado (resposta do formulário: `reuse_modem_pins=true`). Confirmar na bancada antes de fechar a fiação.

### Token de autenticação da API (aditivo 2026-11-06)
- Cada request à API (heartbeat e trips) leva o header `X-Device-Key` com o valor da constante `API_DEVICE_KEY` do `config.h`. Usuário: "não esqueça que teremos que enviar junto a requesição um token de autenticação que ficara guardando em uma constante no arquivo de config assim toda vida que enviar para a api a requisição ela ira se autenticar com esse token string".
- O token fica fora do git: `config.h` vai para o `.gitignore` na fase Base e o `config.example.h` traz só o placeholder (SYNC-11).
- Em aberto: o comportamento com token vazio ou placeholder não foi definido; confirmar com o usuário antes do Design.

### Heartbeat a cada 5 min (aditivo 2026-11-06)
- O heartbeat sai a cada 5 min contados do último envio, com a fila vazia ou não (SYNC-12). Antes ele só saía junto com uma rodada de envio de viagens. Usuário: "a cada 5 minutos nos fazemos uma requisição para o heartbeat para dizer que estamos ativos".
- A API guarda o aviso de ausência quando passam mais de 5 min sem heartbeat. O firmware não guarda nada sobre isso. Usuário: "se houver ausencia dentro desse tempo ela irá guardar esse registro para avisar que do nosso lado estamos sem internet ou que houve algum problema".
- Em aberto: a tolerância da API antes de marcar a ausência, e se o heartbeat deve levar algum dado (versão, tamanho da fila). Confirmar com o usuário.

### Tag dos capacetes (2026-11-06)
- Leitor da partida: YANPODO R200 UHF, já no spec (premissa "Leitor RFID" e tabela de hardware).
- Tag: UHF EPC Gen2 (inlay Alien Higgs-9 ou Impinj Monza), como está no spec. Usuário escolheu essa opção no formulário, depois de receber a imagem de tags NFC NTAG213 13,56 MHz, que o R200 não lê. Nenhuma alteração no spec.
- Etiqueta FT-D40 (patrulha UHF, 860–960 MHz, ISO18000-6C, IP55, adesivo 3M) analisada. Usuário decidiu: "Não, manter o inlay Alien Higgs-9 ou Monza". Nenhuma alteração no spec.

### Revisão geral antes da gravação (aditivo 2026-12-17)
- Spec `chegada-energia-solar` apagada a pedido do usuário: "pode apagar a spec sobre energia-solar". A energia da chegada fica fora do escopo do repositório; SOL-09/SOL-10 deixam de existir e o corte noturno da chegada precisa de decisão própria nesta spec.
- Hora da chegada: a chegada é ligada primeiro no Wi-Fi da partida para acertar o DS3231 por NTP e só depois é instalada no local, sem Wi-Fi. Usuário: "em relação a esp32 na chegada eu vou conectar primeiro as duas na wifi de saida pra sincronizar a hora e depois instalo a de chegada no local". Reverte "a chegada não tem rede" só para esse acerto de hora.
- Pinagem da T-A7670E revista contra a doc da LilyGO (`docs/en/esp32/a7670-esp32/README.MD` e `examples/ATdebug/utilities.h` do repo LilyGO-T-A76XX): GPIO 25/26/27/33/5/4 são do modem (a doc proíbe ligar algo no 4 e no 5), 12 liga modem e SD, 2/13/14/15 são do SD, 35/36 são ADC da bateria e do solar, 21/22 livres. VBUS é a única entrada de 5 V (máximo 5 V, picos de 2 A, desliga abaixo de 5 V). Nova pinagem proposta ao usuário, aguardando resposta.
- Respostas de 2026-12-17 às oito perguntas da revisão (usuário: "ok tudo certo o modulo é o ds3231"), todas com a recomendação:
  1. Pinagem igual nas duas placas: LoRa SCK/MISO/MOSI 18/19/23, NSS 32, RST 15, DIO0 39; sensor IR 34 com pull-up externo de 10 kΩ; DS3231 SDA/SCL 21/22. Só na partida: R200 RX2/TX2 13/14 e GPIO 12 fixo em LOW. Só na chegada: botão BOOT (GPIO 0) para reacertar a hora. Substitui `r200_pins=25/33` e `reuse_modem_pins=true`.
  2. A chegada também corta o 12 V às 18h e religa às 8h com o mesmo circuito do DS3231.
  3. A chegada entra no Wi-Fi da partida pelo portal WiFiManager, aberto só quando o DS3231 está sem hora ou com o BOOT segurado por 3 s depois do boot.
  4. XL4016 ajustado em 5,1 V; PWR-02 passa a 5,0–5,25 V no VBUS da T-A7670E.
  5. Às 18h com viagem aberta (ou chegada armada): espera fechar ou dar timeout (até `TRIP_TIMEOUT_MS`) e só então corta.
  6. Chave de manutenção em paralelo com o MOSFET nas duas placas.
  7. `API_DEVICE_KEY` vazio ou igual ao placeholder: nenhum request sai e o log registra `config: API_DEVICE_KEY missing`.
  8. Módulo do RTC: "ds3231" (modelo da placa não informado). O design trata o caso ZS-042 (retirar o pull-up do SQW e o circuito de carga da bateria).
- Módulo do RTC (2026-12-17): usuário: "chip de memoria é AT24C32". Com o suporte de CR2032, é o ZS-042; o design manda retirar o pull-up do SQW e o circuito de carga.
- Conversor em mãos (2026-12-17): usuário tem o módulo Snvi "Conversor DC-DC 24V 12V para 5V 5A Step Down Buck com Regulador USB Ajustável Substitui Módulo de Carregamento LM2596" (R$ 14,95; bornes de entrada e saída, saída USB-A, conector P4), não o XL4016. Usuário: "eu tenho esse nao sei se é o mesmo XL4016". O chip não aparece na foto. Usuário perguntou se o circuito de corte pode virar "apenas um corte de energia via interruptor" (em discussão).
- Fotocélula (2026-12-17): kit "DC12-24V kit sensor infravermelho para abridor de portão ao ar livre fotocélula ir feixe" (Scimagic-RC, R$ 31,29), de feixe direto: emissor e receptor separados, os dois alimentados em 12–24 V; o receptor tem relé com bornes NC/COM/NO. Usuário: "essa é a fotocelula". Consequência: o emissor também precisa de 12 V do outro lado do portão.
- Respostas de 2026-12-17 (usuário: "interruptor manual, conversor vou usar o que eu comprei que enviei a foto, eu vou usar a antena de mola mesmo a que vem nele pequena tem problema? não vou incluir fusivel a fotocelula fica depois do freio"):
  - Corte de energia por interruptor manual nas duas placas. Saem o circuito DS3231 + MOSFET, a espera das 18h, a chave de manutenção e as regras do alarme. A chegada fica sem DS3231 e sem Wi-Fi (o acerto de hora pelo portal deixa de existir). A partida mantém o DS3231 para ter hora no boot sem Wi-Fi; no ZS-042 sai só o circuito de carga.
  - Conversor: o módulo Snvi que o usuário já tem, nas duas placas; vale o PWR-02 medido na bancada.
  - Antena LoRa: a de mola que vem no Ra-01; o teste de alcance em campo decide se precisa trocar.
  - Sem fusível.
  - Fotocélula da chegada instalada depois do freio.
- Respostas de 2026-12-17 (usuário: "distancia é de 350 metros, nao incluir protecao nem capacitor nem caixa"): tirolesa de 350 m entre partida e chegada; sem proteção contra polaridade invertida, sem capacitor no 5 V e sem caixa na spec.
- Pedido de 2026-12-17, depois da aprovação da spec revisão 5 e antes da aprovação das tasks: portal de configuração nas duas placas. Usuário: "eu preciso que esse portal de configuração esteja disponivel nos dois esp32". Muda a spec (a chegada não tinha Wi-Fi); o que o portal da chegada configura, como ele abre e se a contagem continua estão em pergunta. Tasks não aprovadas até a spec ser reaprovada.
- Portal nas duas placas, detalhado pelo usuário (2026-12-17): "o portal precisa configurar os parametros e principalmente a conexao com a wifi, eu quero pegar meu celular me conectar com a placa via wifi com usuario e senha padroes a definir e ai eu consigo via intranet abrir o portal dai la configuro os parametros e a rede wifi parecido quando a gente configura um roteador colocando o SSID da rede e senha". Modelo de roteador: AP próprio da placa com credenciais padrão, página de configuração acessada pelo IP local, campos de SSID/senha da rede e parâmetros. Substitui o WiFiManager só-quando-falha da partida.
- Respostas de 2026-12-17 (usuário: "tudo ok valide as specs e pare"): aceita a proposta do portal nas duas placas: rede própria sempre ligada `<DEVICE_ID>-setup` com senha padrão no `config.h`; página em `http://192.168.4.1` e pelo IP na rede configurada; login de usuário e senha (`admin` + senha do `config.h`), alteráveis; campos SSID/senha, `DEVICE_ID`, `NETWORK_ID`, `TRIP_TIMEOUT_MS`, `GROUP_WINDOW_MS`, `BEAM_DEBOUNCE_MS` (e `RFID_TX_POWER_DBM` na partida); página de status; valores no NVS por cima do `config.h`; BOOT por 10 s volta aos padrões; token e URL da API só no `config.h`; chegada entra na rede só para a página, sem API; página em HTTP sem certificado. Pedido de parar depois de validar a spec: design e tasks ficam para depois da aprovação.

### Contrato de produção da API (aditivo 2026-12-18)
- Usuário: "Ajuste conforme essas informações aqui da API que sao de produção". Base `https://beachdunnas-gestur-api.vercel.app`; heartbeat a cada 5 min, sem corpo, 204; `POST /tirolesa/trips` com `id`, `start`, `end` e `passengers`.
- Conferido na API com corpos inválidos de propósito, sem criar viagem: `tags` é ignorado; `passengers` menor que 1 e data zerada recebem 422.

### Ajustes do nosso lado (aditivo 2026-12-18)
- Viagem sem tag é descartada. Usuário: "Uma viagem so é valida se pelo menos 1 passageiro estiver sendo registrado, se pelo menos uma tag nao for lida nos descartamos a viagem e nao mandamos para a API". Substitui no_tag=count_zero.
- Hora não registrada. Usuário: "procure um padrao onde a API aceite que nao seja 00000 veja algo que podemos usar como padrao para horas nao registradas". Conferido na API em 2026-12-18, sem criar viagem: `1970-01-01T00:00:00-03:00` passa na validação do campo; `null` recebe 422. Se a API compara `start` com `end`, isso ainda não foi conferido. Substitui a string `0000-00-00T00:00:00-03:00`.
- Viagem repetida. Usuário: "Se estamos mandando um UUID a API nao vai deixar registrar duas vezes". Nada muda no firmware: 2xx e 409 já apagam da fila.
- Viagem atrasada. Usuário: "Acho que o ponto 4 é irrelevante a API sempre ira aceitar viagens com dados validos". Sem requisito novo.
- Ausência de heartbeat. Usuário: "Vamos ver uma maneira de registrar a ausencia do heartbeat e deixar visivel no portal para consulta". Registro na placa da partida, consulta na página dela.
- Respostas de 2026-12-18 ao formulário: placa desligada nas ausências: "Não entra"; viagens descartadas: "Contador na página"; tempo máximo da viagem: "coloque isso pra ser setado como configuração no portal, pois quando formos instalar no local teremos melhor noção de quanto tempo setar" (o campo já existe no portal das duas placas, CFG-05).
- Viagem sem tag, revista pelo usuário em 2026-12-18, antes da aprovação da revisão 7: "se existir um capacete sem tag, vamos propor o seguinte vamos categorizar dois tipos de viajem, uma com a tag sendo identificada e outra sem, onde o passageiro passou pelo feixe e foi contabilizada a viagem assim pelo menos a gente tem o registro de que a tirolesa foi usada mas nao sabemos quantos passageiros foi, podemos registrar uma viagem sem tag sendo de 1 passageiro no minimo". Substitui o descarte da viagem sem tag.
- Resposta de 2026-12-18: como separar os dois tipos: "Enviar o tipo à API": campo `identified` no corpo e total de cada tipo na página da partida.

### Medições e janela das tags (aditivo 2026-12-18)
- Usuário: "confira que os principais ajustes de calibração e configuração estarao disponiveis no portal". Conferido: os ajustes existem; faltam as medições que orientam os valores, e a janela das tags é fixa.
- Proposta apresentada (duração da última viagem, duração dos cortes do feixe, últimas tags e estado do leitor, sinal LoRa, janela das tags ajustável). Usuário: "pode incluir".
