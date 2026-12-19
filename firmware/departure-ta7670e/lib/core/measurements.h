// Medições para calibrar, copiadas das tarefas que as colhem para a página do portal
// (CAL-01..06). Valores e instantes em millis; a interface formata e escreve `sem medição`.
// A cópia é protegida por um mutex próprio, que só cobre a cópia da struct (SYNC-10, CFG-10).
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

struct MeasuredCut {
    uint32_t durationMs;
    bool counted;
};

struct MeasuredTag {
    std::string epc;
    uint32_t lastMs;  // última leitura
};

struct Measurements {
    uint32_t nowMs = 0;  // quando a cópia foi tirada; as idades saem dela
    bool hasTripDuration = false;
    uint32_t tripDurationMs = 0;  // última viagem concluída (só na partida)
    std::vector<MeasuredCut> cuts;  // mais recente primeiro
    std::vector<MeasuredTag> tags;  // só na partida; mais recente primeiro
    bool readerResponding = false;  // só na partida
    bool hasSignal = false;
    int signalDbm = 0;
    uint32_t signalMs = 0;  // quando a última mensagem LoRa válida chegou
};
