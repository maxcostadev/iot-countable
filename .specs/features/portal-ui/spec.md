# Portal UI Specification

**Status**: aprovada em 2026-12-19
**Approved**: 2026-12-19 - user: "limite o numero de sessoes para apenas 1 por vez depois disso pode executar a implementacao"
**Previous approval**: 2026-12-19 - user: "ta tudo otimo prossiga com a atualização" (antes do limite de uma sessão)

## Problem Statement

O portal das duas placas é HTML sem estilo, com todos os dados e formulários numa página só, e precisa ser recarregado para mostrar valores novos. Quem instala e opera a tirolesa usa o celular ao ar livre e tem dificuldade para achar a medição ou o ajuste certo. O pedido é um portal responsivo, moderno e em componentes.

## Goals

- [ ] Todas as telas funcionam de 320 px a 1280 px de largura, sem rolagem lateral.
- [ ] As medições se atualizam sem recarregar a página.
- [ ] A interface abre sem internet, só com a placa, e ocupa no máximo 40 KB compactada.

## Out of Scope

| Feature | Reason |
| --- | --- |
| Dados, ajustes ou comandos que o portal não tem hoje | O pedido é melhorar a experiência; as regras de CFG, CAL e HB de `tirolesa-trips` continuam |
| Token e endereço da API no portal | CFG-11 continua valendo |
| HTTPS no portal | Decisão já tomada em `tirolesa-trips`: HTTP, protegido pelo WPA2 |
| Instalar como aplicativo no celular | Exige HTTPS |
| Uso com JavaScript desligado | A interface é feita em componentes no navegador |
| Outros idiomas | O portal é em português |

---

## Assumptions & Open Questions

| Assumption / decision | Chosen default | Rationale | Confirmed? |
| --- | --- | --- | --- |
| Biblioteca | Preact | usuário: "concordo com todas as recomendações" | y |
| Atualização | a cada 2 s, sem recarregar | usuário: "concordo com todas as recomendações" | y |
| Abas | Início, Medições, Configurações e Histórico; embaixo no celular, na lateral no computador | usuário: "concordo com todas as recomendações" | y |
| Login | tela própria com botão Sair | usuário: "concordo com todas as recomendações" | y |
| Visual | protótipo em `prototype.html` e fotos em `captures/` | usuário delegou: "veja um visual legal agradavel e moderno para o portal"; as fotos passam a valer com a aprovação desta spec | y |
| Placas | a mesma interface nas duas; a chegada não mostra hora, fila, viagens, leitor, tags nem ausências | o portal já é igual nas duas e já esconde esses dados na chegada | y |
| Fim do acesso | ao tocar em Sair, ao reiniciar a placa ou após 30 min sem nenhum request | o acesso fica só na memória da placa; com a página aberta, a atualização o mantém | y |
| Acessos simultâneos | apenas 1; um login novo encerra o anterior | usuário, 2026-12-19: "limite o numero de sessoes para apenas 1 por vez depois disso pode executar a implementacao". Encerrar o anterior, e não recusar o novo, evita ficar 30 min trancado ao trocar de aparelho | y |
| Nomes dos ajustes | nomes em português comum no lugar das constantes (`NETWORK_ID` vira "Código do par de placas") | quem usa a página não lê o código | y |
| Nomes dos eventos | frase em português ao lado da mensagem original do log | o README explica os problemas pela mensagem original | y |
| Tema | claro ou escuro, conforme o aparelho, sem botão | recomendação aceita na conversa de 2026-12-19 | y |

**Open questions:** none - as premissas foram apresentadas e aprovadas com a spec em 2026-12-19, inclusive os 30 min e o reinício para aplicar os ajustes.

---

## User Stories

### P1: Entrar e sair ⭐ MVP

**User Story**: Como operador, quero entrar por uma tela clara e poder sair, para usar o portal sem a janela do navegador.

**Why P1**: Nenhuma outra tela abre sem o login.

**Acceptance Criteria**:

1. WHEN alguém sem acesso ativo abre o endereço da placa THEN o portal SHALL mostrar a tela `captures/phone-entrar.png` a 390 px e `captures/desktop-entrar.png` a 1280 px (UI-01)
2. WHEN o operador envia o usuário e a senha em uso na placa THEN o portal SHALL abrir a aba Início (UI-02)
3. IF o usuário ou a senha estão errados THEN o portal SHALL continuar na tela de login e mostrar `Usuário ou senha incorretos` (UI-03)
4. IF um request de dados ou de salvamento chega sem acesso ativo THEN o firmware SHALL responder HTTP 401 sem nenhum dado da placa além do nome dela (UI-04)
5. WHEN o operador toca em Sair THEN o firmware SHALL encerrar aquele acesso e o portal SHALL mostrar a tela de login (UI-05)
6. IF um acesso fica 30 min sem nenhum request THEN o firmware SHALL encerrá-lo (UI-06)
7. WHEN um login novo é aceito THEN o firmware SHALL encerrar o acesso anterior (UI-07)
8. WHEN um request responde 401 com o portal aberto THEN o portal SHALL mostrar a tela de login (UI-08)

**Independent Test**: errar a senha, entrar, sair e confirmar que os dados exigem novo login.

---

### P1: Ver a situação da placa ⭐ MVP

**User Story**: Como operador, quero abrir o portal e saber na hora se a placa está conectada e contando.

**Why P1**: É a consulta de todos os dias.

**Acceptance Criteria**:

1. WHEN o operador abre a aba Início da partida THEN o portal SHALL mostrar a tela `captures/phone-inicio.png` a 390 px e `captures/desktop-inicio.png` a 1280 px (UI-09)
2. WHEN o operador abre a aba Início da chegada THEN o portal SHALL mostrar a tela `captures/phone-inicio-chegada.png` (UI-10)
3. WHILE a placa não está conectada à rede do local o portal SHALL mostrar `Sem conexão`, o nome da rede própria e `192.168.4.1`, como em `captures/phone-inicio-sem-internet.png` (UI-11)
4. WHILE há uma ausência de heartbeat aberta a aba Início da partida SHALL mostrar o aviso `Sem contato com a API` com o início e o motivo dela (UI-12)
5. WHILE a fila está vazia o portal SHALL mostrar `tudo enviado` abaixo do número da fila (UI-13)
6. WHILE o aparelho está no tema escuro o portal SHALL usar as cores de `captures/phone-inicio-dark.png` (UI-14)

**Independent Test**: abrir o Início com e sem rede, nas duas placas.

---

### P1: Acompanhar sem recarregar ⭐ MVP

**User Story**: Como instalador, quero cortar o feixe ou passar um capacete e ver o resultado aparecer sozinho.

**Why P1**: A calibração no local depende dessas medições.

**Acceptance Criteria**:

1. WHILE a página está visível o portal SHALL buscar os dados da placa a cada 2 s e atualizar a tela sem recarregar (UI-15)
2. WHILE a página está em segundo plano o portal SHALL não buscar dados (UI-16)
3. IF três buscas seguidas falham THEN o portal SHALL manter os últimos dados e mostrar o aviso de `captures/phone-inicio-placa-fora.png` (UI-17)
4. WHEN uma busca volta a funcionar THEN o portal SHALL retirar o aviso de placa sem resposta (UI-18)
5. WHEN o operador abre a aba Medições da partida THEN o portal SHALL mostrar a tela `captures/phone-medicoes.png` a 390 px, `captures/phone-medicoes-dark.png` no tema escuro e `captures/desktop-medicoes.png` a 1280 px (UI-19)
6. The aba Medições SHALL manter os textos de CAL-01 a CAL-06: `contou`, `não contou`, `respondendo`, `sem resposta` e `sem medição` (UI-20)
7. The firmware SHALL atender às buscas sem atrasar a detecção do feixe nem o LoRa, como em CFG-10 (UI-21)

**Independent Test**: com a aba Medições aberta, cortar o feixe e ver o corte surgir sem tocar na página.

---

### P1: Configurar com segurança ⭐ MVP

**User Story**: Como operador, quero entender cada ajuste, saber o que errei e saber o que falta para valer.

**Why P1**: Um ajuste errado para a contagem.

**Acceptance Criteria**:

1. WHEN o operador abre a aba Configurações da partida THEN o portal SHALL mostrar a tela `captures/phone-configuracoes.png` a 390 px e `captures/desktop-configuracoes.png` a 1280 px, com os valores gravados (UI-22)
2. The aba Configurações da chegada SHALL não mostrar o grupo `Leitor de capacetes` (UI-23)
3. IF a placa recusa um valor THEN o portal SHALL marcar o campo recusado, manter o que foi digitado e mostrar `Nada foi salvo. Confira o campo marcado`, como em `captures/phone-configuracoes-erro.png` (UI-24)
4. IF a placa não consegue gravar THEN o portal SHALL mostrar `Falha ao gravar. Nada foi salvo` (UI-25)
5. IF um salvamento fica sem resposta THEN o portal SHALL mostrar `A placa não respondeu. Confira se o ajuste foi salvo` (UI-26)
6. WHILE algum ajuste gravado, fora a rede Wi-Fi do local, é diferente do que está em uso o portal SHALL mostrar o aviso `Falta reiniciar` na aba Configurações, inclusive depois de reabrir a página (UI-27)
7. WHEN o operador toca em Reiniciar THEN o portal SHALL pedir a confirmação de `captures/phone-reiniciar.png` (UI-28)
8. WHEN o operador confirma o reinício THEN o firmware SHALL reiniciar, e o portal SHALL mostrar a tela de login quando a placa voltar a responder (UI-29)
9. WHEN o operador cancela o reinício THEN o portal SHALL fechar a confirmação sem reiniciar a placa (UI-30)
10. WHEN o operador salva a rede Wi-Fi THEN o portal SHALL mostrar `Rede salva. Conectando` (UI-31)
11. WHILE um campo tem texto ainda não salvo o portal SHALL não trocá-lo pela atualização automática (UI-32)
12. WHEN o operador toca em Mostrar ao lado de uma senha THEN o portal SHALL exibir o que foi digitado naquele campo e trocar o botão para `Ocultar` (UI-33)
13. The firmware SHALL não enviar ao navegador nenhuma senha gravada, `API_DEVICE_KEY` nem `API_BASE_URL` (UI-34)

**Independent Test**: salvar um valor fora da faixa, corrigir, salvar, ver o aviso e reiniciar.

---

### P2: Consultar o histórico

**User Story**: Como dono da tirolesa, quero ver as ausências e os eventos numa tela própria.

**Why P2**: É consulta ocasional; a contagem não depende dela.

**Acceptance Criteria**:

1. WHEN o operador abre a aba Histórico da partida THEN o portal SHALL mostrar a tela `captures/phone-historico.png` a 390 px e `captures/desktop-historico.png` a 1280 px (UI-35)
2. The aba Histórico SHALL manter as regras e os textos de HB-04, HB-05, HB-06 e HB-09 (UI-36)
3. The lista de eventos SHALL mostrar a mensagem original do log e, quando ela é conhecida, uma frase em português ao lado (UI-37)
4. The aba Histórico da chegada SHALL mostrar só os eventos (UI-38)

**Independent Test**: abrir o Histórico com e sem ausências.

---

### P1: Funcionar em qualquer tela e sem internet ⭐ MVP

**User Story**: Como operador, quero abrir o portal em qualquer celular ligado direto na placa.

**Why P1**: Na rede própria da placa não há internet.

**Acceptance Criteria**:

1. The portal SHALL carregar todos os arquivos da própria placa, sem nenhum request a outro endereço (UI-39)
2. The interface compactada SHALL ocupar no máximo 40960 bytes (UI-40)
3. The firmware de cada placa SHALL caber na área do programa de 1310720 bytes (UI-41)
4. The portal SHALL funcionar de 320 px a 1280 px de largura sem rolagem lateral da página (UI-42)
5. WHILE a janela tem menos de 900 px de largura o portal SHALL mostrar as abas embaixo; a partir de 900 px, na lateral (UI-43)
6. WHILE o aparelho pede menos movimento o portal SHALL manter a ilustração parada (UI-44)
7. The portal SHALL permitir usar todos os controles pelo teclado, com o foco visível (UI-45)

**Independent Test**: abrir pela rede `<DEVICE_ID>-setup` com os dados móveis desligados.

---

## Edge Cases

- WHEN um texto vindo da placa contém `<`, `>`, `&` ou aspas THEN o portal SHALL mostrá-lo como texto, sem interpretá-lo como HTML (UI-46)
- WHILE a primeira busca de dados não termina o portal SHALL mostrar `Carregando` no lugar dos dados (UI-47)
- WHEN o navegador abre um endereço desconhecido da placa THEN o firmware SHALL responder HTTP 404 (UI-48)

## Implicit-requirement sweep

| Dimension | Covered by |
| --- | --- |
| Input validation & bounds | UI-24; as faixas continuam no firmware (CFG-06, CFG-15) |
| Failure / partial-failure | UI-17, UI-18, UI-25, UI-26 |
| Idempotency / retry | UI-15 repete a busca; salvar de novo grava o mesmo valor |
| Auth boundaries & rate limits | UI-03 a UI-08, UI-34; rate limit N/A because a rede é protegida por WPA2 e há um operador, como decidido em `tirolesa-trips` |
| Concurrency / ordering | UI-07, UI-21, UI-32 |
| Data lifecycle / expiry | UI-05, UI-06 |
| Observability | N/A because o log e a página de eventos já existem (CFG-09) |
| External-dependency failure | UI-11, UI-12, UI-39 |
| State-transition integrity | UI-27 a UI-30 |

---

## Requirement Traceability

| Requirement ID | Story | Phase | Status |
| --- | --- | --- | --- |
| UI-01 | P1: Entrar e sair | Tasks | In Tasks |
| UI-02 | P1: Entrar e sair | Tasks | In Tasks |
| UI-03 | P1: Entrar e sair | Tasks | In Tasks |
| UI-04 | P1: Entrar e sair | Tasks | In Tasks |
| UI-05 | P1: Entrar e sair | Tasks | In Tasks |
| UI-06 | P1: Entrar e sair | Tasks | In Tasks |
| UI-07 | P1: Entrar e sair | Tasks | In Tasks |
| UI-08 | P1: Entrar e sair | Tasks | In Tasks |
| UI-09 | P1: Ver a situação da placa | Tasks | In Tasks |
| UI-10 | P1: Ver a situação da placa | Tasks | In Tasks |
| UI-11 | P1: Ver a situação da placa | Tasks | In Tasks |
| UI-12 | P1: Ver a situação da placa | Tasks | In Tasks |
| UI-13 | P1: Ver a situação da placa | Tasks | In Tasks |
| UI-14 | P1: Ver a situação da placa | Tasks | In Tasks |
| UI-15 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-16 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-17 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-18 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-19 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-20 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-21 | P1: Acompanhar sem recarregar | Tasks | In Tasks |
| UI-22 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-23 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-24 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-25 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-26 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-27 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-28 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-29 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-30 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-31 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-32 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-33 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-34 | P1: Configurar com segurança | Tasks | In Tasks |
| UI-35 | P2: Consultar o histórico | Tasks | In Tasks |
| UI-36 | P2: Consultar o histórico | Tasks | In Tasks |
| UI-37 | P2: Consultar o histórico | Tasks | In Tasks |
| UI-38 | P2: Consultar o histórico | Tasks | In Tasks |
| UI-39 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-40 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-41 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-42 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-43 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-44 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-45 | P1: Funcionar em qualquer tela e sem internet | Tasks | In Tasks |
| UI-46 | Edge Cases | Tasks | In Tasks |
| UI-47 | Edge Cases | Tasks | In Tasks |
| UI-48 | Edge Cases | Tasks | In Tasks |

**Coverage:** 48 total, 48 mapped to tasks

**Muda em `tirolesa-trips`:** CFG-02 e CFG-03 passam a valer pela tela de login (UI-01 a UI-04), CFG-06 pelo campo marcado (UI-24), e as medições deixam de exigir recarga (UI-15). Na implementação, a spec de lá recebe a referência a esta.

## Differences from the source

None - the product matches the source

## Sources

- Pedido do usuário de 2026-12-19, em `context.md` - escopo e decisões
- `prototype.html` - versão navegável das fotos abaixo; a faixa escura do topo é só do protótipo
- ![Entrar, celular](captures/phone-entrar.png) - binding - tela de login
- ![Entrar, computador](captures/desktop-entrar.png) - binding - tela de login
- ![Início, celular](captures/phone-inicio.png) - binding - situação da partida
- ![Início, tema escuro](captures/phone-inicio-dark.png) - binding - situação da partida no tema escuro
- ![Início, computador](captures/desktop-inicio.png) - binding - situação da partida
- ![Início da chegada](captures/phone-inicio-chegada.png) - binding - situação da chegada
- ![Início sem internet](captures/phone-inicio-sem-internet.png) - binding - partida sem rede e com ausência aberta
- ![Placa sem resposta](captures/phone-inicio-placa-fora.png) - binding - aviso de busca sem resposta
- ![Medições, celular](captures/phone-medicoes.png) - binding - medições da partida
- ![Medições, tema escuro](captures/phone-medicoes-dark.png) - binding - medições no tema escuro
- ![Medições, computador](captures/desktop-medicoes.png) - binding - medições da partida
- ![Configurações, celular](captures/phone-configuracoes.png) - binding - formulários da partida
- ![Configurações, computador](captures/desktop-configuracoes.png) - binding - formulários da partida
- ![Campo recusado](captures/phone-configuracoes-erro.png) - binding - valor fora da faixa
- ![Reiniciar](captures/phone-reiniciar.png) - binding - aviso e confirmação de reinício
- ![Histórico, celular](captures/phone-historico.png) - binding - ausências e eventos
- ![Histórico, computador](captures/desktop-historico.png) - binding - ausências e eventos

---

## Success Criteria

- [ ] Pelo celular, ligado só à rede da placa, o operador entra, muda o Wi-Fi do local e vê `Conectada`.
- [ ] Um corte do feixe aparece na aba Medições em até 3 s, sem tocar na página.
- [ ] A contagem continua durante o uso do portal.
