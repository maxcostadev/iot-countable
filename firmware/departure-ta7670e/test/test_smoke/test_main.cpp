#include <string.h>
#include <unity.h>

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

void test_smoke_runs() {
    TEST_ASSERT_EQUAL_INT(4, 2 + 2);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_smoke_runs);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
