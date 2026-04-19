#include "FileManager.h"
#include "Config.h"
#include <cstring>

char FileManager::m_sizeBuf[16];

FileManager::FileManager() : m_initialized(false) {}

bool FileManager::begin() {
    if (m_initialized) return true;
    m_initialized = SPIFFS.begin(true);
    if (!m_initialized) return false;

    // Ensure books directory exists
    if (!SPIFFS.exists(SPIFFS_BOOK_PATH)) {
        SPIFFS.mkdir(SPIFFS_BOOK_PATH);
    }
    return true;
}

int FileManager::listBooks(BookEntry entries[], int maxEntries) {
    if (!m_initialized) return 0;

    File root = SPIFFS.open("/");
    if (!root) return 0;

    int count = 0;
    File file = root.openNextFile();
    while (file && count < maxEntries) {
        if (!file.isDirectory()) {
            const char* name = file.name();
            // Check extension
            size_t len = strlen(name);
            bool isTxt = false;
            if (len > 4) {
                const char* ext = name + len - 4;
                if (strcasecmp(ext, ".txt") == 0 ||
                    strcasecmp(ext, ".TXT") == 0) {
                    isTxt = true;
                }
            }
            // Also check subdir /books
            if (strncmp(name, "/books/", 7) == 0 || strncmp(name, "books/", 6) == 0) {
                isTxt = true;
                name = strrchr(name, '/');
                if (!name) name = file.name();
                else name++; // skip '/'
            }

            if (isTxt) {
                strncpy(entries[count].name, name, MAX_FILENAME_LEN);
                entries[count].name[MAX_FILENAME_LEN] = 0;

                // Full path
                snprintf(entries[count].path, sizeof(entries[count].path),
                         "/%s", file.name());
                entries[count].size = file.size();
                count++;
            }
        }
        file = root.openNextFile();
    }
    root.close();

    // Sort alphabetically (simple bubble sort)
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (strcasecmp(entries[i].name, entries[j].name) > 0) {
                BookEntry tmp = entries[i];
                entries[i] = entries[j];
                entries[j] = tmp;
            }
        }
    }

    return count;
}

bool FileManager::fileExists(const char* path) {
    return SPIFFS.exists(path);
}

const char* FileManager::formatSize(uint32_t bytes) {
    if (bytes < 1024) {
        snprintf(m_sizeBuf, sizeof(m_sizeBuf), "%d B", bytes);
    } else if (bytes < 1024 * 1024) {
        snprintf(m_sizeBuf, sizeof(m_sizeBuf), "%d KB", bytes / 1024);
    } else {
        snprintf(m_sizeBuf, sizeof(m_sizeBuf), "%.1f MB", bytes / (1024.0f * 1024.0f));
    }
    return m_sizeBuf;
}
