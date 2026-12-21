# tirolesa-trips proofs

**HEAD**: 2a3141b
**Tree**: clean
**Result**: 99 pass, 16 fail; mutations 2 killed, 1 not

| Check | Proof | Ran | Passed | Result |
| --- | --- | --- | --- | --- |
| C1 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep01_beam_opens_trip_with_` | count unknown | - | pass |
| C2 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep02_beam_within_3000ms_is` | count unknown | - | pass |
| C3 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep03_beam_after_window_wit` | count unknown | - | pass |
| C4 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep04_open_trip_emits_depar` | count unknown | - | pass |
| C5 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep05_timeout_closes_incomp` | count unknown | - | pass |
| C6 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_dep06_storage_full_ignores_` | count unknown | - | pass |
| C7 | `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr01_depart_arms_for_timeout` | count unknown | - | pass |
| C8 | `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr02_beam_when_armed_sends_arri` | count unknown | - | pass |
| C9 | `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr03_beam_when_disarmed_is_orph` | count unknown | - | pass |
| C10 | `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr04_beam_within_3000ms_after_a` | count unknown | - | pass |
| C11 | `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_arr05_armed_timeout_disarms_and_` | count unknown | - | pass |
| C12 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_lora01_valid_arrived_is_ack` | count unknown | - | pass |
| C13 | `pio test -d firmware/departure-ta7670e -e native -f test_reliable_sender -a test_lora02_resends_every_1500ms_u` | count unknown | - | pass |
| C14 | `pio test -d firmware/departure-ta7670e -e native -f test_lora_protocol -a test_lora05_rejects_bad_crc_and_wron` | count unknown | - | pass |
| C15 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_rfid04_body_has_passengers_and_reco` | count unknown | - | pass |
| C16 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_rfid05_no_tags_gives_one_passenger` | count unknown | - | pass |
| C17 | `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_rfid02_window_is_minus2000_to_plus` | count unknown | - | pass |
| C18 | `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_rfid03_repeated_epc_counted_once` | count unknown | - | pass |
| C19 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_rfid06_arrived_before_windo` | count unknown | - | pass |
| C20 | `pio test -d firmware/arrival-devkit -e native -f test_arrival_machine -a test_lora04_duplicate_depart_acks_wit` | count unknown | - | pass |
| C21 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_lora03_duplicate_arrived_ac` | count unknown | - | pass |
| C22 | `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec -a test_rfid01_parser_extracts_epc_from_sl` | count unknown | - | pass |
| C23 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_sto01_end_is_rx_minus_delay` | count unknown | - | pass |
| C24 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_sto02_formats_iso8601_minus_0300` | count unknown | - | pass |
| C25 | `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec -a test_rfid07_region_power_and_multipoll_` | count unknown | - | pass |
| C26 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_queue -a test_sto03_queue_survives_restart` | count unknown | - | pass |
| C27 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_sto04_converts_millis_after_time_sa` | count unknown | - | pass |
| C28 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_sto05_unknown_time_is_1970_plus_dur` | count unknown | - | pass |
| C29 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_sto06_record_stores_epochs_` | count unknown | - | pass |
| C30 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_sto06_stored_epoch_used_in_later_bo` | count unknown | - | pass |
| C31 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync01_enqueue_triggers_rou` | count unknown | - | pass |
| C32 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync02_round_every_5min_whi` | count unknown | - | pass |
| C33 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync03_round_starts_with_he` | count unknown | - | pass |
| C34 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync04_failed_heartbeat_sen` | count unknown | - | pass |
| C35 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync05_sends_oldest_first_w` | count unknown | - | pass |
| C36 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync06_2xx_and_409_remove_f` | count unknown | - | pass |
| C37 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync07_400_422_move_to_dead` | count unknown | - | pass |
| C38 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync08_5xx_or_timeout_stops` | count unknown | - | pass |
| C39 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync09_rejects_non_https_ba` | count unknown | - | pass |
| C40 | `walk - na bancada, com o Wi-Fi sem internet, o serial mostra beam e lora tx DEPART com diferença < 50 ms enqua` | - | - | **no Walked line** |
| C41 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync11_key_in_header_never_` | count unknown | - | pass |
| C42 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync12_heartbeat_every_5min` | count unknown | - | pass |
| C43 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_sync13_missing_key_sends_no` | count unknown | - | pass |
| C44 | `walk - com cada placa conectada ao roteador, o celular ainda vê e entra em <DEVICE_ID>-setup com AP_PASSWORD` | - | - | **no Walked line** |
| C45 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg02_every_route_requires_login` | count unknown | - | pass |
| C46 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg03_wrong_user_or_password_is_401_wi` | count unknown | - | pass |
| C47 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_clk01_rtc_write_at_most_once_per_h` | count unknown | - | pass |
| C48 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_clk02_rtc_with_osf0_gives_valid_ti` | count unknown | - | pass |
| C49 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_clk03_osf1_is_invalid_until_ntp_an` | count unknown | - | pass |
| C50 | `walk - na bancada, fonte de 12,0 V e de 14,6 V na entrada, placa e R200 ligados só pelo conversor, contagem pe` | - | - | **no Walked line** |
| C51 | `walk - multímetro no 5 V da entrada da T-A7670E durante 1 min de leitura contínua com tags na antena` | - | - | **no Walked line** |
| C52 | `walk - desligar e religar no interruptor; o serial de cada placa mostra boot: reason= e, na partida, bootId= i` | - | - | **no Walked line** |
| C53 | `walk - na bancada, fonte de 12 V na entrada da chegada, DevKit ligado só pelo conversor, DEPART arma e o corte` | - | - | **no Walked line** |
| C54 | `walk - com o interruptor desligado, o LED da fotocélula e o da placa apagam e o multímetro mostra 0 V na saída` | - | - | **no Walked line** |
| C55 | `walk - multímetro no GPIO 12 em 0 V após o boot e o LED do modem apagado` | - | - | **no Walked line** |
| C56 | `walk - com o pull-up de 10 kΩ ligado, cortar o feixe com a mão gera beam no serial das duas placas` | - | - | **no Walked line** |
| C57 | `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_beam02_open_at_least_debounce_is_` | count unknown | - | pass |
| C58 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_edge01_five_failed_rounds_r` | count unknown | - | pass |
| C59 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_edge02_window_and_timeout_a` | count unknown | - | pass |
| C60 | `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_beam03_open_shorter_than_debounce` | count unknown | - | pass |
| C61 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_queue -a test_edge03_mount_failure_formats_once` | count unknown | - | pass |
| C62 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_clock -a test_edge04_missing_rtc_uses_ntp_only_a` | count unknown | - | pass |
| C63 | `walk - as duas placas na bancada, lora: begin ok no serial de cada uma e uma viagem completa registrada` | - | - | **no Walked line** |
| C64 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg04_saving_wifi_stores_and_connects` | count unknown | - | pass |
| C65 | `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg05_saved_params_apply_on_nex` | count unknown | - | pass |
| C66 | `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg06_out_of_range_rejects_whol` | count unknown | - | pass |
| C67 | `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg07_new_credentials_required_` | count unknown | - | pass |
| C68 | `pio test -d firmware/departure-ta7670e -e native -f test_boot_hold -a test_cfg08_fires_once_at_10s` | count unknown | - | pass |
| C69 | `walk - com uma viagem na fila, segurar o BOOT por 10 s; a página volta aos padrões, a fila continua com 1 e o ` | - | - | **no Walked line** |
| C70 | `walk - salvar e recarregar a página enquanto o feixe é cortado; o serial mostra cada corte` | - | - | **no Walked line** |
| C71 | `pio test -d firmware/departure-ta7670e -e native -f test_wifi_supervisor -a test_cfg12_gives_up_after_30s_and_` | count unknown | - | pass |
| C72 | `pio test -d firmware/departure-ta7670e -e native -f test_wifi_supervisor -a test_cfg01_access_point_stays_on_w` | count unknown | - | pass |
| C73 | `bash scripts/check-arrival-no-api.sh` | count unknown | - | pass |
| C74 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg11_api_key_and_url_never_shown_or_a` | count unknown | - | pass |
| C75 | `pio test -d firmware/departure-ta7670e -e native -f test_event_log -a test_cfg09_keeps_last_20_events` | count unknown | - | pass |
| C76 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg09_status_page_shows_network_ip_eve` | count unknown | - | pass |
| C77 | `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_rfid08_at_most_two_passengers` | count unknown | - | pass |
| C78 | `pio test -d firmware/departure-ta7670e -e native -f test_trip_json -a test_rfid09_identified_tells_trips_with_` | count unknown | - | pass |
| C79 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_rfid10_completed_trip_witho` | count unknown | - | pass |
| C80 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_cfg14_counts_completed_trip` | count unknown | - | pass |
| C81 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg14_page_shows_trip_totals_by_type` | count unknown | - | pass |
| C82 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb01_absence_opens_after_5min_w` | count unknown | - | pass |
| C83 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb02_accepted_heartbeat_closes_` | count unknown | - | pass |
| C84 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb03_reason_is_the_last_attempt` | count unknown | - | pass |
| C85 | `pio test -d firmware/departure-ta7670e -e native -f test_sync_orchestrator -a test_hb03_every_round_reports_it` | count unknown | - | pass |
| C86 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb05_open_absence_reads_em_anda` | count unknown | - | pass |
| C87 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_hb04_page_lists_absences_newest_first` | count unknown | - | pass |
| C88 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb07_keeps_last_50_after_restar` | count unknown | - | pass |
| C89 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb08_open_absence_is_closed_at_` | count unknown | - | pass |
| C90 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb09_without_time_shows_sem_hor` | count unknown | - | pass |
| C91 | `pio test -d firmware/departure-ta7670e -e native -f test_heartbeat_log -a test_hb10_times_are_converted_when_c` | count unknown | - | pass |
| C92 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_hb06_empty_list_message_only_on_depart` | count unknown | - | pass |
| C93 | `walk - desligar o roteador por 10 min com a partida ligada; a página, aberta pela rede própria, mostra a ausên` | - | - | **no Walked line** |
| C94 | `pio test -d firmware/departure-ta7670e -e native -f test_departure_machine -a test_cal01_last_trip_duration` | count unknown | - | pass |
| C95 | `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_cal02_last_cuts_with_duration_and` | count unknown | - | pass |
| C96 | `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_cal03_last_five_distinct_tags` | count unknown | - | pass |
| C97 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cal_page_shows_measurements` | count unknown | - | pass |
| C98 | `pio test -d firmware/departure-ta7670e -e native -f test_reader_watchdog -a test_cal04_responding_within_5s_of` | count unknown | - | pass |
| C99 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cal06_missing_measurements_and_arrival` | count unknown | - | pass |
| C100 | `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_cfg15_window_size_is_configurable` | count unknown | - | pass |
| C104 | `pio test -d firmware/departure-ta7670e -e native -f test_tag_window -a test_cfg15_wide_window_keeps_reads_befo` | count unknown | - | pass |
| C105 | `pio test -d firmware/departure-ta7670e -e native -f test_beam_filter -a test_cal02_short_opening_after_a_count` | count unknown | - | pass |
| C106 | `walk - salvar 500 no portal da partida, reiniciar, passar o capacete e uma tag lida só ~1 s depois do corte: a` | - | - | **no Walked line** |
| C101 | `pio test -d firmware/departure-ta7670e -e native -f test_device_config -a test_cfg15_tag_window_range_only_on_` | count unknown | - | pass |
| C102 | `pio test -d firmware/departure-ta7670e -e native -f test_portal -a test_cfg15_tag_window_field_only_on_departu` | count unknown | - | pass |
| C103 | `walk - fazer uma viagem simulada com uma tag na antena e recarregar as duas páginas: duração, cortes, tag, lei` | - | - | **no Walked line** |
| C107 | `pio test -d firmware/departure-ta7670e -e native -f test_r200_codec -a test_rfid11_channel_list_stays_out_of_9` | count unknown | - | pass |
| C108 | `pio test -d firmware/departure-ta7670e -e native -f test_reader_watchdog -a test_rfid11_channels_are_set_befor` | count unknown | - | pass |
| C109 | `walk - ligar a partida pelo interruptor com uma tag na antena: o log mostra rfid: channels set, não mostra rfi` | - | - | **no Walked line** |
| Build | `pio run -d firmware/departure-ta7670e -e t-a7670e` | - | - | pass |
| Build | `pio run -d firmware/arrival-devkit -e esp32dev` | - | - | pass |
| Build | `pio test -d firmware/departure-ta7670e -e native` | - | - | pass |
| Build | `pio test -d firmware/arrival-devkit -e native` | - | - | pass |
| Build | `bash scripts/check-shared-copies.sh` | - | - | pass |
| Build | `bash scripts/check-arrival-no-api.sh` | - | - | pass |

## Mutations

| Mutation | Location | Killed |
| --- | --- | --- |
| prune keeps the default 4000 ms instead of 2 * RFID_WINDOW_MS | `firmware/departure-ta7670e/lib/core/tag_window.cpp:85` | yes |
| a new opening inherits contou from the previous one | `firmware/departure-ta7670e/lib/core/beam_filter.cpp:29` | yes |
| firmware ignores the saved RFID_WINDOW_MS | `firmware/departure-ta7670e/src/main.cpp:310` | no |
