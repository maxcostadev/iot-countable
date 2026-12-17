// IFileStore sobre o LittleFS da partição de dados (STO-03, EDGE-03).
// Sem mutex próprio: a TripQueue já serializa o acesso.
#pragma once

#include "file_store.h"

class LittleFsStore : public IFileStore {
public:
    // Não formata sozinho: quem decide é a TripQueue (EDGE-03).
    bool mount() override;
    bool format() override;
    bool write(const char* path, const char* data, size_t len) override;
    bool read(const char* path, std::string* out) override;
    bool rename(const char* from, const char* to) override;
    bool remove(const char* path) override;
    bool list(const char* dir, std::vector<std::string>* names) override;
    // Valor guardado: medir o espaço percorre o sistema de arquivos, e a fila pergunta
    // a cada corte do feixe. Atualizado depois de gravar, apagar e montar.
    size_t freeBytes() override { return free_; }

private:
    void measure();

    size_t free_ = 0;
};
