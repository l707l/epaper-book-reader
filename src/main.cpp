#include <Arduino.h>
#include "Config.h"
#include "DisplayManager.h"
#include "BookReader.h"
#include "FileManager.h"
#include "ButtonManager.h"

// ─────────────────────────────────────────
// State Machine
// ─────────────────────────────────────────
enum class State {
    Splash,
    FileBrowser,
    Reading,
    Sleeping
};

static State state = State::Splash;
static State prevState = State::Splash;

// ─────────────────────────────────────────
// Globals
// ─────────────────────────────────────────
DisplayManager display;
BookReader book;
FileManager fs;
ButtonManager buttons;

// File browser state
static BookEntry g_files[MAX_FILES];
static int g_fileCount = 0;
static int g_selectedFile = 0;

// Reading page lines buffer
static const char* g_pageLines[20];

// Long-press detection
static uint32_t g_holdStartMs = 0;
static const uint32_t LONG_PRESS_MS = 1500;

// Sleep timeout
static uint32_t g_lastActivityMs = 0;
static const uint32_t SLEEP_TIMEOUT_MS = SLEEP_TIMEOUT_S * 1000;

// ─────────────────────────────────────────
// Prototypes
// ─────────────────────────────────────────
State handleSplash();
State handleFileBrowser(Button btn);
State handleReading(Button btn);
State enterSleep();
void refreshFileList();

// ─────────────────────────────────────────
// Arduino setup / loop
// ─────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);

    // Buttons
    buttons.init();

    // Filesystem
    fs.begin();

    // Display
    display.init();
    display.clear();
    g_lastActivityMs = millis();

    state = State::Splash;
}

void loop() {
    uint32_t now = millis();
    Button btn = buttons.read();

    if (btn != Button::None) {
        g_lastActivityMs = now;
    }

    switch (state) {
        case State::Splash:
            state = handleSplash();
            break;

        case State::FileBrowser:
            state = handleFileBrowser(btn);
            break;

        case State::Reading:
            state = handleReading(btn);
            break;

        case State::Sleeping:
            // Any button wakes up
            if (btn != Button::None) {
                book.closeFile();
                state = State::FileBrowser;
            }
            break;
    }

    // Auto-sleep check (only in Reading or FileBrowser)
    if ((state == State::Reading || state == State::FileBrowser) &&
        (now - g_lastActivityMs > SLEEP_TIMEOUT_MS)) {
        state = enterSleep();
    }

    delay(30); // modest loop rate
}

// ─────────────────────────────────────────
// Splash screen
// ─────────────────────────────────────────
State handleSplash() {
    display.drawSplash();
    refreshFileList();
    if (g_fileCount == 0) {
        // No books found — show instructions
        display.drawMessage("Sin libros", "Sube archivos .txt\nvia SPIFFS a /books");
        delay(3000);
    }
    return State::FileBrowser;
}

// ─────────────────────────────────────────
// File Browser
// ─────────────────────────────────────────
State handleFileBrowser(Button btn) {
    if (btn == Button::None) return State::FileBrowser;

    if (g_fileCount == 0) {
        refreshFileList();
        display.drawFileBrowser(nullptr, 0, 0, "Sin libros");
        delay(1500);
        return state;
    }

    // Show filenames only
    static const char* names[MAX_FILES];
    for (int i = 0; i < g_fileCount; i++) {
        names[i] = g_files[i].name;
    }

    switch (btn) {
        case Button::Up:
            g_selectedFile--;
            if (g_selectedFile < 0) g_selectedFile = g_fileCount - 1;
            display.drawFileBrowser(names, g_fileCount, g_selectedFile);
            break;

        case Button::Down:
            g_selectedFile++;
            if (g_selectedFile >= g_fileCount) g_selectedFile = 0;
            display.drawFileBrowser(names, g_fileCount, g_selectedFile);
            break;

        case Button::Select: {
            // Open selected book
            if (book.openFile(g_files[g_selectedFile].path)) {
                display.drawMessage("Abriendo...", g_files[g_selectedFile].name);
                delay(800);
                return State::Reading;
            } else {
                display.drawMessage("Error", "No se pudo abrir");
                delay(1500);
            }
            break;
        }

        case Button::Back:
            // Refresh list from SPIFFS
            refreshFileList();
            display.drawFileBrowser(names, g_fileCount, g_selectedFile);
            break;

        default:
            break;
    }

    return State::FileBrowser;
}

// ─────────────────────────────────────────
// Reading
// ─────────────────────────────────────────
State handleReading(Button btn) {
    if (btn == Button::None) {
        // Check long press on Back to sleep
        if (buttons.isHeld(Button::Back)) {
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
            bool advanced = (btn == Button::Down) ? book.nextPage() : book.prevPage();
            if (advanced) {
                int lines = book.getPageLines(book.currentPage(), g_pageLines, 20);
                display.drawReadingPage(g_pageLines, lines,
                                        book.currentPage() + 1,
                                        book.pageCount(),
                                        book.currentFilename(),
                                        (int)book.progress());
            }
            break;
        }

        case Button::Select: {
            // Jump dialog: go to percentage
            // Simple: advance by 10% each press
            float cur = book.progress();
            book.goToProgress(cur + 10);
            int lines = book.getPageLines(book.currentPage(), g_pageLines, 20);
            display.drawReadingPage(g_pageLines, lines,
                                    book.currentPage() + 1,
                                    book.pageCount(),
                                    book.currentFilename(),
                                    (int)book.progress());
            break;
        }

        case Button::Back:
            book.closeFile();
            return State::FileBrowser;

        default:
            break;
    }

    return State::Reading;
}

// ─────────────────────────────────────────
// Sleep
// ─────────────────────────────────────────
State enterSleep() {
    display.drawSleepScreen();
    delay(300);
    // Put display into deep sleep (low power)
    display.hibernate();
    return State::Sleeping;
}

// ─────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────
void refreshFileList() {
    g_fileCount = fs.listBooks(g_files, MAX_FILES);
    if (g_selectedFile >= g_fileCount) {
        g_selectedFile = max(0, g_fileCount - 1);
    }
}
