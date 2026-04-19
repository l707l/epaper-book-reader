#pragma once
#include <cstdint>

struct BookProgress {
    char bookPath[128];
    char bookTitle[64];
    int chapterIndex;   // spine index
    float chapterPos;    // 0.0 - 1.0 within chapter
    int totalChapters;
    uint32_t lastReadMs;
    bool valid;

    BookProgress() : chapterIndex(0), chapterPos(0.0f), totalChapters(0), lastReadMs(0), valid(false) {
        bookPath[0] = 0;
        bookTitle[0] = 0;
    }
};

class ProgressStore {
public:
    ProgressStore();

    // Load progress for a given book path
    BookProgress load(const char* bookPath);
    // Save progress for current book
    void save(const BookProgress& prog);

    // List all saved progress entries
    int listAll(BookProgress* entries, int maxEntries);

    // Get progress as percentage 0-100
    static float toPercent(const BookProgress& prog);

private:
    static const char* PROGRESS_FILE;
    static constexpr int MAX_RECORDS = 50;
};
