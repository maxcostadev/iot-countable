# Project State

## Decisions

### AD-001: Firmwares em pastas PlatformIO independentes com core testável
- **status**: active
- **date**: 2026-11-05
- **decision**: Cada placa tem o próprio projeto em `firmware/<nome>/`. As regras ficam em `lib/core/`, sem dependência do Arduino, e são testadas com `pio test -e native`; `src/` só contém os adaptadores de hardware. O protocolo LoRa é copiado entre as pastas, e o CI verifica se as cópias são idênticas.
- **rationale**: O usuário pediu as firmwares separadas "para não misturar nada" e confirmou a cópia do header LoRa com o mesmo teste em cada pasta.

## Handoff

- **Feature**: tirolesa-trips (`.specs/features/tirolesa-trips/`)
- **Phase / Task**: Execute - T1–T33 commitadas; Verifier rodado e 6 dos 7 achados fechados; máximo de 2 passageiros (RFID-08); `check_proofs.py --mutations`: 71 verificações passam, 12 de bancada pendentes, 3 de 3 mutações mortas
- **Completed**: firmwares das duas placas compilam; nada gravado em placa; sem `git push`
- **In-progress**: nenhum
- **Next step**: decisão do usuário sobre quais 2 EPCs ficam quando há mais, e a região do R200; bancada (checks `Proof: walk`), e só então escrever a linha `**Walked:**` e rodar `check_proofs.py` e `validate_verification.py`
- **Blockers**: placas para o walk; duas decisões do usuário
- **Uncommitted files**: nenhum (`.claude/` excluída em `.git/info/exclude`)
