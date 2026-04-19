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
    // Line buffers
    static constexpr int MAX_LINES = 40;
    static constexpr int MAX_LINES_BUF = 20;
    char m_epubLineBuf[MAX_LINES][256];
    const char* m_linesBuf[MAX_LINES_BUF];

    // Page navigation
    int m_currentPage;
    int m_totalPages;
    int m_currentChapter;
    uint32_t m_bytePos;

    // Book type & source
    BookType m_type;
    File m_txtFile;
    EpubParser m_epub;

    void computePages();
    int loadTxtPage(int page);
    int loadEpubPage(int page);
    int linesPerPage_() const;
};
