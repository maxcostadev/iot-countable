#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "tag_window.h"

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

static const uint32_t BEAM = 100000;

static std::vector<std::string> logged(const EventLog& log) { return log.snapshot(); }

void test_rfid02_window_is_minus2000_to_plus2000() {
    EventLog log;
    TagWindow window(log);
    window.add("AA01", BEAM - 2001);
    window.add("AA02", BEAM - 2000);
    window.add("AA03", BEAM);
    window.add("AA04", BEAM + 2000);
    window.add("AA05", BEAM + 2001);

    TagList list;
    TEST_ASSERT_EQUAL_UINT(3, window.collect(BEAM, &list));
    TEST_ASSERT_EQUAL_UINT8(3, list.count);
    TEST_ASSERT_EQUAL_STRING("AA02", list.tags[0]);
    TEST_ASSERT_EQUAL_STRING("AA03", list.tags[1]);
    TEST_ASSERT_EQUAL_STRING("AA04", list.tags[2]);
}

void test_rfid03_repeated_epc_counted_once() {
    EventLog log;
    TagWindow window(log);
    // cinco leituras, inclusive separadas por mais de 1 s
    const uint32_t at[] = {BEAM - 1900, BEAM - 1850, BEAM, BEAM + 1500, BEAM + 1550};
    for (uint32_t ms : at) window.add("E2801170200012345678ABCD", ms);

    TagList list;
    TEST_ASSERT_EQUAL_UINT(1, window.collect(BEAM, &list));
    TEST_ASSERT_EQUAL_STRING("E2801170200012345678ABCD", list.tags[0]);
}

void test_rfid05_window_without_reads_returns_zero() {
    EventLog log;
    TagWindow window(log);
    TagList list = {3, {}};
    TEST_ASSERT_EQUAL_UINT(0, window.collect(BEAM, &list));
    TEST_ASSERT_EQUAL_UINT8(0, list.count);
    window.add("AA01", BEAM - 9000);
    TEST_ASSERT_EQUAL_UINT(0, window.collect(BEAM, &list));
}

void test_rfid02_continuous_reading_keeps_the_start_of_the_window() {
    EventLog log;
    TagWindow window(log);
    window.add("AA01", BEAM - 2000);  // capacete que só aparece no começo
    for (uint32_t ms = BEAM - 2000; ms <= BEAM + 2000; ms += 10) {
        window.add("BB01", ms);
        window.add("BB02", ms);
    }
    TagList list;
    TEST_ASSERT_EQUAL_UINT(3, window.collect(BEAM, &list));
    TEST_ASSERT_EQUAL_STRING("AA01", list.tags[0]);
}

void test_ninth_epc_is_dropped_and_logged() {
    EventLog log;
    TagWindow window(log);
    char epc[8];
    for (int i = 1; i <= 8; ++i) {
        snprintf(epc, sizeof(epc), "AA%02d", i);
        window.add(epc, BEAM + i);
    }
    TagList list;
    TEST_ASSERT_EQUAL_UINT(8, window.collect(BEAM, &list));
    TEST_ASSERT_EQUAL_UINT(0, logged(log).size());

    window.add("AA09", BEAM + 9);
    TEST_ASSERT_EQUAL_UINT(8, window.collect(BEAM, &list));
    TEST_ASSERT_EQUAL_STRING("AA01", list.tags[0]);
    TEST_ASSERT_EQUAL_STRING("AA08", list.tags[7]);
    TEST_ASSERT_EQUAL_UINT(1, logged(log).size());
    TEST_ASSERT_EQUAL_STRING("rfid: tag overflow", logged(log)[0].c_str());
}

void test_prune_drops_reads_older_than_4000ms() {
    EventLog log;
    TagWindow window(log);
    window.add("AA01", BEAM - 2000);
    window.prune(BEAM + 2000);  // 4000 ms: ainda vale
    TagList list;
    TEST_ASSERT_EQUAL_UINT(1, window.collect(BEAM, &list));
    window.prune(BEAM + 2001);
    TEST_ASSERT_EQUAL_UINT(0, window.collect(BEAM, &list));
}

void test_edge02_window_across_millis_rollover() {
    EventLog log;
    TagWindow window(log);
    const uint32_t beam = 500;  // a janela começa antes da volta
    window.add("AA01", beam - 2001);
    window.add("AA02", beam - 2000);
    window.add("AA03", beam + 2000);
    TagList list;
    TEST_ASSERT_EQUAL_UINT(2, window.collect(beam, &list));
    TEST_ASSERT_EQUAL_STRING("AA02", list.tags[0]);
    TEST_ASSERT_EQUAL_STRING("AA03", list.tags[1]);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_rfid02_window_is_minus2000_to_plus2000);
    RUN(test_rfid03_repeated_epc_counted_once);
    RUN(test_rfid05_window_without_reads_returns_zero);
    RUN(test_rfid02_continuous_reading_keeps_the_start_of_the_window);
    RUN(test_ninth_epc_is_dropped_and_logged);
    RUN(test_prune_drops_reads_older_than_4000ms);
    RUN(test_edge02_window_across_millis_rollover);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
