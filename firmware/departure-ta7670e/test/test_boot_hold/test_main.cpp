#include <string.h>
#include <unity.h>

#include "boot_hold.h"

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

void test_cfg08_fires_once_at_10s() {
    BootHold hold;
    TEST_ASSERT_FALSE(hold.poll(true, 500));
    TEST_ASSERT_FALSE(hold.poll(true, 10499));  // 9999 ms
    TEST_ASSERT_TRUE(hold.poll(true, 10500));   // 10000 ms
    TEST_ASSERT_FALSE(hold.poll(true, 10501));
    TEST_ASSERT_FALSE(hold.poll(true, 60000));
}

void test_release_restarts_the_count() {
    BootHold hold;
    TEST_ASSERT_FALSE(hold.poll(true, 0));
    TEST_ASSERT_FALSE(hold.poll(false, 9999));
    TEST_ASSERT_FALSE(hold.poll(true, 10000));
    TEST_ASSERT_FALSE(hold.poll(true, 19999));
    TEST_ASSERT_TRUE(hold.poll(true, 20000));
    // um novo pressionamento dispara de novo
    TEST_ASSERT_FALSE(hold.poll(false, 21000));
    TEST_ASSERT_FALSE(hold.poll(true, 22000));
    TEST_ASSERT_TRUE(hold.poll(true, 32000));
}

void test_edge02_hold_across_millis_rollover() {
    BootHold hold;
    const uint32_t start = 0xFFFFF000u;
    TEST_ASSERT_FALSE(hold.poll(true, start));
    TEST_ASSERT_FALSE(hold.poll(true, start + 9999u));
    TEST_ASSERT_TRUE(hold.poll(true, start + 10000u));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_cfg08_fires_once_at_10s);
    RUN(test_release_restarts_the_count);
    RUN(test_edge02_hold_across_millis_rollover);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
