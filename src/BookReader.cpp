#include "BookReader.h"
#include "Config.h"
#include "settings/Settings.h"
#include <cstring>
#include <cstdio>

BookReader::BookReader()
    : m_type(BookType::None)
    , m_currentPage(0), m_totalPages(0), m_currentChapter(0), m_bytePos(0)
{
    for (int i = 0; i < MAX_LINES; i++) m_linesBuf[i] = nullptr;
}

BookReader::~BookReader() { close(); }

bool BookReader::open(const char* path) {
    close();

    const char* ext = strrchr(path, '.');
    if (ext) ext++;
    else ext = "";

    if (strcasecmp(ext, "epub") == 0 || strcasecmp(ext, "EPUB") == 0) {
        m_type = BookType::Epub;
        if (!m_epub.open()) {
            m_type = BookType::None;
            return false;
        }
        computePages();
        loadEpubPage(0);
        return true;
    }

    // Default: plain text
    m_type = BookType::Txt;
    m_txtFile = SPIFFS.open(path, "r");
    if (!m_txtFile) {
        m_type = BookType::None;
        return false;
    }
    computePages();
    loadTxtPage(0);
    return true;
}

void BookReader::close() {
    if (m_type == BookType::Txt && m_txtFile) {
        m_txtFile.close();
    }
    if (m_type == BookType::Epub) {
        m_epub.close();
    }
    m_type = BookType::None;
    m_currentPage = 0;
    m_totalPages = 0;
    m_currentChapter = 0;
}

int BookReader::linesPerPage_() const {
    const ReaderSettings& s = g_settings.current();
    return s.linesPerPage();
}

void BookReader::computePages() {
    if (m_type == BookType::Txt) {
        uint32_t fsize = m_txtFile.size();
        int cpp = linesPerPage_() * DEFAULT_CHARS_PER_LINE;
        m_totalPages = max(1, (int)(fsize / cpp) + 1);
    } else if (m_type == BookType::Epub) {
        m_totalPages = max(1, m_epub.chapterCount());
    }
    m_currentPage = 0;
    m_currentChapter = 0;
}

bool BookReader::goToPage(int page) {
    if (page < 0 || page >= m_totalPages) return false;
    m_currentPage = page;
    if (m_type == BookType::Txt) loadTxtPage(page);
    else if (m_type == BookType::Epub) loadEpubPage(page);
    return true;
}

bool BookReader::nextPage() {
    if (m_currentPage >= m_totalPages - 1) return false;
    return goToPage(m_currentPage + 1);
}

bool BookReader::prevPage() {
    if (m_currentPage <= 0) return false;
    return goToPage(m_currentPage - 1);
}

bool BookReader::goToChapter(int chIdx) {
    if (m_type != BookType::Epub) return false;
    if (chIdx < 0 || chIdx >= m_epub.chapterCount()) return false;
    m_currentChapter = chIdx;
    return goToPage(chIdx);
}

bool BookReader::goToProgress(float pct) {
    pct = constrain(pct, 0.0f, 100.0f);
    int targetPage = (int)(pct * m_totalPages / 100.0f);
    return goToPage(targetPage);
}

float BookReader::progress() const {
    if (m_totalPages <= 1) return 0.0f;
    return (float)m_currentPage / (float)(m_totalPages - 1) * 100.0f;
}

const char* BookReader::title() const {
    if (m_type == BookType::Epub) return m_epub.metadata().title.c_str();
    return "Libro";
}

const char* BookReader::author() const {
    if (m_type == BookType::Epub) return m_epub.metadata().author.c_str();
    return "";
}

int BookReader::chapterCount() const {
    if (m_type == BookType::Epub) return m_epub.chapterCount();
    return 0;
}

const char* BookReader::chapterTitle(int idx) const {
    static const char* empty = "";
    if (m_type != BookType::Epub) return empty;
    if (idx < 0 || idx >= m_epub.chapterCount()) return empty;
    return m_epub.chapter(idx).title.c_str();
}

// ─── TXT ─────────────────────────────────────────────────────────────────────

int BookReader::loadTxtPage(int page) {
    static constexpr int CHARS_PER_LINE = DEFAULT_CHARS_PER_LINE;

    if (page == 0) {
        m_txtFile.seek(0, SeekSet);
    } else {
        // Estimate position
        uint32_t fsize = m_txtFile.size();
        uint32_t targetPos = (uint32_t)((uint64_t)page * fsize / m_totalPages);
        m_txtFile.seek(targetPos, SeekSet);
        // Discard partial line
        if (targetPos > 0) {
            int c;
            while ((c = m_txtFile.read()) != -1 && c != '\n' && c != '\r') {}
        }
    }

    m_bytePos = m_txtFile.position();
    m_currentPage = page;

    static char lineBufs[20][CHARS_PER_LINE + 4];
    int lineIdx = 0;
    const int lpp = linesPerPage_();

    while (lineIdx < 20) {
        int len = 0;
        int ch;
        bool hadContent = false;

        while (len < CHARS_PER_LINE - 1 && (ch = m_txtFile.read()) != -1) {
            if (ch == '\n' || ch == '\r') {
                if (ch == '\r' && m_txtFile.peek() == '\n') m_txtFile.read();
                break;
            }
            if (ch >= 32 || ch == '\t') {
                lineBufs[lineIdx][len++] = (char)ch;
                hadContent = true;
            }
        }

        if (!hadContent && m_txtFile.available() == 0) break;

        // Trim trailing spaces
        while (len > 0 && lineBufs[lineIdx][len - 1] == ' ') len--;
        lineBufs[lineIdx][len] = 0;

        m_linesBuf[lineIdx++] = lineBufs[lineIdx - 1];

        if (!m_txtFile.available() && len == 0) break;
    }

    return lineIdx;
}

// ─── EPUB ────────────────────────────────────────────────────────────────────

int BookReader::loadEpubPage(int page) {
    if (m_type != BookType::Epub) return 0;
    if (page < 0 || page >= m_epub.chapterCount()) return 0;

    m_currentPage = page;
    m_currentChapter = page;

    size_t htmlLen = m_epub.readChapter(page, m_textBuf, sizeof(m_textBuf) - 1);
    if (htmlLen == 0) return 0;

    // textBuf now contains word-wrapped plain text
    // Split into lines
    int outIdx = 0;
    int lineIdx = 0;
    int lastSpace = -1;
    int lineStart = 0;
    const int CPL = DEFAULT_CHARS_PER_LINE;

    for (int i = 0; i < (int)htmlLen && lineIdx < MAX_LINES - 1; i++) {
        char c = m_textBuf[i];
        if (c == '\n') {
            // Copy line
            int len = i - lineStart;
            if (len > CPL - 1) len = CPL - 1;
            memcpy(m_epubLineBuf[lineIdx], m_textBuf + lineStart, len);
            m_epubLineBuf[lineIdx][len] = 0;
            m_linesBuf[lineIdx] = m_epubLineBuf[lineIdx];
            lineIdx++;
            lineStart = i + 1;
            lastSpace = -1;
            continue;
        }
        if (c == ' ') lastSpace = i;
        if (i - lineStart >= CPL && lastSpace > lineStart) {
            // Break at space
            int len = lastSpace - lineStart;
            memcpy(m_epubLineBuf[lineIdx], m_textBuf + lineStart, len);
            m_epubLineBuf[lineIdx][len] = 0;
            m_linesBuf[lineIdx] = m_epubLineBuf[lineIdx];
            lineIdx++;
            lineStart = lastSpace + 1;
            lastSpace = -1;
        } else if (i - lineStart >= CPL) {
            // Force break
            int len = i - lineStart;
            if (len > CPL - 1) len = CPL - 1;
            memcpy(m_epubLineBuf[lineIdx], m_textBuf + lineStart, len);
            m_epubLineBuf[lineIdx][len] = 0;
            m_linesBuf[lineIdx] = m_epubLineBuf[lineIdx];
            lineIdx++;
            lineStart = i;
        }
    }

    // Flush remaining
    if (lineStart < (int)htmlLen && lineIdx < MAX_LINES - 1) {
        int len = htmlLen - lineStart;
        if (len > CPL - 1) len = CPL - 1;
        memcpy(m_epubLineBuf[lineIdx], m_textBuf + lineStart, len);
        m_epubLineBuf[lineIdx][len] = 0;
        m_linesBuf[lineIdx] = m_epubLineBuf[lineIdx];
        lineIdx++;
    }

    m_linesBuf[lineIdx] = nullptr;
    return lineIdx;
}

int BookReader::getPageLines(int page, const char* outLines[], int maxLines) {
    if (page != m_currentPage) {
        if (m_type == BookType::Txt) loadTxtPage(page);
        else if (m_type == BookType::Epub) loadEpubPage(page);
    }
    int count = 0;
    for (int i = 0; i < MAX_LINES && count < maxLines; i++) {
        if (m_linesBuf[i] && strlen(m_linesBuf[i]) > 0) {
            outLines[count++] = m_linesBuf[i];
        }
    }
    return count;
}

// ─── Progress ────────────────────────────────────────────────────────────────

void BookReader::saveProgress() {
    if (!isOpen()) return;

    BookProgress prog;
    strncpy(prog.bookPath, "", sizeof(prog.bookPath) - 1);
    prog.chapterIndex = m_currentChapter;
    prog.chapterPos = progress();
    prog.totalChapters = m_totalPages;
    prog.lastReadMs = millis();
    prog.valid = true;

    ProgressStore store;
    store.save(prog);
}

void BookReader::loadProgress() {
    if (!isOpen()) return;
    ProgressStore store;
    BookProgress prog = store.load("");
    if (prog.valid) {
        m_currentChapter = prog.chapterIndex;
        goToPage(prog.chapterIndex);
    }
}
