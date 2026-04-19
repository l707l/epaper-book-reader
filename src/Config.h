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
// These are typical GPIO suggestions — adjust to your wiring
#define BTN_UP_PIN     0    // Boot button — prev page / move up
#define BTN_DOWN_PIN   47   // next page / move down
#define BTN_SELECT_PIN 48   // enter / confirm
#define BTN_BACK_PIN   45   // back / return

// Active LOW (internal pull-up)
#define BTN_UP_STATE     0
#define BTN_DOWN_STATE   0
#define BTN_SELECT_STATE 0
#define BTN_BACK_STATE   0

// --- Debounce ---
#define BUTTON_DEBOUNCE_MS 200

// --- Reading ---
#define MAX_FILENAME_LEN 64
#define BOOK_EXT ".txt"
#define SPIFFS_BOOK_PATH "/books"

// Font line metrics (FreeMonoBold9pt7b approx)
#define CHAR_W 6
#define CHAR_H 14
#define PAGE_LINES 18          // lines per screen page
#define PAGE_MARGIN_X 10
#define PAGE_MARGIN_Y 10
#define LINE_SPACING 2

// --- Sleep ---
#define SLEEP_TIMEOUT_S 120   // auto-sleep after 2 minutes idle

// --- File Browser ---
#define MAX_FILES 100
#define FILENAME_DISPLAY_LEN 36

#endif // CONFIG_H
