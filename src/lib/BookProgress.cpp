#include "BookProgress.h"
#include <SPIFFS.h>
#include <cstring>

const char* ProgressStore::PROGRESS_FILE = "/progress.bin";

ProgressStore::ProgressStore() {}

BookProgress ProgressStore::load(const char* bookPath) {
    BookProgress prog;
    File f = SPIFFS.open(PROGRESS_FILE, "r");
    if (!f) return prog;

    while (f.available()) {
        BookProgress entry;
        int r = f.read((uint8_t*)&entry, sizeof(BookProgress));
        if (r != sizeof(BookProgress)) break;
        if (strncmp(entry.bookPath, bookPath, sizeof(entry.bookPath) - 1) == 0) {
            prog = entry;
            f.close();
            return prog;
        }
    }
    f.close();
    return prog;
}

void ProgressStore::save(const BookProgress& prog) {
    BookProgress all[MAX_RECORDS];
    int count = 0;
    File f = SPIFFS.open(PROGRESS_FILE, "r");
    if (f) {
        while (f.available() && count < MAX_RECORDS) {
            int r = f.read((uint8_t*)&all[count], sizeof(BookProgress));
            if (r != sizeof(BookProgress)) break;
            count++;
        }
        f.close();
    }

    // Remove existing entry for this book
    int existingIdx = -1;
    for (int i = 0; i < count; i++) {
        if (strncmp(all[i].bookPath, prog.bookPath, sizeof(prog.bookPath) - 1) == 0) {
            existingIdx = i;
            break;
        }
    }

    if (existingIdx >= 0) {
        all[existingIdx] = prog;
    } else if (count < MAX_RECORDS) {
        all[count++] = prog;
    } else {
        // Evict oldest
        uint32_t oldest = all[0].lastReadMs;
        int oldestIdx = 0;
        for (int i = 1; i < count; i++) {
            if (all[i].lastReadMs < oldest) {
                oldest = all[i].lastReadMs;
                oldestIdx = i;
            }
        }
        all[oldestIdx] = prog;
    }

    // Rewrite file
    f = SPIFFS.open(PROGRESS_FILE, "w");
    if (!f) return;
    f.write((const uint8_t*)all, sizeof(BookProgress) * count);
    f.close();
}

int ProgressStore::listAll(BookProgress* entries, int maxEntries) {
    File f = SPIFFS.open(PROGRESS_FILE, "r");
    if (!f) return 0;
    int count = 0;
    while (f.available() && count < maxEntries) {
        int r = f.read((uint8_t*)&entries[count], sizeof(BookProgress));
        if (r != sizeof(BookProgress)) break;
        if (entries[count].valid) count++;
    }
    f.close();
    // Sort by lastReadMs descending
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (entries[j].lastReadMs > entries[i].lastReadMs) {
                BookProgress tmp = entries[i];
                entries[i] = entries[j];
                entries[j] = tmp;
            }
        }
    }
    return count;
}

float ProgressStore::toPercent(const BookProgress& prog) {
    if (prog.totalChapters <= 0) return 0.0f;
    float chapterFrac = prog.chapterPos / (float)prog.totalChapters;
    return (float)prog.chapterIndex / (float)prog.totalChapters + chapterFrac / (float)prog.totalChapters;
}
