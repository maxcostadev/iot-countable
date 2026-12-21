// IFileStore em memória, para os testes.
#pragma once

#include <map>

#include "file_store.h"

class MemFileStore : public IFileStore {
public:
    std::map<std::string, std::string> files;
    size_t free = 1024 * 1024;
    bool mountable = true;  // false até format()
    int formats = 0;

    bool mount() override { return mountable; }
    bool format() override {
        ++formats;
        files.clear();
        mountable = true;
        return true;
    }
    bool write(const char* path, const char* data, size_t len) override {
        files[path] = std::string(data, len);
        return true;
    }
    bool read(const char* path, std::string* out) override {
        if (!files.count(path)) return false;
        *out = files[path];
        return true;
    }
    bool rename(const char* from, const char* to) override {
        if (!files.count(from)) return false;
        files[to] = files[from];
        files.erase(from);
        return true;
    }
    bool remove(const char* path) override { return files.erase(path) > 0; }
    bool list(const char* dir, std::vector<std::string>* names) override {
        const std::string prefix = std::string(dir) + "/";
        names->clear();
        // fora de ordem, como um sistema de arquivos pode listar
        for (auto it = files.rbegin(); it != files.rend(); ++it) {
            const auto& file = *it;
            if (file.first.compare(0, prefix.size(), prefix) == 0) {
                names->push_back(file.first.substr(prefix.size()));
            }
        }
        return true;
    }
    size_t freeBytes() override { return free; }
};
