# portal-ui proofs

**HEAD**: 541a0e2
**Tree**: clean
**Result**: 77 pass, 1 fail; mutations 3 killed, 0 not

| Check | Proof | Ran | Passed | Result |
| --- | --- | --- | --- | --- |
| C1 | `browser captures/phone-entrar.running.png` | - | - | pass |
| C1 | `browser captures/desktop-entrar.running.png` | - | - | pass |
| C2 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui02_login_opens_a_session` | count unknown | - | pass |
| C2 | `cd portal-ui && npx vitest run src/screens/Login.test.jsx -t "ui02 a valid login opens Início"` | 2 | 2 | pass |
| C3 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui03_wrong_login_is_401_without_sessio` | count unknown | - | pass |
| C3 | `cd portal-ui && npx vitest run src/screens/Login.test.jsx -t "ui03 a wrong login shows the message"` | 1 | 1 | pass |
| C4 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui04_api_without_session_returns_only_` | count unknown | - | pass |
| C5 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui05_logout_ends_only_that_session` | count unknown | - | pass |
| C5 | `cd portal-ui && npx vitest run src/App.test.jsx -t "ui05 Sair shows the login"` | 1 | 1 | pass |
| C6 | `pio test -d firmware/departure-ta7670e -e native -f test_portal_sessions -a test_ui06_session_ends_after_30_mi` | count unknown | - | pass |
| C7 | `pio test -d firmware/departure-ta7670e -e native -f test_portal_sessions -a test_ui07_new_login_ends_the_previ` | count unknown | - | pass |
| C8 | `cd portal-ui && npx vitest run src/App.test.jsx -t "ui08 a 401 shows the login"` | 1 | 1 | pass |
| C9 | `browser captures/phone-inicio.running.png` | - | - | pass |
| C9 | `browser captures/desktop-inicio.running.png` | - | - | pass |
| C10 | `browser captures/phone-inicio-chegada.running.png` | - | - | pass |
| C10 | `pio test -d firmware/arrival-devkit -e native -f test_portal_json -a test_ui10_arrival_status_has_no_departure` | count unknown | - | pass |
| C11 | `browser captures/phone-inicio-sem-internet.running.png` | - | - | pass |
| C11 | `cd portal-ui && npx vitest run src/screens/Home.test.jsx -t "ui11 without network shows the board own network"` | 1 | 1 | pass |
| C12 | `cd portal-ui && npx vitest run src/screens/Home.test.jsx -t "ui12 an open absence shows the API notice"` | 1 | 1 | pass |
| C13 | `cd portal-ui && npx vitest run src/screens/Home.test.jsx -t "ui13 an empty queue reads tudo enviado"` | 1 | 1 | pass |
| C14 | `browser captures/phone-inicio-dark.running.png` | - | - | pass |
| C15 | `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui15 polls every 2000 ms while visible"` | 1 | 1 | pass |
| C16 | `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui16 does not poll while hidden"` | 1 | 1 | pass |
| C17 | `browser captures/phone-inicio-placa-fora.running.png` | - | - | pass |
| C17 | `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui17 the third failure in a row raises the notice"` | 1 | 1 | pass |
| C18 | `cd portal-ui && npx vitest run src/useStatus.test.jsx -t "ui18 one answer clears the notice"` | 1 | 1 | pass |
| C19 | `browser captures/phone-medicoes.running.png` | - | - | pass |
| C19 | `browser captures/phone-medicoes-dark.running.png` | - | - | pass |
| C19 | `browser captures/desktop-medicoes.running.png` | - | - | pass |
| C20 | `cd portal-ui && npx vitest run src/screens/Measures.test.jsx -t "ui20 keeps the CAL texts"` | 1 | 1 | pass |
| C21 | `walk - na bancada, com a aba Medições aberta, cortar o feixe 20 vezes: o serial mostra 20 beam, cada lora tx D` | - | - | **no Walked line** |
| C22 | `browser captures/phone-configuracoes.running.png` | - | - | pass |
| C22 | `browser captures/desktop-configuracoes.running.png` | - | - | pass |
| C22 | `pio test -d firmware/departure-ta7670e -e native -f test_portal_json -a test_ui22_config_shows_the_saved_value` | count unknown | - | pass |
| C23 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui23 the arrival has no reader group"` | 1 | 1 | pass |
| C24 | `browser captures/phone-configuracoes-erro.running.png` | - | - | pass |
| C24 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui24_rejected_field_is_named_and_nothi` | count unknown | - | pass |
| C24 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui24 a rejected field is marked and keeps the` | 1 | 1 | pass |
| C25 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui25_store_failure_is_500` | count unknown | - | pass |
| C25 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui25 a store failure shows the message"` | 1 | 1 | pass |
| C26 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui26 no answer shows the message"` | 1 | 1 | pass |
| C27 | `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_ui27_restart_needed_for_every_f` | count unknown | - | pass |
| C27 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui27 shows Falta reiniciar from the board ans` | 1 | 1 | pass |
| C28 | `browser captures/phone-reiniciar.running.png` | - | - | pass |
| C29 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui29_reboot_route_restarts` | count unknown | - | pass |
| C29 | `cd portal-ui && npx vitest run src/screens/Restart.test.jsx -t "ui29 shows the login once the board answers ag` | 1 | 1 | pass |
| C30 | `cd portal-ui && npx vitest run src/screens/Restart.test.jsx -t "ui30 cancel sends nothing"` | 1 | 1 | pass |
| C31 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui31 saving the network shows the message"` | 1 | 1 | pass |
| C32 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui32 polling keeps what is being typed"` | 1 | 1 | pass |
| C33 | `cd portal-ui && npx vitest run src/screens/Settings.test.jsx -t "ui33 Mostrar reveals the typed password"` | 1 | 1 | pass |
| C34 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui34_no_answer_has_passwords_or_api_se` | count unknown | - | pass |
| C35 | `browser captures/phone-historico.running.png` | - | - | pass |
| C35 | `browser captures/desktop-historico.running.png` | - | - | pass |
| C36 | `pio test -d firmware/departure-ta7670e -e native -f test_portal_json -a test_ui36_absences_newest_first_with_o` | count unknown | - | pass |
| C36 | `cd portal-ui && npx vitest run src/screens/History.test.jsx -t "ui36 keeps the HB texts"` | 1 | 1 | pass |
| C37 | `cd portal-ui && npx vitest run src/events.test.js -t "ui37 every firmware message has a phrase"` | 1 | 1 | pass |
| C38 | `cd portal-ui && npx vitest run src/screens/History.test.jsx -t "ui38 the arrival shows only events"` | 1 | 1 | pass |
| C39 | `cd portal-ui && npx playwright test -g "ui39 loads everything from the board"` | 1 | - | pass |
| C40 | `cd portal-ui && npx vitest run build.test.js -t "ui40 the page fits in 40960 bytes"` | 1 | 1 | pass |
| C41 | `pio run -d firmware/departure-ta7670e -e t-a7670e` | count unknown | - | pass |
| C41 | `pio run -d firmware/arrival-devkit -e esp32dev` | count unknown | - | pass |
| C42 | `cd portal-ui && npx playwright test -g "ui42 no screen overflows from 320 to 1280 px"` | 2 | - | pass |
| C43 | `cd portal-ui && npx playwright test -g "ui43 tabs move to the side at 900 px"` | 1 | - | pass |
| C44 | `cd portal-ui && npx playwright test -g "ui44 reduced motion stops the drawing"` | 1 | - | pass |
| C45 | `cd portal-ui && npx playwright test -g "ui45 every control works from the keyboard"` | 1 | - | pass |
| C46 | `pio test -d firmware/departure-ta7670e -e native -f test_portal_json -a test_ui46_special_characters_survive_t` | count unknown | - | pass |
| C46 | `cd portal-ui && npx vitest run src/screens/History.test.jsx -t "ui46 board text is never markup"` | 1 | 1 | pass |
| C47 | `cd portal-ui && npx vitest run src/App.test.jsx -t "ui47 shows Carregando before the first answer"` | 1 | 1 | pass |
| C48 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_ui48_unknown_path_is_404` | count unknown | - | pass |
| Build | `pio run -d firmware/departure-ta7670e -e t-a7670e` | - | - | pass |
| Build | `pio run -d firmware/arrival-devkit -e esp32dev` | - | - | pass |
| Build | `pio test -d firmware/departure-ta7670e -e native` | - | - | pass |
| Build | `pio test -d firmware/arrival-devkit -e native` | - | - | pass |
| Build | `cd portal-ui && npx vitest run` | - | - | pass |
| Build | `cd portal-ui && npx playwright test` | - | - | pass |
| Build | `bash scripts/check-shared-copies.sh` | - | - | pass |
| Build | `bash scripts/check-arrival-no-api.sh` | - | - | pass |
| Build | `bash scripts/check-portal-page.sh` | - | - | pass |

## Mutations

| Mutation | Location | Killed |
| --- | --- | --- |
| UI-02: login no longer goes back to Inicio (keeps the previous tab) | `portal-ui/src/App.jsx:38` | yes |
| UI-27: /api/status ignores the reader settings in the restart notice | `firmware/departure-ta7670e/lib/core/portal.cpp:76` | yes |
| UI-32: settings are re-read on every poll | `portal-ui/src/screens/Settings.jsx:47` | yes |
