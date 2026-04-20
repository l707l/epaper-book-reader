#include <Arduino.h>
#include "Config.h"
#include "DisplayManager.h"
#include "BookReader.h"
#include "FileManager.h"
#include "ButtonManager.h"
#include "settings/Settings.h"
#include "lib/BookProgress.h"

// ─── Constants ────────────────────────────────────────────────────────────────
#define MAX_CHAPTERS 100

// ─── Current state ──────────────────────────────────────────────────────────
static State state = State::Splash;

// ─── State Machine ────────────────────────────────────────────────────────────
enum class State {
    Splash,
    FileBrowser,
    Reading,
    Toc,
    Settings,
    Sleeping
};

// ─── Globals ──────────────────────────────────────────────────────────────────
DisplayManager display;
BookReader book;
FileManager fs;
ButtonManager buttons;
SettingsManager g_settings;

// File browser
static BookEntry g_files[MAX_FILES];
static int g_fileCount = 0;
static int g_selectedFile = 0;
static const char* g_fileNames[MAX_FILES];

// Reading
static const char* g_pageLines[40];
static int g_selectedChapter = 0;
static const char* g_chapterTitles[MAX_CHAPTERS];
static int g_chapterCount = 0;

// Settings
static ReaderSettings g_tmpSettings;
static bool g_settingsDirty = false;

// Long-press
static uint32_t g_holdStartMs = 0;
static const uint32_t LONG_PRESS_MS = 1500;
static uint32_t g_lastActivityMs = 0;

// ─── Forward declarations ─────────────────────────────────────────────────────
State handleSplash();
State handleFileBrowser(Button btn);
State handleReading(Button btn);
State handleToc(Button btn);
State handleSettings(Button btn);
State enterSleep();
void refreshFileList();

// ─── Arduino ──────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(300);
    buttons.init();
    fs.begin();
    g_settings.load();
    display.init();
    display.clear();
    g_lastActivityMs = millis();
    state = State::Splash;
}

void loop() {
    uint32_t now = millis();
    Button btn = buttons.read();
    if (btn != Button::None) g_lastActivityMs = now;

    switch (state) {
        case State::Splash:     state = handleSplash(); break;
        case State::FileBrowser: state = handleFileBrowser(btn); break;
        case State::Reading:    state = handleReading(btn); break;
        case State::Toc:        state = handleToc(btn); break;
        case State::Settings:   state = handleSettings(btn); break;
        case State::Sleeping:
            if (btn != Button::None) {
                book.closeFile();
                state = State::FileBrowser;
            }
            break;
    }

    if ((state == State::Reading || state == State::FileBrowser) &&
        (now - g_lastActivityMs > (uint32_t)g_settings.current().sleepTimeoutS * 1000)) {
        state = enterSleep();
    }

    delay(30);
}

// ─── Splash ───────────────────────────────────────────────────────────────────
State handleSplash() {
    display.drawSplash();
    refreshFileList();
    if (g_fileCount == 0) {
        display.drawMessage("Sin libros",
            "Coloca archivos .txt o .epub\nen /books via SPIFFS\n\nEjecuta: pio run --target uploadfs");
        delay(3000);
    }
    return State::FileBrowser;
}

// ─── File Browser ─────────────────────────────────────────────────────────────
State handleFileBrowser(Button btn) {
    if (g_fileCount == 0) {
        refreshFileList();
        const char* noBooks[] = { "Sin libros disponibles" };
        display.drawFileBrowser(noBooks, 0, 0, "Biblioteca");
        delay(2000);
        return state;
    }

    switch (btn) {
        case Button::Up:
            g_selectedFile--;
            if (g_selectedFile < 0) g_selectedFile = g_fileCount - 1;
            display.drawFileBrowser(g_fileNames, g_fileCount, g_selectedFile, "Biblioteca");
            break;
        case Button::Down:
            g_selectedFile++;
            if (g_selectedFile >= g_fileCount) g_selectedFile = 0;
            display.drawFileBrowser(g_fileNames, g_fileCount, g_selectedFile, "Biblioteca");
            break;
        case Button::Select: {
            display.drawMessage("Abriendo...", g_files[g_selectedFile].name);
            delay(500);
            if (book.open(g_files[g_selectedFile].path)) {
                // Load saved progress
                ProgressStore ps;
                BookProgress prog = ps.load(g_files[g_selectedFile].path);
                if (prog.valid) {
                    book.goToPage(prog.chapterIndex);
                }
                g_selectedChapter = book.currentChapter();
                return State::Reading;
            } else {
                display.drawMessage("Error", "No se pudo abrir el libro");
                delay(1500);
            }
            break;
        }
        case Button::Back:
            refreshFileList();
            display.drawFileBrowser(g_fileNames, g_fileCount, g_selectedFile, "Biblioteca");
            break;
        default:
            break;
    }
    return State::FileBrowser;
}

// ─── Reading ──────────────────────────────────────────────────────────────────
State handleReading(Button btn) {
    if (btn == Button::None) {
        // Long-press detection: read GPIO directly (bypasses debounce, fine for hold check)
        if (digitalRead(BTN_BACK_PIN) == BTN_BACK_STATE) {
            if (g_holdStartMs == 0) g_holdStartMs = millis();
            if (millis() - g_holdStartMs > LONG_PRESS_MS) {
                return enterSleep();
            }
        } else {
            g_holdStartMs = 0;
        }
        return State::Reading;
    }
    g_holdStartMs = 0;

    switch (btn) {
        case Button::Up:
        case Button::Down: {
            bool adv = (btn == Button::Down);
            bool moved = adv ? book.nextPage() : book.prevPage();
            if (moved) {
                int lines = book.getPageLines(book.currentPage(), g_pageLines, 40);
                display.drawReadingPage(
                    g_pageLines, lines,
                    book.currentPage() + 1,
                    book.totalPages(),
                    book.title(),
                    (int)book.progress()
                );
                // Save progress periodically (every 5 pages)
                if (book.currentPage() % 5 == 0) {
                    BookProgress prog;
                    strncpy(prog.bookPath, g_files[g_selectedFile].path, sizeof(prog.bookPath) - 1);
                    strncpy(prog.bookTitle, book.title(), sizeof(prog.bookTitle) - 1);
                    prog.chapterIndex = book.currentPage();
                    prog.chapterPos = book.progress();
                    prog.totalChapters = book.totalPages();
                    prog.lastReadMs = millis();
                    prog.valid = true;
                    ProgressStore().save(prog);
                }
            }
            break;
        }
        case Button::Select:
            if (book.type() == BookType::Epub && book.chapterCount() > 0) {
                // Build chapter titles list
                g_chapterCount = book.chapterCount();
                for (int i = 0; i < g_chapterCount && i < MAX_CHAPTERS; i++) {
                    static char titleBuf[MAX_CHAPTERS][80];
                    snprintf(titleBuf[i], sizeof(titleBuf[i]), "  %d. %s", i + 1, book.chapterTitle(i));
                    g_chapterTitles[i] = titleBuf[i];
                }
                g_selectedChapter = book.currentChapter();
                display.drawToc(g_chapterTitles, g_chapterCount, g_selectedChapter);
                return State::Toc;
            }
            break;
        case Button::Back:
            book.closeFile();
            return State::FileBrowser;
        default:
            break;
    }
    return State::Reading;
}

// ─── Table of Contents ────────────────────────────────────────────────────────
State handleToc(Button btn) {
    switch (btn) {
        case Button::Up:
            g_selectedChapter--;
            if (g_selectedChapter < 0) g_selectedChapter = g_chapterCount - 1;
            display.drawToc(g_chapterTitles, g_chapterCount, g_selectedChapter);
            break;
        case Button::Down:
            g_selectedChapter++;
            if (g_selectedChapter >= g_chapterCount) g_selectedChapter = 0;
            display.drawToc(g_chapterTitles, g_chapterCount, g_selectedChapter);
            break;
        case Button::Select:
            book.goToChapter(g_selectedChapter);
        case Button::Back: {
            int lines = book.getPageLines(book.currentPage(), g_pageLines, 40);
            display.drawReadingPage(
                g_pageLines, lines,
                book.currentPage() + 1,
                book.totalPages(),
                book.title(),
                (int)book.progress()
            );
            return State::Reading;
        }
        default:
            break;
    }
    return State::Toc;
}

// ─── Settings Menu ─────────────────────────────────────────────────────────────
// 0=FontSize, 1=LineSpacing, 2=Rotation, 3=Invert, 4=Save
static int g_settingsIdx = 0;

State handleSettings(Button btn) {
    auto& s = g_settings.current();

    if (btn == Button::None) {
        display.drawSettingsScreen(g_settingsIdx, s);
        return State::Settings;
    }

    switch (btn) {
        case Button::Up:
            g_settingsIdx = (g_settingsIdx + 4) % 5;
            return handleSettings(Button::None);
        case Button::Down:
            g_settingsIdx = (g_settingsIdx + 1) % 5;
            return handleSettings(Button::None);
        case Button::Select:
            if (g_settingsIdx == 0) s.fontSize = (s.fontSize + 1) % 3;
            else if (g_settingsIdx == 1) s.lineSpacing = (s.lineSpacing + 1) % 3;
            else if (g_settingsIdx == 2) s.rotation = (s.rotation + 1) % 4;
            else if (g_settingsIdx == 3) s.invertColors = !s.invertColors;
            else if (g_settingsIdx == 4) {
                g_settings.save();
                return State::FileBrowser;
            }
            return handleSettings(Button::None);
        case Button::Back:
            return State::FileBrowser;
        default:
            break;
    }
    return State::Settings;
}

// ─── Sleep ────────────────────────────────────────────────────────────────────
State enterSleep() {
    book.saveProgress();
    display.drawSleepScreen();
    delay(200);
    display.hibernate();
    return State::Sleeping;
}

// ─── Helpers ───────────────────────────────────────────────────────────────────
void refreshFileList() {
    g_fileCount = fs.listBooks(g_files, MAX_FILES);
    if (g_selectedFile >= g_fileCount) {
        g_selectedFile = max(0, g_fileCount - 1);
    }
    for (int i = 0; i < g_fileCount; i++) {
        // Add format indicator
        static char nameBuf[MAX_FILES][72];
        const char* typeStr = "";
        if (g_files[i].type == BookFileType::Epub) typeStr = "[E] ";
        else if (g_files[i].type == BookFileType::Txt) typeStr = "[T] ";
        snprintf(nameBuf[i], sizeof(nameBuf[i]), "%s%s", typeStr, g_files[i].name);
        g_fileNames[i] = nameBuf[i];
    }
}
