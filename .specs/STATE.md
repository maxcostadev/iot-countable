# Project State

## Decisions

### AD-001: Firmwares em pastas PlatformIO independentes com core testável
- **status**: active
- **date**: 2026-11-05
- **decision**: Cada placa tem o próprio projeto em `firmware/<nome>/`. As regras ficam em `lib/core/`, sem dependência do Arduino, e são testadas com `pio test -e native`; `src/` só contém os adaptadores de hardware. O protocolo LoRa é copiado entre as pastas, e o CI verifica se as cópias são idênticas.
- **rationale**: O usuário pediu as firmwares separadas "para não misturar nada" e confirmou a cópia do header LoRa com o mesmo teste em cada pasta.

## Handoff

- **Feature**: tirolesa-trips (`.specs/features/tirolesa-trips/`)
- **Phase / Task**: Execute - T1–T50 commitadas (revisão 9 da spec); os 5 achados do Verifier das revisões 7 e 8 estão fechados
- **Completed**: firmwares das duas placas compilam; o R200 recebe a lista de canais fora de 907,5–915 MHz no boot; nada gravado em placa; sem `git push`
- **In-progress**: nenhum
- **Next step**: bancada (16 checks `Proof: walk`), e só então escrever a linha `**Walked:**` e rodar `check_proofs.py` e `validate_verification.py`
- **Blockers**: placas para o walk; decisão do usuário sobre quais 2 EPCs ficam quando há mais; uma mutação (`TagWindow` sem a janela salva) só é pega na bancada (C106)
- **Uncommitted files**: `proofs.md`, regravado a cada `check_proofs.py` (`.claude/` excluída em `.git/info/exclude`)
