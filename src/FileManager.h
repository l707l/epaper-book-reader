#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <vector>
#include <FS.h>
#include <SPIFFS.h>

struct BookEntry {
    char name[MAX_FILENAME_LEN + 1];
    char path[128 + MAX_FILENAME_LEN];
    uint32_t size;
};

class FileManager {
public:
    FileManager();

    bool begin();
    int listBooks(BookEntry entries[], int maxEntries);
    bool fileExists(const char* path);

    // Format bytes to human readable string (stored in static buffer)
    static const char* formatSize(uint32_t bytes);

private:
    bool m_initialized;
    static char m_sizeBuf[16];
};

#endif // FILE_MANAGER_H
