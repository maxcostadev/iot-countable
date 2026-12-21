// Acesso do portal depois do login (UI-05..07): um só, encerrado por Sair, por um login novo ou
// por 30 min sem request. Fica só na memória.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

// Preenche `buffer` com bytes aleatórios; na placa é o esp_fill_random.
typedef void (*RandomFill)(void* buffer, size_t length);

class PortalSessions {
public:
    static const uint32_t IDLE_MS = 1800000;

    explicit PortalSessions(RandomFill random) : random_(random) {}

    // Abre um acesso, encerrando o anterior; devolve o token de 32 caracteres hexadecimais.
    std::string open(uint32_t nowMs);
    // true com o token do acesso aberto; renova o prazo.
    bool valid(const std::string& token, uint32_t nowMs);
    void close(const std::string& token);
    // Encerra o acesso parado. Chamado no laço, para o prazo não dar a volta com o millis().
    void expire(uint32_t nowMs);

private:
    RandomFill random_;
    std::string token_;  // vazio = sem acesso
    uint32_t lastMs_ = 0;
};
