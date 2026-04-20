#pragma once
#include <FS.h>
#include <SPIFFS.h>
#include <cstdint>
#include "lib/EpubParser.h"
#include "lib/BookProgress.h"

enum class BookType { None, Txt, Epub };

class BookReader {
public:
    BookReader();
    ~BookReader();

    bool open(const char* path);
    void close();
    bool isOpen() const { return m_type != BookType::None; }
    BookType type() const { return m_type; }

    // Plain text lines
    int getPageLines(int page, const char* outLines[], int maxLines);
    bool goToPage(int page);
    bool nextPage();
    bool prevPage();

    int currentPage() const { return m_currentPage; }
    int totalPages() const { return m_totalPages; }
    float progress() const; // 0-100

    const char* title() const;
    const char* author() const;
    int chapterCount() const;
    const char* chapterTitle(int idx) const;
    int currentChapter() const { return m_currentChapter; }
    bool goToChapter(int chIdx);
    bool goToProgress(float pct);

    void saveProgress();
    void loadProgress();

    // For EPUB
    EpubParser* epub() { return &m_epub; }

private:
    // Line buffers (MAX_LINES chars per line, max chars per line is 58 on 400px display)
    static constexpr int MAX_LINES = 22;
    static constexpr int MAX_CHARS_PER_LINE = 64;
    char m_lineBuf[MAX_LINES][MAX_CHARS_PER_LINE];
    const char* m_linesBuf[MAX_LINES];

    // Page navigation
    int m_currentPage;
    int m_totalPages;
    int m_currentChapter;
    uint32_t m_bytePos;  // byte position in TXT file for resume

    // Book type & source
    BookType m_type;
    File m_txtFile;
    EpubParser m_epub;

    // Working buffer for EPUB plain text (16KB)
    char m_textBuf[16384];

    void computePages();
    int loadTxtPage(int page);
    int loadEpubPage(int page);
    int linesPerPage_() const;
};
