# portal-ui verification

**Verdict**: FAIL
**Mutations**: 3 - probed C2, C27, C32 (0 killed, 3 survived)
**Proofs**: `proofs.md` at fef0fb8
**Verifier**: independent sub-agent (author != verifier)

Mutations ran through `mutate.py --spec mutations.json`, not `check_proofs.py --mutations`, so
`proofs.md` was not rewritten; it has no mutation table until the post-fix run.

Pending, not a finding: the C21 hardware walk and the 10-minute T19 run (no board connected). The
screen pictures are judged separately (`screens.md`).

## Findings

| Finding | Evidence | Fix | Closed |
| --- | --- | --- | --- |
| C32 (UI-32): the test cannot fail. Settings re-read on every poll overwrites the typed text and `ui32` stays green | mutation `if (values \|\| loading.current) return` -> `if (loading.current) return` not killed. `Settings.test.jsx` advances `wait(6000)` inside one `act`, so effects flush only at its end and the assertion runs before the re-read resolves. A throwaway copy with `wait(2000); wait(0)` twice passes at HEAD and fails on the mutation (`Trocada` instead of `Meio-dig`) | step the clock poll by poll, with a `wait(0)` after each, before asserting the typed value; also assert `/api/config` was requested once | d6e4d87 |
| C2 (UI-02): nothing proves a login opens Início after a session was lost on another tab | mutation dropping `setTab('inicio')` in `App.jsx` `onLogin` not killed by the whole Vitest suite; `ui02` only logs in from a fresh load, where the tab is already Início | test: open Histórico, answer 401, log in, assert Início has `aria-current="page"` (passes at HEAD) | d6e4d87 |
| C27 (UI-27): no test proves `/api/status`, which drives `Falta reiniciar`, counts the reader settings on the departure | mutation `restartNeeded(saved, status.config, departure_)` -> `(..., false)` in `portal.cpp` not killed by `test_portal`; the core test calls `restartNeeded` directly and the route test changes no reader field | in `test_portal`, save only `rfid_window_ms` on a departure portal and assert `"restartNeeded":true` from `/api/status` (holds at HEAD) | d6e4d87 |

## Own examples (all held at HEAD)

- Cookie: `session=` after or before other cookies answers 200; `xsession=<token>` answers 401.
- UI-27: changing only `rfid_window_ms` or `rfid_tx_power_dbm` gives `restartNeeded: true` in `/api/status`.
- UI-17: two HTTP 503 answers show no notice, the third does.
- UI-02 / UI-13: login after a 401 on Histórico opens Início; a queue of 1000 reads `viagens aguardando envio`.
