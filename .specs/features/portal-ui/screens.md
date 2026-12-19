# Portal UI screens

**Verifier**: independent sub-agent (author != verifier)
**Round**: 1

Pictures retaken by this verifier at 1x with Playwright chromium, against `mock/server.mjs` serving `dist/portal.html` (`node build.mjs --dist-only`), with reduced motion on so the illustration holds still.

| Screen | Compared with | Verdict | Finding |
| --- | --- | --- | --- |
| `captures/phone-entrar.running.png` | `captures/phone-entrar.png` | matches | 0 rows differ |
| `captures/desktop-entrar.running.png` | `captures/desktop-entrar.png` | matches | 0 rows differ |
| `captures/phone-inicio.running.png` | `captures/phone-inicio.png` | matches | 0 rows differ |
| `captures/phone-inicio-dark.running.png` | `captures/phone-inicio-dark.png` | matches | 0 rows differ |
| `captures/desktop-inicio.running.png` | `captures/desktop-inicio.png` | matches | 0 rows differ |
| `captures/phone-inicio-chegada.running.png` | `captures/phone-inicio-chegada.png` | matches | 0 rows differ |
| `captures/phone-inicio-sem-internet.running.png` | `captures/phone-inicio-sem-internet.png` | matches | 0 rows differ |
| `captures/phone-inicio-placa-fora.running.png` | `captures/phone-inicio-placa-fora.png` | matches | 0 rows differ |
| `captures/phone-medicoes.running.png` | `captures/phone-medicoes.png` | matches | 0 rows differ |
| `captures/phone-medicoes-dark.running.png` | `captures/phone-medicoes-dark.png` | matches | 0 rows differ |
| `captures/desktop-medicoes.running.png` | `captures/desktop-medicoes.png` | matches | 0 rows differ |
| `captures/phone-configuracoes.running.png` | `captures/phone-configuracoes.png` | matches | 0 rows differ |
| `captures/desktop-configuracoes.running.png` | `captures/desktop-configuracoes.png` | matches | 0 rows differ |
| `captures/phone-configuracoes-erro.running.png` | `captures/phone-configuracoes-erro.png` | matches | 0 rows differ |
| `captures/phone-reiniciar.running.png` | `captures/phone-reiniciar.png` | matches | 0 rows differ |
| `captures/phone-historico.running.png` | `captures/phone-historico.png` | matches | 0 rows differ |
| `captures/desktop-historico.running.png` | `captures/desktop-historico.png` | matches | 0 rows differ |

### `captures/phone-entrar.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `partida-01` | same |  |
| illustration: `Portal da tirolesa` | same |  |
| form card below the illustration | same |  |
| `Usuário` label and field with `admin` | same | typed `admin` |
| `Senha` label and field with 7 masking dots | same | typed 7 characters |
| `Mostrar` inside the password field, right | same |  |
| `Entrar` button, filled, full card width | same |  |
| arrangement: centred single column, no header, no tabs | same |  |

### `captures/desktop-entrar.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `partida-01` | same |  |
| illustration: `Portal da tirolesa` | same |  |
| form card below the illustration | same |  |
| `Usuário` label and field with `admin` | same | typed `admin` |
| `Senha` label and field with 7 masking dots | same | typed 7 characters |
| `Mostrar` inside the password field, right | same |  |
| `Entrar` button, filled, full card width | same |  |
| arrangement: narrow column centred horizontally, no sidebar | same |  |

### `captures/phone-inicio.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `Conectada` | same |  |
| illustration: `Rede Tirolesa-Base` | same |  |
| illustration: `192.168.0.42, 14:32` | same |  |
| card `Na fila`: `0`, `tudo enviado` | same |  |
| card `Última viagem`: `31,4` with unit `s`, `da saída à chegada` | same |  |
| card `Com tag`: `42`, `viagens desde que ligou` | same |  |
| card `Sem tag`: `3`, `viagens desde que ligou` | same |  |
| card `Leitor de capacetes`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| arrangement: stat cards in a 2-column, 3-row grid | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Início` marked active (tinted pill, bold) | same |  |

### `captures/phone-inicio-dark.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| dark theme: near-black page, dark cards with thin border, light text, mint accents, night-sky illustration with pale moon | same |  |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `Conectada` | same |  |
| illustration: `Rede Tirolesa-Base` | same |  |
| illustration: `192.168.0.42, 14:32` | same |  |
| card `Na fila`: `0`, `tudo enviado` | same |  |
| card `Última viagem`: `31,4` with unit `s`, `da saída à chegada` | same |  |
| card `Com tag`: `42`, `viagens desde que ligou` | same |  |
| card `Sem tag`: `3`, `viagens desde que ligou` | same |  |
| card `Leitor de capacetes`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| arrangement: stat cards in a 2-column, 3-row grid | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Início` marked active (tinted pill, bold) | same |  |

### `captures/desktop-inicio.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| left sidebar: zipline icon and `partida-01` at the top | same |  |
| sidebar: `Início`, `Medições`, `Configurações`, `Histórico` stacked, icon beside label | same |  |
| sidebar: `Início` marked active (tinted pill, bold) | same |  |
| sidebar: `Sair` with exit icon at the bottom | same |  |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `Conectada` | same |  |
| illustration: `Rede Tirolesa-Base` | same |  |
| illustration: `192.168.0.42, 14:32` | same |  |
| card `Na fila`: `0`, `tudo enviado` | same |  |
| card `Última viagem`: `31,4` with unit `s`, `da saída à chegada` | same |  |
| card `Com tag`: `42`, `viagens desde que ligou` | same |  |
| card `Sem tag`: `3`, `viagens desde que ligou` | same |  |
| card `Leitor de capacetes`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| arrangement: illustration full content width; four cards in one row, then reader and signal as two wide cards | same |  |

### `captures/phone-inicio-chegada.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `chegada-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `Conectada` | same |  |
| illustration: `Rede Tirolesa-Base` | same |  |
| illustration: `192.168.0.43` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| card `Último corte do feixe`: `412` `ms`, `contou` | same |  |
| arrangement: two cards side by side; no queue, trips, reader or tags | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Início` marked active (tinted pill, bold) | same |  |

### `captures/phone-inicio-sem-internet.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `Sem conexão` | same |  |
| illustration: `Rede própria partida-01-setup` | same |  |
| illustration: `192.168.4.1, 14:32` | same |  |
| warning box between illustration and cards, orange triangle icon | same |  |
| warning: `Sem contato com a API` bold | same |  |
| warning: `Desde 14:26, sem Wi-Fi. As viagens ficam guardadas na placa.` | same |  |
| card `Na fila`: `3`, `viagens aguardando envio` | same |  |
| card `Última viagem`: `31,4` with unit `s`, `da saída à chegada` | same |  |
| card `Com tag`: `42`, `viagens desde que ligou` | same |  |
| card `Sem tag`: `3`, `viagens desde que ligou` | same |  |
| card `Leitor de capacetes`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| arrangement: stat cards in a 2-column, 3-row grid | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Início` marked active (tinted pill, bold) | same |  |

### `captures/phone-inicio-placa-fora.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| warning box above the illustration, orange triangle icon | same |  |
| warning: `A placa não está respondendo` bold | same |  |
| warning: `Os dados abaixo são de antes. Tentando de novo.` | same |  |
| illustration card: rounded, sky, sun, three hill layers | same |  |
| illustration: two towers and sagging cable | same |  |
| illustration: trolley with two orange helmets at the centre of the cable | same | retaken with reduced motion; with motion on it travels along the cable |
| illustration: title `Conectada` | same |  |
| illustration: `Rede Tirolesa-Base` | same |  |
| illustration: `192.168.0.42, 14:32` | same |  |
| card `Na fila`: `0`, `tudo enviado` | same |  |
| card `Última viagem`: `31,4` with unit `s`, `da saída à chegada` | same |  |
| card `Com tag`: `42`, `viagens desde que ligou` | same |  |
| card `Sem tag`: `3`, `viagens desde que ligou` | same |  |
| card `Leitor de capacetes`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| arrangement: stat cards in a 2-column, 3-row grid | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Início` marked active (tinted pill, bold) | same |  |

### `captures/phone-medicoes.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| title `Medições` | same |  |
| card `Última viagem`: `31,4` `s` | same |  |
| card `Leitor`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| card `Cortes do feixe`: title | same |  |
| cuts: `Do mais recente para o mais antigo. Menos de 50 ms não conta.` | same |  |
| cut row: `412 ms`, filled bar, `contou` | same |  |
| cut row: `38 ms` muted, outlined stub, `não contou` | same |  |
| cut row: `365 ms`, filled bar, `contou` | same |  |
| cut row: `527 ms`, filled bar (longest), `contou` | same |  |
| cut row: `21 ms` muted, outlined stub, `não contou` | same |  |
| card `Tags lidas`: title | same |  |
| tag row `E28011700000020F1A2B3C4D` monospace, `há 4 s` | same |  |
| tag row `E28011700000020F1A2B3C91`, `há 6 s` | same |  |
| tag row `E28011700000020F1A2B4D07`, `há 312 s` | same |  |
| divider lines between tag rows | same |  |
| arrangement: trip and reader side by side, then signal, cuts, tags stacked full width | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Medições` marked active (tinted pill, bold) | same |  |

### `captures/phone-medicoes-dark.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| dark theme: near-black page, dark cards, light text, mint bars and active tab | same |  |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| title `Medições` | same |  |
| card `Última viagem`: `31,4` `s` | same |  |
| card `Leitor`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| card `Cortes do feixe`: title | same |  |
| cuts: `Do mais recente para o mais antigo. Menos de 50 ms não conta.` | same |  |
| cut row: `412 ms`, filled bar, `contou` | same |  |
| cut row: `38 ms` muted, outlined stub, `não contou` | same |  |
| cut row: `365 ms`, filled bar, `contou` | same |  |
| cut row: `527 ms`, filled bar (longest), `contou` | same |  |
| cut row: `21 ms` muted, outlined stub, `não contou` | same |  |
| card `Tags lidas`: title | same |  |
| tag row `E28011700000020F1A2B3C4D` monospace, `há 4 s` | same |  |
| tag row `E28011700000020F1A2B3C91`, `há 6 s` | same |  |
| tag row `E28011700000020F1A2B4D07`, `há 312 s` | same |  |
| divider lines between tag rows | same |  |
| arrangement: trip and reader side by side, then signal, cuts, tags stacked full width | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Medições` marked active (tinted pill, bold) | same |  |

### `captures/desktop-medicoes.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| left sidebar: zipline icon and `partida-01` at the top | same |  |
| sidebar: `Início`, `Medições`, `Configurações`, `Histórico` stacked, icon beside label | same |  |
| sidebar: `Medições` marked active (tinted pill, bold) | same |  |
| sidebar: `Sair` with exit icon at the bottom | same |  |
| title `Medições` | same |  |
| card `Última viagem`: `31,4` `s` | same |  |
| card `Leitor`: `respondendo` | same |  |
| card `Sinal do rádio`: `-87` `dBm`, `Última mensagem há 8 s` | same |  |
| card `Cortes do feixe`: title | same |  |
| cuts: `Do mais recente para o mais antigo. Menos de 50 ms não conta.` | same |  |
| cut row: `412 ms`, filled bar, `contou` | same |  |
| cut row: `38 ms` muted, outlined stub, `não contou` | same |  |
| cut row: `365 ms`, filled bar, `contou` | same |  |
| cut row: `527 ms`, filled bar (longest), `contou` | same |  |
| cut row: `21 ms` muted, outlined stub, `não contou` | same |  |
| card `Tags lidas`: title | same |  |
| tag row `E28011700000020F1A2B3C4D` monospace, `há 4 s` | same |  |
| tag row `E28011700000020F1A2B3C91`, `há 6 s` | same |  |
| tag row `E28011700000020F1A2B4D07`, `há 312 s` | same |  |
| divider lines between tag rows | same |  |
| arrangement: trip, reader and wide signal card in one row; cuts and tags side by side below | same |  |

### `captures/phone-configuracoes.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| title `Configurações` | same |  |
| card `Rede Wi-Fi do local` | same |  |
| `Nome da rede` field: `Tirolesa-Base` | same |  |
| `Senha da rede` field, empty, `Mostrar` | same |  |
| hint `Em branco, mantém a atual` | same |  |
| button `Salvar e conectar`, filled | same |  |
| card `Contagem` | same |  |
| `Nome da placa`: `partida-01`, hint `De 1 a 24 letras minúsculas, números ou hífen` | same |  |
| `Código do par de placas`: `1`, hint `De 1 a 65535, igual na partida e na chegada` | same |  |
| `Tempo máximo da viagem`: `45000` `ms`, hint `De 5000 a 600000 ms` | same |  |
| `Janela de agrupamento`: `3000` `ms`, hint `Cortes nesse intervalo são o mesmo lançamento. De 500 a 10000 ms` | same |  |
| `Menor corte que conta`: `50` `ms`, hint `De 5 a 500 ms` | same |  |
| card `Leitor de capacetes` | same |  |
| `Potência do leitor`: `26` `dBm`, hint `De 15 a 26 dBm` | same |  |
| `Janela das tags`: `2000` `ms`, hint `Tempo antes e depois do corte. De 500 a 5000 ms` | same |  |
| card `Acesso` | same |  |
| `Usuário do portal`: `admin` | same |  |
| `Nova senha do portal`: empty, `Mostrar`, hint `De 8 a 63 caracteres. Em branco, mantém a atual` | same |  |
| `Nova senha da rede própria`: empty, `Mostrar`, same hint | same |  |
| button `Salvar ajustes`, filled, outside the cards | same |  |
| card `Reiniciar`: title | same |  |
| text `Os ajustes salvos valem depois de reiniciar. A rede Wi-Fi conecta na hora.` | same |  |
| button `Reiniciar a placa`, outlined | same |  |
| arrangement: single column, fields stacked, save buttons full width | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Configurações` marked active (tinted pill, bold) | same |  |

### `captures/desktop-configuracoes.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| left sidebar: zipline icon and `partida-01` at the top | same |  |
| sidebar: `Início`, `Medições`, `Configurações`, `Histórico` stacked, icon beside label | same |  |
| sidebar: `Configurações` marked active (tinted pill, bold) | same |  |
| sidebar: `Sair` with exit icon at the bottom | same |  |
| title `Configurações` | same |  |
| card `Rede Wi-Fi do local` | same |  |
| `Nome da rede` field: `Tirolesa-Base` | same |  |
| `Senha da rede` field, empty, `Mostrar` | same |  |
| hint `Em branco, mantém a atual` | same |  |
| button `Salvar e conectar`, filled | same |  |
| card `Contagem` | same |  |
| `Nome da placa`: `partida-01`, hint `De 1 a 24 letras minúsculas, números ou hífen` | same |  |
| `Código do par de placas`: `1`, hint `De 1 a 65535, igual na partida e na chegada` | same |  |
| `Tempo máximo da viagem`: `45000` `ms`, hint `De 5000 a 600000 ms` | same |  |
| `Janela de agrupamento`: `3000` `ms`, hint `Cortes nesse intervalo são o mesmo lançamento. De 500 a 10000 ms` | same |  |
| `Menor corte que conta`: `50` `ms`, hint `De 5 a 500 ms` | same |  |
| card `Leitor de capacetes` | same |  |
| `Potência do leitor`: `26` `dBm`, hint `De 15 a 26 dBm` | same |  |
| `Janela das tags`: `2000` `ms`, hint `Tempo antes e depois do corte. De 500 a 5000 ms` | same |  |
| card `Acesso` | same |  |
| `Usuário do portal`: `admin` | same |  |
| `Nova senha do portal`: empty, `Mostrar`, hint `De 8 a 63 caracteres. Em branco, mantém a atual` | same |  |
| `Nova senha da rede própria`: empty, `Mostrar`, same hint | same |  |
| button `Salvar ajustes`, filled, outside the cards | same |  |
| card `Reiniciar`: title | same |  |
| text `Os ajustes salvos valem depois de reiniciar. A rede Wi-Fi conecta na hora.` | same |  |
| button `Reiniciar a placa`, outlined | same |  |
| arrangement: fields in two columns inside each card; save buttons at natural width, left | same |  |

### `captures/phone-configuracoes-erro.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| title `Configurações` | same |  |
| card `Rede Wi-Fi do local` | same |  |
| `Nome da rede` field: `Tirolesa-Base` | same |  |
| `Senha da rede` field, empty, `Mostrar` | same |  |
| hint `Em branco, mantém a atual` | same |  |
| button `Salvar e conectar`, filled | same |  |
| card `Contagem` | same |  |
| `Nome da placa`: `partida-01`, hint `De 1 a 24 letras minúsculas, números ou hífen` | same |  |
| `Código do par de placas`: `1`, hint `De 1 a 65535, igual na partida e na chegada` | same |  |
| `Tempo máximo da viagem`: `45000` `ms`, hint `De 5000 a 600000 ms` | same |  |
| `Janela de agrupamento`: `3000` `ms`, hint `Cortes nesse intervalo são o mesmo lançamento. De 500 a 10000 ms` | same |  |
| `Menor corte que conta`: `900` `ms`, red border with orange outer focus ring | same |  |
| error text `De 5 a 500 ms` in bold red under the field | same |  |
| card `Leitor de capacetes` | same |  |
| `Potência do leitor`: `26` `dBm`, hint `De 15 a 26 dBm` | same |  |
| `Janela das tags`: `2000` `ms`, hint `Tempo antes e depois do corte. De 500 a 5000 ms` | same |  |
| card `Acesso` | same |  |
| `Usuário do portal`: `admin` | same |  |
| `Nova senha do portal`: empty, `Mostrar`, hint `De 8 a 63 caracteres. Em branco, mantém a atual` | same |  |
| `Nova senha da rede própria`: empty, `Mostrar`, same hint | same |  |
| button `Salvar ajustes`, filled, outside the cards | same |  |
| card `Reiniciar`: title | same |  |
| text `Os ajustes salvos valem depois de reiniciar. A rede Wi-Fi conecta na hora.` | same |  |
| dark toast `Nada foi salvo. Confira o campo marcado`, full width above the bottom bar | same |  |
| toast covers the lower part of the `Reiniciar` card | same | drawn the same way in the source |
| arrangement: single column, fields stacked | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Configurações` marked active (tinted pill, bold) | same |  |

### `captures/phone-reiniciar.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| title `Configurações` | same |  |
| banner `Falta reiniciar`, orange triangle, `Os ajustes salvos ainda não estão em uso.` | same |  |
| banner: orange `Reiniciar` button on the right | same |  |
| page behind: `Rede Wi-Fi do local` card, `Salvar e conectar`, `Contagem` card with `Nome da placa` | same |  |
| dimmed overlay over the whole window | same |  |
| centred dialog, white, rounded | same |  |
| dialog title `Reiniciar a placa?` | same |  |
| dialog text `A contagem para por alguns segundos. Uma viagem em andamento é perdida; as que estão na fila ficam guardadas.` | same |  |
| dialog button `Cancelar`, outlined, left | same |  |
| dialog button `Reiniciar`, filled, right | same |  |
| dark toast `Ajustes salvos`, centred above the bar, over the `Nome da placa` field | same | drawn the same way in the source |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Configurações` marked active (tinted pill, bold) | same |  |

### `captures/phone-historico.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| header: zipline icon and `partida-01` on the left | same |  |
| header: `Sair` with exit icon on the right | same |  |
| title `Histórico` | same |  |
| card `Ausências`: title and `Períodos sem contato com a API` | same |  |
| absence `sem Wi-Fi`: Início `19/12 09:12`, Fim `19/12 09:31`, Duração `19 min 4 s` in three columns | same |  |
| divider between absences | same |  |
| absence `sem resposta da API`: `18/12 15:40`, `18/12 15:52`, `12 min 10 s` | same |  |
| card `Eventos`: title and `Os mais recentes, até 20` | same |  |
| event `Viagem guardada` / `trip stored` (monospace) | same |  |
| event `Chegada avisou o corte` / `lora rx ARRIVED` (monospace) | same |  |
| event `Partida avisou a chegada` / `lora tx DEPART` (monospace) | same |  |
| event `Feixe cortado` / `beam` (monospace) | same |  |
| event `Viagem guardada` / `trip stored` (monospace) | same |  |
| event `Viagem sem capacete lido` / `trip without tag` (monospace) | same |  |
| event `Leitor configurado` / `rfid: channels set` (monospace) | same |  |
| event `Rádio iniciado` / `lora: begin ok` (monospace) | same |  |
| event `Rede própria ligada` / `wifi: ap on` (monospace) | same |  |
| event `Placa ligada` / `boot: reason=power on` (monospace) | same |  |
| divider lines between events | same |  |
| arrangement: the two cards stacked; long events wrap the code under the phrase | same |  |
| bottom bar: `Início`, `Medições`, `Configurações`, `Histórico`, each icon over label, fixed at the bottom | same |  |
| bottom bar: `Histórico` marked active (tinted pill, bold) | same |  |

### `captures/desktop-historico.running.png`

| Element | Result | Picture draws |
| --- | --- | --- |
| left sidebar: zipline icon and `partida-01` at the top | same |  |
| sidebar: `Início`, `Medições`, `Configurações`, `Histórico` stacked, icon beside label | same |  |
| sidebar: `Histórico` marked active (tinted pill, bold) | same |  |
| sidebar: `Sair` with exit icon at the bottom | same |  |
| title `Histórico` | same |  |
| card `Ausências`: title and `Períodos sem contato com a API` | same |  |
| absence `sem Wi-Fi`: Início `19/12 09:12`, Fim `19/12 09:31`, Duração `19 min 4 s` in three columns | same |  |
| divider between absences | same |  |
| absence `sem resposta da API`: `18/12 15:40`, `18/12 15:52`, `12 min 10 s` | same |  |
| card `Eventos`: title and `Os mais recentes, até 20` | same |  |
| event `Viagem guardada` / `trip stored` (monospace) | same |  |
| event `Chegada avisou o corte` / `lora rx ARRIVED` (monospace) | same |  |
| event `Partida avisou a chegada` / `lora tx DEPART` (monospace) | same |  |
| event `Feixe cortado` / `beam` (monospace) | same |  |
| event `Viagem guardada` / `trip stored` (monospace) | same |  |
| event `Viagem sem capacete lido` / `trip without tag` (monospace) | same |  |
| event `Leitor configurado` / `rfid: channels set` (monospace) | same |  |
| event `Rádio iniciado` / `lora: begin ok` (monospace) | same |  |
| event `Rede própria ligada` / `wifi: ap on` (monospace) | same |  |
| event `Placa ligada` / `boot: reason=power on` (monospace) | same |  |
| divider lines between events | same |  |
| arrangement: the two cards side by side, equal height; phrase and code on one line | same |  |
