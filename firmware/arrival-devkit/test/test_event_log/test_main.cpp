#include <string.h>
#include <unity.h>

#include <stdio.h>

#include "event_log.h"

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

static void logNumbered(ILog& log, int from, int to) {
    char msg[16];
    for (int i = from; i <= to; ++i) {
        snprintf(msg, sizeof(msg), "evento %d", i);
        log.log(msg);
    }
}

void test_cfg09_keeps_last_20_events() {
    EventLog log;
    logNumbered(log, 1, 20);
    TEST_ASSERT_EQUAL_UINT(20, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("evento 1", log.snapshot().front().c_str());

    logNumbered(log, 21, 21);  // o 21º descarta o mais antigo
    TEST_ASSERT_EQUAL_UINT(20, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("evento 2", log.snapshot().front().c_str());
    TEST_ASSERT_EQUAL_STRING("evento 21", log.snapshot().back().c_str());
}

void test_events_come_oldest_first_and_are_copied() {
    EventLog log;
    TEST_ASSERT_EQUAL_UINT(0, log.snapshot().size());
    char msg[] = "primeiro";
    log.log(msg);
    msg[0] = 'X';  // o log não pode depender do buffer de quem chamou
    log.log("segundo");
    const std::vector<std::string> events = log.snapshot();
    TEST_ASSERT_EQUAL_UINT(2, events.size());
    TEST_ASSERT_EQUAL_STRING("primeiro", events[0].c_str());
    TEST_ASSERT_EQUAL_STRING("segundo", events[1].c_str());
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_cfg09_keeps_last_20_events);
    RUN(test_events_come_oldest_first_and_are_copied);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
