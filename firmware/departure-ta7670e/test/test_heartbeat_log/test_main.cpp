#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "heartbeat_log.h"

// `-a <nome>` roda um único teste; um nome inexistente faz a suíte falhar.
static const char* g_filter = nullptr;
static int g_selected = 0;
#define RUN(test)                                           \
    do {                                                    \
        if (!g_filter || strcmp(g_filter, #test) == 0) {    \
            ++g_selected;                                   \
            RUN_TEST(test);                                 \
        }                                                   \
    } while (0)

void setUp() {}
void tearDown() {}

static const uint32_t BOOT = 7;
static const int64_t EPOCH = 1793898000;  // 2026-11-05T14:00:00-03:00
static const uint32_t FIVE_MIN = 300000;

struct Rig {
    EventLog log;
    TripClock clock{log, BOOT};
    HeartbeatLog hb{log, clock, BOOT};
};

static void assertRow(const AbsenceRow& row, const char* start, const char* end,
                      const char* duration, const char* reason) {
    TEST_ASSERT_EQUAL_STRING(start, row.start.c_str());
    TEST_ASSERT_EQUAL_STRING(end, row.end.c_str());
    TEST_ASSERT_EQUAL_STRING(duration, row.duration.c_str());
    TEST_ASSERT_EQUAL_STRING(reason, row.reason.c_str());
}

void test_hb01_absence_opens_after_5min_with_failed_attempt() {
    Rig rig;
    rig.clock.fromNtp(EPOCH, 1000);  // o heartbeat de 1000 ms é 14:00:00
    rig.hb.accepted(1000);
    rig.hb.failed(HbFailure::NoWifi, 0, 301000 - 1000);
    rig.hb.tick(1000 + FIVE_MIN - 1);
    TEST_ASSERT_EQUAL_UINT(0, rig.hb.rows(1000 + FIVE_MIN - 1).size());
    rig.hb.tick(1000 + FIVE_MIN);
    const std::vector<AbsenceRow> rows = rig.hb.rows(1000 + FIVE_MIN);
    TEST_ASSERT_EQUAL_UINT(1, rows.size());
    TEST_ASSERT_EQUAL_STRING("2026-11-05 14:00:00", rows[0].start.c_str());

    // sem nenhum heartbeat aceito, a contagem parte do boot
    Rig boot;
    boot.clock.fromNtp(EPOCH, 0);
    boot.hb.failed(HbFailure::NoWifi, 0, 5000);
    boot.hb.tick(FIVE_MIN - 1);
    TEST_ASSERT_EQUAL_UINT(0, boot.hb.rows(FIVE_MIN - 1).size());
    boot.hb.tick(FIVE_MIN);
    const std::vector<AbsenceRow> fromBoot = boot.hb.rows(FIVE_MIN);
    TEST_ASSERT_EQUAL_UINT(1, fromBoot.size());
    TEST_ASSERT_EQUAL_STRING("2026-11-05 14:00:00", fromBoot[0].start.c_str());
}

void test_hb01_failure_resolved_before_5min_makes_no_absence() {
    Rig rig;
    rig.hb.accepted(0);
    rig.hb.failed(HbFailure::NoApiResponse, 0, 100000);
    rig.hb.accepted(200000);
    rig.hb.tick(200000 + FIVE_MIN);
    TEST_ASSERT_EQUAL_UINT(0, rig.hb.rows(200000 + FIVE_MIN).size());
    // 5 min sem tentativa em falha também não é ausência
    rig.hb.tick(200000 + 2 * FIVE_MIN);
    TEST_ASSERT_EQUAL_UINT(0, rig.hb.rows(200000 + 2 * FIVE_MIN).size());
}

void test_hb02_accepted_heartbeat_closes_absence() {
    Rig rig;
    rig.clock.fromNtp(EPOCH, 0);
    rig.hb.failed(HbFailure::NoWifi, 0, 1000);
    rig.hb.tick(FIVE_MIN);
    rig.hb.accepted(600000);  // 14:10:00
    const std::vector<AbsenceRow> rows = rig.hb.rows(900000);
    TEST_ASSERT_EQUAL_UINT(1, rows.size());
    assertRow(rows[0], "2026-11-05 14:00:00", "2026-11-05 14:10:00", "10 min 0 s", "sem Wi-Fi");
    // um novo heartbeat aceito não mexe na ausência já encerrada
    rig.hb.accepted(900000);
    TEST_ASSERT_EQUAL_STRING("2026-11-05 14:10:00", rig.hb.rows(900000)[0].end.c_str());
}

void test_hb03_reason_is_the_last_attempt() {
    Rig rig;
    rig.hb.failed(HbFailure::NoWifi, 0, 1000);
    rig.hb.tick(FIVE_MIN);
    TEST_ASSERT_EQUAL_STRING("sem Wi-Fi", rig.hb.rows(FIVE_MIN)[0].reason.c_str());
    rig.hb.failed(HbFailure::NoApiResponse, 0, 301000);
    TEST_ASSERT_EQUAL_STRING("sem resposta da API", rig.hb.rows(FIVE_MIN)[0].reason.c_str());
    rig.hb.failed(HbFailure::ApiStatus, 503, 601000);
    TEST_ASSERT_EQUAL_STRING("API respondeu 503", rig.hb.rows(FIVE_MIN)[0].reason.c_str());
    rig.hb.failed(HbFailure::NotConfigured, 0, 901000);
    TEST_ASSERT_EQUAL_STRING("API não configurada", rig.hb.rows(FIVE_MIN)[0].reason.c_str());
    // depois de encerrada, a ausência guarda o motivo da última falha
    rig.hb.accepted(1000000);
    TEST_ASSERT_EQUAL_STRING("API não configurada", rig.hb.rows(FIVE_MIN)[0].reason.c_str());
}

void test_hb05_open_absence_reads_em_andamento() {
    Rig rig;
    rig.clock.fromNtp(EPOCH, 0);
    rig.hb.failed(HbFailure::NoWifi, 0, 1000);
    rig.hb.tick(FIVE_MIN);
    assertRow(rig.hb.rows(FIVE_MIN)[0], "2026-11-05 14:00:00", "em andamento", "5 min 0 s", "sem Wi-Fi");
    // a duração acompanha o relógio enquanto a ausência está aberta
    TEST_ASSERT_EQUAL_STRING("1 h 2 min 5 s", rig.hb.rows(3725000)[0].duration.c_str());
    TEST_ASSERT_EQUAL_STRING("em andamento", rig.hb.rows(3725000)[0].end.c_str());
}

void test_hb09_without_time_shows_sem_hora_and_duration() {
    Rig rig;  // relógio sem hora
    rig.hb.failed(HbFailure::NoWifi, 0, 1000);
    rig.hb.tick(FIVE_MIN);
    assertRow(rig.hb.rows(FIVE_MIN)[0], "sem hora", "em andamento", "5 min 0 s", "sem Wi-Fi");
    rig.hb.accepted(645000);
    assertRow(rig.hb.rows(645000)[0], "sem hora", "sem hora", "10 min 45 s", "sem Wi-Fi");
}

void test_hb10_times_are_converted_when_clock_becomes_valid() {
    Rig rig;
    rig.hb.failed(HbFailure::NoWifi, 0, 1000);
    rig.hb.tick(FIVE_MIN);
    rig.hb.accepted(600000);
    TEST_ASSERT_EQUAL_STRING("sem hora", rig.hb.rows(600000)[0].start.c_str());
    rig.clock.fromNtp(EPOCH + 3600, 700000);  // 700000 ms = 15:00:00
    rig.hb.tick(700000);
    // início = 0 ms = 14:48:20; fim = 600000 ms = 14:58:20
    assertRow(rig.hb.rows(700000)[0], "2026-11-05 14:48:20", "2026-11-05 14:58:20", "10 min 0 s",
              "sem Wi-Fi");
}

void test_edge02_absence_opens_across_millis_rollover() {
    Rig rig;
    const uint32_t before = 0xFFFFFFFFu - 100000;  // 100 s antes da volta
    rig.hb.accepted(before);
    rig.hb.failed(HbFailure::NoWifi, 0, before + 1000);
    rig.hb.tick(before + FIVE_MIN - 1);
    TEST_ASSERT_EQUAL_UINT(0, rig.hb.rows(before + FIVE_MIN - 1).size());
    const uint32_t after = before + FIVE_MIN;  // já depois da volta
    TEST_ASSERT_TRUE(after < before);
    rig.hb.tick(after);
    TEST_ASSERT_EQUAL_UINT(1, rig.hb.rows(after).size());
    TEST_ASSERT_EQUAL_STRING("5 min 0 s", rig.hb.rows(after)[0].duration.c_str());
    rig.hb.accepted(after + 60000);
    TEST_ASSERT_EQUAL_STRING("6 min 0 s", rig.hb.rows(after + 60000)[0].duration.c_str());
}

void test_rows_are_newest_first() {
    Rig rig;
    rig.hb.failed(HbFailure::ApiStatus, 500, 1000);
    rig.hb.tick(FIVE_MIN);
    rig.hb.accepted(400000);
    rig.hb.failed(HbFailure::ApiStatus, 503, 401000);
    rig.hb.tick(400000 + FIVE_MIN);
    const std::vector<AbsenceRow> rows = rig.hb.rows(800000);
    TEST_ASSERT_EQUAL_UINT(2, rows.size());
    TEST_ASSERT_EQUAL_STRING("API respondeu 503", rows[0].reason.c_str());
    TEST_ASSERT_EQUAL_STRING("API respondeu 500", rows[1].reason.c_str());
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_hb01_absence_opens_after_5min_with_failed_attempt);
    RUN(test_hb01_failure_resolved_before_5min_makes_no_absence);
    RUN(test_hb02_accepted_heartbeat_closes_absence);
    RUN(test_hb03_reason_is_the_last_attempt);
    RUN(test_hb05_open_absence_reads_em_andamento);
    RUN(test_hb09_without_time_shows_sem_hora_and_duration);
    RUN(test_hb10_times_are_converted_when_clock_becomes_valid);
    RUN(test_edge02_absence_opens_across_millis_rollover);
    RUN(test_rows_are_newest_first);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
