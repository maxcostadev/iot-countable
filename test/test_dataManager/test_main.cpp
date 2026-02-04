/**
 * Testes Unitários - DataManager
 * 
 * Testa funcionalidades de cache, persistência e filtragem de dados
 */

#include <unity.h>
#include "dataManager.h"

DataManager* dataManager;

void setUp(void) {
    // Executado antes de cada teste
    dataManager = new DataManager();
}

void tearDown(void) {
    // Executado após cada teste
    delete dataManager;
}

// Teste: Inicialização do DataManager
void test_dataManager_initialization(void) {
    bool result = dataManager->begin();
    TEST_ASSERT_TRUE(result);
}

// Teste: Adicionar contagem
void test_add_count(void) {
    unsigned long timestamp = 12345;
    unsigned long unixTimestamp = 1738713600;
    
    bool result = dataManager->addCount(timestamp, unixTimestamp);
    TEST_ASSERT_TRUE(result);
    
    uint32_t total, synced, unsynced;
    float cacheUsage;
    dataManager->getStats(total, synced, unsynced, cacheUsage);
    
    TEST_ASSERT_EQUAL_UINT32(1, total);
    TEST_ASSERT_EQUAL_UINT32(1, unsynced);
}

// Teste: Múltiplas contagens
void test_multiple_counts(void) {
    for (int i = 0; i < 10; i++) {
        dataManager->addCount(i * 1000, 1738713600 + i);
    }
    
    uint32_t total, synced, unsynced;
    float cacheUsage;
    dataManager->getStats(total, synced, unsynced, cacheUsage);
    
    TEST_ASSERT_EQUAL_UINT32(10, total);
}

// Teste: Marcar como sincronizado
void test_mark_synced(void) {
    dataManager->addCount(1000, 1738713600);
    dataManager->addCount(2000, 1738713601);
    dataManager->addCount(3000, 1738713602);
    
    uint32_t total, synced, unsynced;
    float cacheUsage;
    
    // Marcar primeiras 2 como sincronizadas
    dataManager->markCountsAsSynced(2);
    
    dataManager->getStats(total, synced, unsynced, cacheUsage);
    TEST_ASSERT_EQUAL_UINT32(3, total);
    TEST_ASSERT_EQUAL_UINT32(2, synced);
    TEST_ASSERT_EQUAL_UINT32(1, unsynced);
}

// Teste: Cache overflow (limite de contagens)
void test_cache_limit(void) {
    // Adicionar mais que o limite (simulando 1000 contagens)
    for (int i = 0; i < 1100; i++) {
        dataManager->addCount(i * 100, 1738713600 + i);
    }
    
    uint32_t total, synced, unsynced;
    float cacheUsage;
    dataManager->getStats(total, synced, unsynced, cacheUsage);
    
    // Cache deve estar próximo ou no limite
    TEST_ASSERT_TRUE(cacheUsage > 90.0);
}

// Teste: Filtragem por dia
void test_filter_by_day(void) {
    // Adicionar contagens em dias diferentes
    // 2026-02-04 00:00:00 = 1738627200
    // 2026-02-04 12:00:00 = 1738670400
    // 2026-02-05 00:00:00 = 1738713600
    
    dataManager->addCount(1000, 1738627200); // Dia 4
    dataManager->addCount(2000, 1738670400); // Dia 4
    dataManager->addCount(3000, 1738713600); // Dia 5
    
    uint32_t count = dataManager->getCountsForDay(2026, 2, 4);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    
    count = dataManager->getCountsForDay(2026, 2, 5);
    TEST_ASSERT_EQUAL_UINT32(1, count);
}

// Teste: Filtragem por mês
void test_filter_by_month(void) {
    dataManager->addCount(1000, 1738627200); // Fevereiro 2026
    dataManager->addCount(2000, 1738627300); // Fevereiro 2026
    dataManager->addCount(3000, 1741305600); // Março 2026
    
    uint32_t count = dataManager->getCountsForMonth(2026, 2);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    
    count = dataManager->getCountsForMonth(2026, 3);
    TEST_ASSERT_EQUAL_UINT32(1, count);
}

// Teste: Hourly breakdown
void test_hourly_breakdown(void) {
    uint8_t hourly[24];
    
    // Adicionar contagens em diferentes horas do mesmo dia
    // 2026-02-04 08:00:00 = 1738656000
    // 2026-02-04 09:30:00 = 1738661400
    // 2026-02-04 09:45:00 = 1738662300
    
    dataManager->addCount(1000, 1738656000); // 08h
    dataManager->addCount(2000, 1738661400); // 09h
    dataManager->addCount(3000, 1738662300); // 09h
    
    dataManager->getHourlyBreakdown(2026, 2, 4, hourly);
    
    TEST_ASSERT_EQUAL_UINT8(1, hourly[8]);  // 1 contagem às 08h
    TEST_ASSERT_EQUAL_UINT8(2, hourly[9]);  // 2 contagens às 09h
    TEST_ASSERT_EQUAL_UINT8(0, hourly[10]); // 0 contagens às 10h
}

// Teste: Reset de dados
void test_reset(void) {
    dataManager->addCount(1000, 1738713600);
    dataManager->addCount(2000, 1738713601);
    
    uint32_t total, synced, unsynced;
    float cacheUsage;
    dataManager->getStats(total, synced, unsynced, cacheUsage);
    TEST_ASSERT_EQUAL_UINT32(2, total);
    
    dataManager->reset();
    
    dataManager->getStats(total, synced, unsynced, cacheUsage);
    TEST_ASSERT_EQUAL_UINT32(0, total);
    TEST_ASSERT_EQUAL_UINT32(0, synced);
    TEST_ASSERT_EQUAL_UINT32(0, unsynced);
}

void setup() {
    UNITY_BEGIN();
    
    RUN_TEST(test_dataManager_initialization);
    RUN_TEST(test_add_count);
    RUN_TEST(test_multiple_counts);
    RUN_TEST(test_mark_synced);
    RUN_TEST(test_cache_limit);
    RUN_TEST(test_filter_by_day);
    RUN_TEST(test_filter_by_month);
    RUN_TEST(test_hourly_breakdown);
    RUN_TEST(test_reset);
    
    UNITY_END();
}

void loop() {
    // Não usado em testes
}
