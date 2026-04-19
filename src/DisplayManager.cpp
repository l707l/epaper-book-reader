#include "DisplayManager.h"
#include "Config.h"
#include <cstdio>
#include <cstdarg>

DisplayManager::DisplayManager()
    : display(GxEPD2_420_GDEY042T81(
          EPAPER_CS, EPAPER_DC, EPAPER_RST, EPAPER_BUSY))
    , initialized(false)
{
}

void DisplayManager::init() {
    if (initialized) return;
    display.init(115200, true, 50, false);
    initialized = true;
}

void DisplayManager::clear() {
    display.setFullWindow();
    display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
    } while (display.nextPage());
}

void DisplayManager::update(bool partial) {
    if (partial) {
        display.displayWindow(0, 0, EPD_WIDTH, EPD_HEIGHT);
    }
}

void DisplayManager::drawPixel(int16_t x, int16_t y, uint16_t color) {
    display.drawPixel(x, y, color);
}

void DisplayManager::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    display.fillRect(x, y, w, h, color);
}

void DisplayManager::fillScreen(uint16_t color) {
    display.fillScreen(color);
}

void DisplayManager::setRotation(uint8_t r) {
    display.setRotation(r);
}

void DisplayManager::setCursor(int16_t x, int16_t y) {
    display.setCursor(x, y);
}

void DisplayManager::setFont(const GFXfont* font) {
    display.setFont(font);
}

void DisplayManager::setTextColor(uint16_t color) {
    display.setTextColor(color);
}

void DisplayManager::setTextSize(uint8_t size) {
    display.setTextSize(size);
}

void DisplayManager::print(const char* str) {
    display.print(str);
}

void DisplayManager::println(const char* str) {
    display.println(str);
}

void DisplayManager::printf(const char* fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    display.print(buf);
}

// ─────────────────────────────────────────────────────────────
// Screens
// ─────────────────────────────────────────────────────────────

void DisplayManager::drawSplash() {
    display.setFullWindow();
    display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(&FreeMonoBold18pt7b);
        setTextColor(GxEPD_BLACK);
        setCursor(60, 120);
        print("Mini Lector");
        setFont(&FreeMonoBold12pt7b);
        setCursor(110, 160);
        print("v1.0 — ESP32-S3");
        setFont(&FreeMonoBold9pt7b);
        setCursor(140, 200);
        print("4.2\" SSD1683");
        delay(500);
    } while (display.nextPage());
    delay(1500);
}

void DisplayManager::drawFileBrowser(const char* files[], int count, int selected, const char* title) {
    display.setFullWindow();
    display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);

        // Header bar
        fillRect(0, 0, EPD_WIDTH, 30, GxEPD_BLACK);
        setFont(&FreeMonoBold12pt7b);
        setTextColor(GxEPD_WHITE);
        setCursor(8, 22);
        print(title);

        // Battery icon (top-right)
        drawBatteryIcon(EPD_WIDTH - 24, 8, 4);

        // File list (max 14 visible)
        setFont(&FreeMonoBold9pt7b);
        setTextColor(GxEPD_BLACK);

        const int startY = 38;
        const int itemH = 18;
        int visible = 14;
        int scrollOffset = 0;
        if (count > visible) {
            scrollOffset = selected - 6;
            if (scrollOffset < 0) scrollOffset = 0;
            if (scrollOffset + visible > count) scrollOffset = count - visible;
        }

        for (int i = 0; i < visible && (i + scrollOffset) < count; i++) {
            int idx = i + scrollOffset;
            int y = startY + i * itemH;

            if (idx == selected) {
                fillRect(2, y - 1, EPD_WIDTH - 4, itemH - 1, GxEPD_BLACK);
                setTextColor(GxEPD_WHITE);
            } else {
                setTextColor(GxEPD_BLACK);
            }

            char line[64];
            snprintf(line, sizeof(line), "%2d. %s", idx + 1, files[idx]);
            // Truncate if too long
            if (strlen(line) > FILENAME_DISPLAY_LEN) {
                line[FILENAME_DISPLAY_LEN - 1] = '.';
                line[FILENAME_DISPLAY_LEN - 2] = '.';
                line[FILENAME_DISPLAY_LEN - 3] = '.';
                line[FILENAME_DISPLAY_LEN] = 0;
            }
            setCursor(6, y + 8);
            print(line);
        }

        // Scroll indicator
        if (count > visible) {
            drawScrollbar(EPD_WIDTH - 8, startY,
                          6, visible * itemH,
                          (float)selected / (float)(count - 1));
        }

        // Footer
        setFont(&FreeMonoBold9pt7b);
        setTextColor(GxEPD_BLACK);
        fillRect(0, EPD_HEIGHT - 14, EPD_WIDTH, 14, GxEPD_BLACK);
        setTextColor(GxEPD_WHITE);
        setCursor(4, EPD_HEIGHT - 5);
        print("[^]Subir  [v]Bajar  [OK]Abrir  [<-]Atras");
    } while (display.nextPage());
}

void DisplayManager::drawReadingPage(const char* lines[], int lineCount, int pageNum, int totalPages,
                                     const char* filename, int progress) {
    display.setFullWindow();
    display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);

        // Top bar
        fillRect(0, 0, EPD_WIDTH, 22, GxEPD_BLACK);
        setFont(&FreeMonoBold9pt7b);
        setTextColor(GxEPD_WHITE);
        setCursor(4, 15);

        // Truncate filename
        char header[50];
        snprintf(header, sizeof(header), "%s", filename);
        if (strlen(header) > 30) {
            header[27] = '.';
            header[28] = '.';
            header[29] = '.';
            header[30] = 0;
        }
        print(header);

        // Progress text
        char progStr[20];
        snprintf(progStr, sizeof(progStr), "%d/%d", pageNum, totalPages);
        int16_t tbx, tby;
        uint16_t tbw, tbh;
        display.getTextBounds(progStr, 0, 0, &tbx, &tby, &tbw, &tbh);
        setCursor(EPD_WIDTH - tbw - 6, 15);
        print(progStr);

        // Progress bar
        int barW = (EPD_WIDTH - 20) * progress / 100;
        fillRect(10, 23, barW, 3, GxEPD_BLACK);
        fillRect(10 + barW, 23, (EPD_WIDTH - 20) - barW, 3, GxEPD_WHITE);

        // Text body
        setFont(&FreeMonoBold9pt7b);
        setTextColor(GxEPD_BLACK);
        int y = PAGE_MARGIN_Y + 32;
        for (int i = 0; i < lineCount && lines[i] != nullptr; i++) {
            setCursor(PAGE_MARGIN_X, y);
            print(lines[i]);
            y += CHAR_H + LINE_SPACING;
        }

        // Bottom nav hint
        fillRect(0, EPD_HEIGHT - 14, EPD_WIDTH, 14, GxEPD_BLACK);
        setTextColor(GxEPD_WHITE);
        setCursor(4, EPD_HEIGHT - 5);
        print("[<-]Atras  [^v]Pagina  [Hold]Dormir");
    } while (display.nextPage());
}

void DisplayManager::drawMessage(const char* title, const char* body) {
    display.setFullWindow();
    display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(&FreeMonoBold12pt7b);
        setTextColor(GxEPD_BLACK);
        setCursor(20, 80);
        print(title);
        setFont(&FreeMonoBold9pt7b);
        setCursor(20, 110);
        print(body);
        delay(200);
    } while (display.nextPage());
}

void DisplayManager::drawSleepScreen() {
    display.setFullWindow();
    display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(&FreeMonoBold12pt7b);
        setTextColor(GxEPD_BLACK);
        setCursor(120, 140);
        print("ZzZz...");
    } while (display.nextPage());
}

// ─────────────────────────────────────────────────────────────
// Battery icon (crude 8x16 pixel art)
// ─────────────────────────────────────────────────────────────
void DisplayManager::drawBatteryIcon(int x, int y, int level) {
    // Outline
    display.drawRect(x, y, 16, 8, GxEPD_WHITE);
    display.drawRect(x + 16, y + 2, 2, 4, GxEPD_WHITE);
    // Fill based on level
    uint16_t fill = GxEPD_WHITE;
    if (level > 0) fill = GxEPD_BLACK;
    display.fillRect(x + 1, y + 1, 14, 6, GxEPD_WHITE);
    if (level > 0) {
        display.fillRect(x + 1, y + 1, (level * 14 / 4), 6, GxEPD_BLACK);
    }
}

// ─────────────────────────────────────────────────────────────
// Vertical scrollbar
// ─────────────────────────────────────────────────────────────
void DisplayManager::drawScrollbar(int x, int y, int w, int h, float position) {
    display.drawRect(x, y, w, h, GxEPD_BLACK);
    int thumbH = max(8, h / 5);
    int thumbY = y + (int)(position * (h - thumbH));
    display.fillRect(x + 1, thumbY, w - 2, thumbH, GxEPD_BLACK);
}
