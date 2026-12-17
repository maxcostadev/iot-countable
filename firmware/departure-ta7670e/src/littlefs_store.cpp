#include "littlefs_store.h"

#include <LittleFS.h>

namespace {
bool ensureDir(const char* dir) { return LittleFS.exists(dir) || LittleFS.mkdir(dir); }
}  // namespace

bool LittleFsStore::mount() {
    if (!LittleFS.begin(false) || !ensureDir("/q") || !ensureDir("/dl")) return false;
    measure();
    return true;
}

bool LittleFsStore::format() { return LittleFS.format(); }

bool LittleFsStore::write(const char* path, const char* data, size_t len) {
    File file = LittleFS.open(path, "w");
    if (!file) return false;
    const size_t written = file.write(reinterpret_cast<const uint8_t*>(data), len);
    file.close();
    measure();
    return written == len;
}

bool LittleFsStore::read(const char* path, std::string* out) {
    File file = LittleFS.open(path, "r");
    if (!file || file.isDirectory()) return false;
    const size_t size = file.size();
    out->resize(size);
    const size_t got = size ? file.read(reinterpret_cast<uint8_t*>(&(*out)[0]), size) : 0;
    file.close();
    return got == size;
}

bool LittleFsStore::rename(const char* from, const char* to) { return LittleFS.rename(from, to); }

bool LittleFsStore::remove(const char* path) {
    const bool removed = LittleFS.remove(path);
    measure();
    return removed;
}

bool LittleFsStore::list(const char* dir, std::vector<std::string>* names) {
    File root = LittleFS.open(dir);
    if (!root || !root.isDirectory()) return false;
    for (File file = root.openNextFile(); file; file = root.openNextFile()) {
        if (!file.isDirectory()) names->push_back(file.name());  // só o nome, sem o caminho
    }
    return true;
}

void LittleFsStore::measure() {
    const size_t total = LittleFS.totalBytes();
    const size_t used = LittleFS.usedBytes();
    free_ = total > used ? total - used : 0;
}
