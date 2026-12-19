# Portal UI Context

**Gathered:** 2026-12-19
**Spec:** `.specs/features/portal-ui/spec.md`
**Status:** Ready for design

---

## Feature Boundary

Nova interface do portal de configuração das duas placas: responsiva, em componentes, gravada na placa. Os dados e os ajustes são os que o portal já tem (`tirolesa-trips`, CFG, CAL e HB).

---

## Implementation Decisions

Pedido: "gostaria de saber se tem como melhorar o visual do portal deixar responsivo e usar componentes react para melhorar a experiencia do ususario".

Resposta às cinco perguntas, em 2026-12-19: "concordo com todas as recomendações e veja um visual legal agradavel e moderno para o portal". As recomendações aceitas foram:

- **Biblioteca:** Preact, com os mesmos componentes, JSX e hooks do React. Medido numa tela mínima compactada: React 19 com 69 KB, Preact com 10 KB; a partida tem 214 KB livres na área do programa.
- **Atualização:** a página se atualiza sozinha a cada 2 s.
- **Organização:** quatro abas, embaixo no celular e na lateral no computador: Início, Medições, Configurações e Histórico.
- **Login:** tela própria com botão de sair, no lugar da janela do navegador.

- **Aprovação da spec e do visual, 2026-12-19:** "ta tudo otimo prossiga com a atualização". Antes disso o usuário perguntou sobre os 30 min e o reinício; as duas regras ficaram como propostas: o login expira, o portal não, e os ajustes fora o Wi-Fi valem só depois de reiniciar.

- **Uma sessão por vez, 2026-12-19:** "limite o numero de sessoes para apenas 1 por vez depois disso pode executar a implementacao". Um login novo encerra o anterior. A mesma frase aprova as tarefas, inclusive a gravação na placa da partida (T19) e a execução em três subagentes.

### Agent's Discretion

- **Visual:** delegado ("veja um visual legal agradavel e moderno"). A proposta é o protótipo `prototype.html` e as fotos em `captures/`.

### Declined / Undiscussed Gray Areas → Assumptions

Estão na tabela de premissas da spec, com `n` em `Confirmed?`, para o usuário corrigir na aprovação.

---

## Specific References

Nenhuma referência, logo ou cor de marca foi enviada.

---

## Deferred Ideas

Nenhuma.
