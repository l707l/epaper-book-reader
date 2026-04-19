#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
// WeAct Studio 4.2" e-Paper Module — SSD1683 400x300 B/W
// ESP32-S3 DevKit C N16R8 (16MB Flash, 8MB PSRAM)
// ============================================================

// --- Display Pins (from WeAct Studio example) ---
#define EPAPER_CS    10
#define EPAPER_SCK   12
#define EPAPER_MOSI  11
#define EPAPER_BUSY   3
#define EPAPER_RST   46
#define EPAPER_DC     9

// --- Display Dimensions ---
#define EPD_WIDTH   400
#define EPD_HEIGHT  300

// --- User Input Buttons ---
#define BTN_UP_PIN     0     // Boot button — prev page
#define BTN_DOWN_PIN   47    // next page
#define BTN_SELECT_PIN 48    // enter / menu
#define BTN_BACK_PIN   45    // back / return

#define BTN_UP_STATE     0
#define BTN_DOWN_STATE   0
#define BTN_SELECT_STATE 0
#define BTN_BACK_STATE   0

#define BUTTON_DEBOUNCE_MS 200

// --- Storage ---
// Set STORAGE_SD to true to use SD card, false for SPIFFS only
#define STORAGE_SD false
#if STORAGE_SD
#define SD_CS_PIN    21
#define SD_MOSI_PIN  38
#define SD_MISO_PIN  40
#define SD_SCK_PIN   39
#define BOOKS_DIR    "/sd/books"
#define COVERS_DIR   "/sd/covers"
#else
#define BOOKS_DIR    "/books"
#define COVERS_DIR   "/covers"
#endif

// --- Fonts (built into GxEPD2) ---
#define FONT_SMALL  &FreeMonoBold9pt7b
#define FONT_MEDIUM &FreeMonoBold12pt7b
#define FONT_LARGE  &FreeMonoBold18pt7b

// --- File formats ---
#define MAX_FILES 100
#define MAX_FILENAME_LEN 64
#define FILENAME_DISPLAY_LEN 36
#define MAX_PROGRESS_RECORDS 50

// --- Text rendering ---
// Default: medium font, portrait
#define DEFAULT_CHARS_PER_LINE 58
#define DEFAULT_LINES_PER_PAGE 18
#define PAGE_MARGIN_X 8
#define PAGE_MARGIN_Y 10
#define HEADER_H 28
#define FOOTER_H 16

// --- Sleep ---
#define SLEEP_TIMEOUT_S 120
#define LONG_PRESS_MS 1500

// --- Debug ---
#define ENABLE_SERIAL_DEBUG true

#endif // CONFIG_H
