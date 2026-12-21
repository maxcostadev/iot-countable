#include <string.h>
#include <unity.h>

#include <string>

#include "portal_sessions.h"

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

static uint8_t g_seed = 0;

static void fakeRandom(void* buffer, size_t length) {
    uint8_t* bytes = static_cast<uint8_t*>(buffer);
    for (size_t i = 0; i < length; ++i) bytes[i] = static_cast<uint8_t>(g_seed + i);
    g_seed = static_cast<uint8_t>(g_seed + 0x40);
}

void setUp() { g_seed = 0; }
void tearDown() {}

void test_token_is_the_hex_of_16_random_bytes() {
    PortalSessions sessions(fakeRandom);
    TEST_ASSERT_EQUAL_STRING("000102030405060708090a0b0c0d0e0f", sessions.open(0).c_str());
    g_seed = 0xf0;
    TEST_ASSERT_EQUAL_STRING("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff", sessions.open(0).c_str());
}

void test_nothing_is_valid_without_an_open_session() {
    PortalSessions sessions(fakeRandom);
    TEST_ASSERT_FALSE(sessions.valid("", 0));
    TEST_ASSERT_FALSE(sessions.valid("000102030405060708090a0b0c0d0e0f", 0));
}

void test_ui05_close_ends_only_the_given_session() {
    PortalSessions sessions(fakeRandom);
    const std::string token = sessions.open(0);
    sessions.close("outro");
    sessions.close("");
    TEST_ASSERT_TRUE(sessions.valid(token, 1));
    sessions.close(token);
    TEST_ASSERT_FALSE(sessions.valid(token, 2));
}

void test_ui06_session_ends_after_30_min_idle() {
    PortalSessions sessions(fakeRandom);
    std::string token = sessions.open(1000);
    TEST_ASSERT_TRUE(sessions.valid(token, 1000 + 1799999));
    // o request renovou o prazo
    TEST_ASSERT_TRUE(sessions.valid(token, 1000 + 1799999 + 1799999));
    TEST_ASSERT_FALSE(sessions.valid(token, 1000 + 1799999 + 1799999 + 1800000));
    TEST_ASSERT_FALSE(sessions.valid(token, 1000 + 1799999 + 1799999 + 1800001));

    // na volta do contador de millis()
    const uint32_t before = 0xFFFFFFFFu - 1000;
    token = sessions.open(before);
    TEST_ASSERT_TRUE(sessions.valid(token, before + 1799999u));
    token = sessions.open(before);
    TEST_ASSERT_FALSE(sessions.valid(token, before + 1800000u));

    // expire encerra sem request, e o acesso não volta quando o contador dá a volta inteira
    token = sessions.open(5000);
    sessions.expire(5000 + 1799999);
    sessions.expire(5000 + 1800000);
    TEST_ASSERT_FALSE(sessions.valid(token, 5001));
}

void test_ui07_new_login_ends_the_previous_session() {
    PortalSessions sessions(fakeRandom);
    const std::string first = sessions.open(0);
    const std::string second = sessions.open(10);
    TEST_ASSERT_TRUE(first != second);
    TEST_ASSERT_FALSE(sessions.valid(first, 20));
    TEST_ASSERT_TRUE(sessions.valid(second, 20));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_token_is_the_hex_of_16_random_bytes);
    RUN(test_nothing_is_valid_without_an_open_session);
    RUN(test_ui05_close_ends_only_the_given_session);
    RUN(test_ui06_session_ends_after_30_min_idle);
    RUN(test_ui07_new_login_ends_the_previous_session);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
