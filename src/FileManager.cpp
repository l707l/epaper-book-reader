#include "FileManager.h"
#include "Config.h"
#include <cstring>

char FileManager::m_sizeBuf[16];

FileManager::FileManager() : m_init(false) {}

bool FileManager::begin() {
    if (m_init) return true;
    m_init = SPIFFS.begin(true);

    // Create books directory
    if (!SPIFFS.exists(BOOKS_DIR)) {
        SPIFFS.mkdir(BOOKS_DIR);
    }

#if STORAGE_SD
    // SD card init would go here
    // SD.begin(SD_CS_PIN);
#endif

    return m_init;
}

BookFileType FileManager::fileType(const char* name) {
    size_t len = strlen(name);
    if (len < 4) return BookFileType::Unknown;
    const char* ext = name + len - 4;
    if (strcasecmp(ext, ".txt") == 0) return BookFileType::Txt;
    if (strcasecmp(ext, ".epub") == 0) return BookFileType::Epub;
    if (strcasecmp(ext, ".TXT") == 0) return BookFileType::Txt;
    if (strcasecmp(ext, ".EPUB") == 0) return BookFileType::Epub;
    return BookFileType::Unknown;
}

bool FileManager::isBookFile(const char* name) {
    return fileType(name) != BookFileType::Unknown;
}

int FileManager::listBooks(BookEntry entries[], int maxEntries) {
    if (!m_init) return 0;

    // Try /books directory first
    File root = SPIFFS.open(BOOKS_DIR);
    if (!root) {
        root = SPIFFS.open("/");
        if (!root) return 0;
    }

    int count = 0;

    auto processFile = [&](File& f, const char* relPath) {
        if (count >= maxEntries) return;
        if (f.isDirectory()) return;

        const char* name = f.name();
        BookFileType t = fileType(name);
        if (t == BookFileType::Unknown) return;

        const char* basename = strrchr(name, '/');
        if (basename) basename++;
        else basename = name;

        strncpy(entries[count].name, basename, MAX_FILENAME_LEN);
        entries[count].name[MAX_FILENAME_LEN] = 0;
        snprintf(entries[count].path, sizeof(entries[count].path), "%s/%s",
                 BOOKS_DIR, basename);
        entries[count].size = f.size();
        entries[count].type = t;
        count++;
    };

    // Iterate /books first
    File dir = SPIFFS.open(BOOKS_DIR);
    if (dir) {
        File f = dir.openNextFile();
        while (f && count < maxEntries) {
            processFile(f, BOOKS_DIR);
            f = dir.openNextFile();
        }
        dir.close();
    }

    // Also scan root
    File rootDir = SPIFFS.open("/");
    if (rootDir) {
        File f = rootDir.openNextFile();
        while (f && count < maxEntries) {
            const char* name = f.name();
            if (strncmp(name, "/books/", 7) != 0 && strcmp(name, "/books") != 0) {
                processFile(f, "/");
            }
            f = rootDir.openNextFile();
        }
        rootDir.close();
    }
    root.close();

    // Sort alphabetically, EPUBs first then TXTs
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (entries[j].type > entries[i].type ||
                (entries[j].type == entries[i].type &&
                 strcasecmp(entries[j].name, entries[i].name) < 0)) {
                BookEntry tmp = entries[i];
                entries[i] = entries[j];
                entries[j] = tmp;
            }
        }
    }

    return count;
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

int FileManager::countBooks() {
    BookEntry tmp[MAX_FILES];
    return listBooks(tmp, MAX_FILES);
}
