# Project State

## Decisions

### AD-001: Firmwares em pastas PlatformIO independentes com core testável
- **status**: active
- **date**: 2026-11-05
- **decision**: Cada placa tem o próprio projeto em `firmware/<nome>/`. As regras ficam em `lib/core/`, sem dependência do Arduino, e são testadas com `pio test -e native`; `src/` só contém os adaptadores de hardware. O protocolo LoRa é copiado entre as pastas, e o CI verifica se as cópias são idênticas.
- **rationale**: O usuário pediu as firmwares separadas "para não misturar nada" e confirmou a cópia do header LoRa com o mesmo teste em cada pasta.

## Handoff

- **Feature**: tirolesa-trips (`.specs/features/tirolesa-trips/`)
- **Phase / Task**: Tasks - spec revisão 6 aprovada (2026-12-17, "pode implementar o que ta na spec"); design.md e tasks.md ajustados para o portal (33 tasks); aguardando aprovação das tasks e a escolha sobre sub-agentes
- **Completed**: `validate_spec.py` e `validate_tasks.py` com 0 erros
- **In-progress**: nenhum código; `firmware/` ainda não existe
- **Next step**: aprovação das tasks → `validate_tasks.py tirolesa-trips --execute` → T1
- **Blockers**: aprovação das tasks
- **Uncommitted files**: `.specs/` inteira (nunca commitada), `.claude/`
