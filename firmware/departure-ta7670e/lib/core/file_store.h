// Sistema de arquivos da fila: LittleFS no hardware, MemFileStore no native.
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

class IFileStore {
public:
    virtual ~IFileStore() {}
    // Monta e garante que os diretórios /q e /dl existem.
    virtual bool mount() = 0;
    virtual bool format() = 0;
    // Cria ou substitui o arquivo inteiro; false se não gravou tudo.
    virtual bool write(const char* path, const char* data, size_t len) = 0;
    virtual bool read(const char* path, std::string* out) = 0;
    virtual bool rename(const char* from, const char* to) = 0;
    virtual bool remove(const char* path) = 0;
    // Só os nomes dos arquivos de `dir`, sem o caminho, em qualquer ordem.
    virtual bool list(const char* dir, std::vector<std::string>* names) = 0;
    virtual size_t freeBytes() = 0;
};
