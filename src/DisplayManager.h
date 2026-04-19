#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>

class DisplayManager {
public:
    DisplayManager();
    void init();
    void clear();
    void update(bool partial = false);

    // Low-level drawing
    void drawPixel(int16_t x, int16_t y, uint16_t color);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void fillScreen(uint16_t color);
    void setRotation(uint8_t r);
    void setCursor(int16_t x, int16_t y);

    // Text helpers
    void setFont(const GFXfont* font);
    void setTextColor(uint16_t color);
    void setTextSize(uint8_t size);
    void print(const char* str);
    void println(const char* str);
    void printf(const char* fmt, ...);

    // High-level screens
    void drawSplash();
    void drawFileBrowser(const char* files[], int count, int selected, const char* title = "Libreria");
    void drawReadingPage(const char* lines[], int lineCount, int pageNum, int totalPages,
                          const char* filename, int progress);
    void drawMessage(const char* title, const char* body);
    void drawSleepScreen();

    // Icons (drawn with drawPixel primitives)
    void drawBatteryIcon(int x, int y, int level); // 0-4

    // Scrollbar
    void drawScrollbar(int x, int y, int w, int h, float position);

    GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT>& getDisplay() { return display; }

private:
    GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT> display;
    bool initialized;
};

#endif // DISPLAY_MANAGER_H
