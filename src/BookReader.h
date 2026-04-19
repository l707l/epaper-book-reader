#ifndef BOOK_READER_H
#define BOOK_READER_H

#include <FS.h>
#include <SPIFFS.h>

class BookReader {
public:
    BookReader();

    bool openFile(const char* path);
    void closeFile();
    bool isOpen() const { return m_file && m_file.available(); }

    // Page navigation (0-indexed)
    int pageCount() const { return m_totalPages; }
    int currentPage() const { return m_currentPage; }
    float progress() const; // 0-100%

    // Get lines for a given page (returns number of lines filled)
    int getPageLines(int page, const char* outLines[], int maxLines);

    bool goToPage(int page);
    bool nextPage();
    bool prevPage();

    const char* currentFilename() const { return m_filename; }
    uint32_t fileSize() const { return m_fileSize; }

    // Jump to percentage (0-100)
    bool goToProgress(float pct);

private:
    File m_file;
    char m_filename[MAX_FILENAME_LEN + 1];
    uint32_t m_fileSize;
    int m_totalPages;
    int m_currentPage;
    uint32_t m_bytePos; // approximate byte offset of current page start

    // Line buffer for current page
    static constexpr int MAX_LINES_BUFFER = 20;
    const char* m_linesBuf[MAX_LINES_BUFFER];

    // Compute total pages based on file size
    void computePages();
    // Load a specific page into buffer, returns line count
    int loadPage(int page);
    // Get displayable line count per page
    int linesPerPage() const;
};

#endif // BOOK_READER_H
