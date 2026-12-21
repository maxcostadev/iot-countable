#include <string.h>
#include <unity.h>

#include "beam_filter.h"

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

static const uint32_t DEBOUNCE = 50;

struct Cuts {
    int count;
    uint32_t at;  // instante do último corte
};

// Faz poll a cada 1 ms em [from, to), como o loop do firmware.
static void pollRange(BeamFilter& filter, uint32_t from, uint32_t to, Cuts& cuts) {
    for (uint32_t now = from; now != to; ++now) {
        uint32_t at = 0;
        if (filter.poll(now, &at)) {
            ++cuts.count;
            cuts.at = at;
        }
    }
}

// Um pulso: abre em `openAt`, fecha `width` ms depois e segue fechado por 200 ms.
static Cuts pulse(uint32_t openAt, uint32_t width) {
    BeamFilter filter(DEBOUNCE);
    Cuts cuts = {0, 0};
    filter.onEdge(true, openAt);
    pollRange(filter, openAt, openAt + width, cuts);
    filter.onEdge(false, openAt + width);
    pollRange(filter, openAt + width, openAt + width + 200, cuts);
    return cuts;
}

void test_beam02_open_at_least_debounce_is_one_cut() {
    const uint32_t widths[] = {50, 200};
    for (int i = 0; i < 2; ++i) {
        const Cuts cuts = pulse(1000, widths[i]);
        TEST_ASSERT_EQUAL_INT(1, cuts.count);
        TEST_ASSERT_EQUAL_UINT32(1000, cuts.at);
    }
}

void test_beam03_open_shorter_than_debounce_is_discarded() {
    TEST_ASSERT_EQUAL_INT(0, pulse(1000, 10).count);
    TEST_ASSERT_EQUAL_INT(0, pulse(1000, 49).count);
}

void test_cut_is_reported_while_beam_is_still_open() {
    BeamFilter filter(DEBOUNCE);
    filter.onEdge(true, 1000);
    uint32_t at = 0;
    TEST_ASSERT_FALSE(filter.poll(1049, &at));
    TEST_ASSERT_TRUE(filter.poll(1050, &at));
    TEST_ASSERT_EQUAL_UINT32(1000, at);
    TEST_ASSERT_FALSE(filter.poll(60000, &at));  // um corte por abertura
}

void test_pulse_closed_before_first_poll_still_counts() {
    BeamFilter filter(DEBOUNCE);
    filter.onEdge(true, 1000);
    filter.onEdge(false, 1200);
    uint32_t at = 0;
    TEST_ASSERT_TRUE(filter.poll(1300, &at));
    TEST_ASSERT_EQUAL_UINT32(1000, at);
}

void test_bounce_on_close_does_not_make_second_cut() {
    BeamFilter filter(DEBOUNCE);
    Cuts cuts = {0, 0};
    filter.onEdge(true, 1000);
    pollRange(filter, 1000, 1200, cuts);
    filter.onEdge(false, 1200);
    pollRange(filter, 1200, 1249, cuts);
    filter.onEdge(true, 1249);  // fechado por 49 ms
    pollRange(filter, 1249, 1500, cuts);
    TEST_ASSERT_EQUAL_INT(1, cuts.count);

    // fechado por 50 ms rearma
    filter.onEdge(false, 1500);
    filter.onEdge(true, 1550);
    pollRange(filter, 1550, 1700, cuts);
    TEST_ASSERT_EQUAL_INT(2, cuts.count);
    TEST_ASSERT_EQUAL_UINT32(1550, cuts.at);
}

void test_repeated_level_does_not_restart_the_opening() {
    BeamFilter filter(DEBOUNCE);
    filter.onEdge(true, 1000);
    filter.onEdge(true, 1040);
    uint32_t at = 0;
    TEST_ASSERT_TRUE(filter.poll(1050, &at));
    TEST_ASSERT_EQUAL_UINT32(1000, at);
}

void test_edge_newer_than_poll_time_is_not_a_cut() {
    // a interrupção pode registrar a borda depois de o loop ler o millis()
    BeamFilter filter(DEBOUNCE);
    filter.onEdge(true, 1001);
    uint32_t at = 0;
    TEST_ASSERT_FALSE(filter.poll(1000, &at));
}

void test_filter_across_millis_rollover() {
    const Cuts longPulse = pulse(0xFFFFFFE0u, 50);  // fecha depois da volta
    TEST_ASSERT_EQUAL_INT(1, longPulse.count);
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFE0u, longPulse.at);
    TEST_ASSERT_EQUAL_INT(0, pulse(0xFFFFFFE0u, 49).count);
}

void test_cal02_last_cuts_with_duration_and_result() {
    BeamFilter filter(DEBOUNCE);
    TEST_ASSERT_EQUAL_UINT(0, filter.lastCuts().size());
    Cuts cuts = {0, 0};
    // aberturas de 30 e 120 ms, cada uma seguida de 200 ms fechado
    filter.onEdge(true, 1000);
    pollRange(filter, 1000, 1030, cuts);
    filter.onEdge(false, 1030);
    pollRange(filter, 1030, 1230, cuts);
    filter.onEdge(true, 1230);
    pollRange(filter, 1230, 1350, cuts);
    filter.onEdge(false, 1350);
    pollRange(filter, 1350, 1550, cuts);
    const std::vector<BeamCut> two = filter.lastCuts();
    TEST_ASSERT_EQUAL_UINT(2, two.size());
    TEST_ASSERT_EQUAL_UINT32(120, two[0].durationMs);
    TEST_ASSERT_TRUE(two[0].counted);
    TEST_ASSERT_EQUAL_UINT32(30, two[1].durationMs);
    TEST_ASSERT_FALSE(two[1].counted);
    TEST_ASSERT_EQUAL_INT(1, cuts.count);
}

void test_cal02_short_opening_after_a_counted_one_is_not_counted() {
    BeamFilter filter(DEBOUNCE);
    Cuts cuts = {0, 0};
    // abertura de 120 ms (conta), 200 ms fechado, abertura de 30 ms (não conta)
    filter.onEdge(true, 1000);
    pollRange(filter, 1000, 1120, cuts);
    filter.onEdge(false, 1120);
    pollRange(filter, 1120, 1320, cuts);
    filter.onEdge(true, 1320);
    pollRange(filter, 1320, 1350, cuts);
    filter.onEdge(false, 1350);
    pollRange(filter, 1350, 1550, cuts);
    const std::vector<BeamCut> last = filter.lastCuts();
    TEST_ASSERT_EQUAL_UINT(2, last.size());
    TEST_ASSERT_EQUAL_UINT32(30, last[0].durationMs);
    TEST_ASSERT_FALSE(last[0].counted);
    TEST_ASSERT_TRUE(last[1].counted);
    TEST_ASSERT_EQUAL_INT(1, cuts.count);
}

void test_cal02_keeps_only_the_five_most_recent_cuts() {
    BeamFilter filter(DEBOUNCE);
    Cuts cuts = {0, 0};
    uint32_t t = 1000;
    for (uint32_t width = 101; width <= 107; ++width) {  // 7 aberturas, todas contam
        filter.onEdge(true, t);
        pollRange(filter, t, t + width, cuts);
        filter.onEdge(false, t + width);
        pollRange(filter, t + width, t + width + 200, cuts);
        t += width + 200;
    }
    const std::vector<BeamCut> last = filter.lastCuts();
    TEST_ASSERT_EQUAL_UINT(5, last.size());
    for (uint32_t i = 0; i < 5; ++i) {
        TEST_ASSERT_EQUAL_UINT32(107 - i, last[i].durationMs);
        TEST_ASSERT_TRUE(last[i].counted);
    }
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_beam02_open_at_least_debounce_is_one_cut);
    RUN(test_beam03_open_shorter_than_debounce_is_discarded);
    RUN(test_cut_is_reported_while_beam_is_still_open);
    RUN(test_pulse_closed_before_first_poll_still_counts);
    RUN(test_bounce_on_close_does_not_make_second_cut);
    RUN(test_repeated_level_does_not_restart_the_opening);
    RUN(test_edge_newer_than_poll_time_is_not_a_cut);
    RUN(test_filter_across_millis_rollover);
    RUN(test_cal02_last_cuts_with_duration_and_result);
    RUN(test_cal02_short_opening_after_a_counted_one_is_not_counted);
    RUN(test_cal02_keeps_only_the_five_most_recent_cuts);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
