#include "BookReader.h"
#include "Config.h"
#include <cstring>
#include <cstdio>

BookReader::BookReader()
    : m_fileSize(0), m_totalPages(0), m_currentPage(0), m_bytePos(0)
{
    m_filename[0] = 0;
    for (int i = 0; i < MAX_LINES_BUFFER; i++) m_linesBuf[i] = nullptr;
}

bool BookReader::openFile(const char* path) {
    closeFile();

    // Extract just filename
    const char* name = strrchr(path, '/');
    if (!name) name = path; else name++;
    snprintf(m_filename, sizeof(m_filename), "%s", name);

    m_file = SPIFFS.open(path, "r");
    if (!m_file) return false;

    m_fileSize = m_file.size();
    m_currentPage = 0;
    m_bytePos = 0;
    computePages();
    loadPage(0);
    return true;
}

void BookReader::closeFile() {
    if (m_file) {
        m_file.close();
        m_file = File();
    }
    m_totalPages = 0;
    m_currentPage = 0;
    m_bytePos = 0;
}

int BookReader::linesPerPage() const {
    // Available height: 300 - 32(header) - 14(footer) - 20(top/bottom margin)
    return PAGE_LINES;
}

void BookReader::computePages() {
    // Rough estimate: bytes per page = chars_per_line * lines_per_page * 1.2 (UTF8 fudge)
    static constexpr int CHARS_PER_LINE = 60;
    static constexpr int BYTES_PER_CHAR = 2; // average including UTF8
    int bytesPerPage = CHARS_PER_LINE * linesPerPage() * BYTES_PER_CHAR;
    if (bytesPerPage == 0) bytesPerPage = 1;
    m_totalPages = max(1, (int)(m_fileSize / bytesPerPage) + 1);
}

bool BookReader::goToPage(int page) {
    if (page < 0 || page >= m_totalPages) return false;
    m_currentPage = page;
    loadPage(page);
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

bool BookReader::goToProgress(float pct) {
    pct = constrain(pct, 0.0f, 100.0f);
    int targetPage = (int)(pct * m_totalPages / 100.0f);
    return goToPage(targetPage);
}

float BookReader::progress() const {
    if (m_totalPages <= 1) return 0.0f;
    return (float)m_currentPage / (float)(m_totalPages - 1) * 100.0f;
}

int BookReader::loadPage(int page) {
    // Calculate byte offset for this page
    static constexpr int CHARS_PER_LINE = 60;
    static constexpr int BYTES_PER_CHAR = 2;
    int bytesPerPage = CHARS_PER_LINE * linesPerPage() * BYTES_PER_CHAR;
    if (bytesPerPage == 0) bytesPerPage = 1;

    uint32_t targetPos = page * bytesPerPage;

    // Seek to position (if supported) or start from beginning
    if (!m_file.seek(targetPos, SeekSet)) {
        // If seek fails (e.g. stream), just start from beginning
        m_file.seek(0, SeekSet);
    }

    m_bytePos = targetPos;
    m_currentPage = page;

    // Clear previous line pointers
    for (int i = 0; i < MAX_LINES_BUFFER; i++) m_linesBuf[i] = nullptr;

    // Read lines into buffer
    static char lineBuffers[MAX_LINES_BUFFER][CHARS_PER_LINE + 4];
    int lineIdx = 0;

    // If not at start, discard partial line
    if (page > 0 && m_file.available()) {
        int c;
        while ((c = m_file.read()) != -1 && c != '\n' && c != '\r') {
            // discard
        }
        // skip potential \r\n
        if (m_file.peek() == '\n') m_file.read();
    }

    while (lineIdx < MAX_LINES_BUFFER && m_file.available()) {
        int len = 0;
        int ch;
        bool trimmed = false;

        // Read one line
        while (len < CHARS_PER_LINE - 1 && (ch = m_file.read()) != -1) {
            if (ch == '\n' || ch == '\r') {
                // Consume CR/LF
                if (ch == '\r' && m_file.peek() == '\n') m_file.read();
                break;
            }
            // Strip non-printable
            if (ch >= 32 || ch == '\t') {
                lineBuffers[lineIdx][len++] = (char)ch;
            }
        }
        lineBuffers[lineIdx][len] = 0;

        // Trim trailing spaces
        while (len > 0 && lineBuffers[lineIdx][len - 1] == ' ') {
            lineBuffers[lineIdx][--len] = 0;
        }

        if (len > 0 || lineIdx < linesPerPage()) {
            m_linesBuf[lineIdx++] = lineBuffers[lineIdx - 1];
        }
    }

    return lineIdx;
}

int BookReader::getPageLines(int page, const char* outLines[], int maxLines) {
    if (page != m_currentPage) {
        loadPage(page);
    }
    int count = 0;
    for (int i = 0; i < MAX_LINES_BUFFER && count < maxLines; i++) {
        if (m_linesBuf[i] && strlen(m_linesBuf[i]) > 0) {
            outLines[count++] = m_linesBuf[i];
        }
    }
    return count;
}
