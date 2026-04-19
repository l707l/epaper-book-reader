#pragma once
#include <GxEPD2_BW.h>
#include "Settings.h"

class DisplayManager {
public:
    DisplayManager();
    void init();
    void clear();
    void update(bool partial = false);
    void hibernate(); // deep sleep display

    // Drawing primitives
    void fillScreen(uint16_t color);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void setRotation(uint8_t r);
    void setCursor(int16_t x, int16_t y);
    void setFont(const GFXfont* font);
    void setTextColor(uint16_t fg, uint16_t bg = GxEPD_WHITE);
    void setTextSize(uint8_t size);
    void drawPixel(int16_t x, int16_t y, uint16_t color);
    int width() const { return EPD_WIDTH; }
    int height() const { return EPD_HEIGHT; }

    // Text helpers
    void print(const char* str);
    void printf(const char* fmt, ...);

    // High-level screens
    void drawSplash();
    void drawFileBrowser(const char* files[], int count, int selected, const char* title);
    void drawReadingPage(const char* lines[], int lineCount, int pageNum, int totalPages,
                         const char* filename, int progress);
    void drawMessage(const char* title, const char* body);
    void drawSleepScreen();
    void drawCover(const char* coverPath, const char* title, const char* author);
    void drawToc(const char* chapters[], int chapterCount, int selected);
    void drawSettingsMenu(int fontSize, int lineSpacing, int rotation);
    void drawReadingConfig(const char* filename, int chapter, int totalCh,
                           const char* chapterTitle);
    void drawSettingsScreen(int selectedIdx, const ReaderSettings& s);

    // Progress bar
    void drawProgressBar(int x, int y, int w, int h, float pct);

    GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT>& display() { return m_display; }

private:
    GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> m_display;
    bool m_init;

    void drawHeader(const char* title, const char* rightText = nullptr);
    void drawFooter(const char* left, const char* center = nullptr, const char* right = nullptr);
};

extern DisplayManager display;
