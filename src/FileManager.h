#pragma once
#include <vector>
#include <FS.h>
#include <SPIFFS.h>

enum class BookFileType { Unknown, Txt, Epub };

struct BookEntry {
    char name[MAX_FILENAME_LEN + 1];
    char path[192 + MAX_FILENAME_LEN];
    uint32_t size;
    BookFileType type;
};

class FileManager {
public:
    FileManager();

    bool begin();
    int listBooks(BookEntry entries[], int maxEntries);
    int countBooks();

    static bool isBookFile(const char* name);
    static BookFileType fileType(const char* name);
    static const char* formatSize(uint32_t bytes);

private:
    bool m_init;
    static char m_sizeBuf[16];
};

#endif // FILE_MANAGER_H
