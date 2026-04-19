#include "DisplayManager.h"
#include "Config.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>

DisplayManager display;

DisplayManager::DisplayManager()
    : m_display(GxEPD2_420_GDEY042T81(EPAPER_CS, EPAPER_DC, EPAPER_RST, EPAPER_BUSY))
    , m_init(false)
{
}

void DisplayManager::init() {
    if (m_init) return;
    m_display.init(115200, true, 50, false);
    m_init = true;
}

void DisplayManager::clear() {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
    } while (m_display.nextPage());
}

void DisplayManager::update(bool partial) {
    (void)partial;
    // Full update by default for e-paper clarity
}

void DisplayManager::hibernate() {
    m_display.hibernate();
}

void DisplayManager::fillScreen(uint16_t color) {
    m_display.fillScreen(color);
}

void DisplayManager::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    m_display.fillRect(x, y, w, h, color);
}

void DisplayManager::setRotation(uint8_t r) {
    m_display.setRotation(r);
}

void DisplayManager::setCursor(int16_t x, int16_t y) {
    m_display.setCursor(x, y);
}

void DisplayManager::setFont(const GFXfont* font) {
    m_display.setFont(font);
}

void DisplayManager::setTextColor(uint16_t fg, uint16_t bg) {
    m_display.setTextColor(fg, bg);
}

void DisplayManager::setTextSize(uint8_t size) {
    m_display.setTextSize(size);
}

void DisplayManager::drawPixel(int16_t x, int16_t y, uint16_t color) {
    m_display.drawPixel(x, y, color);
}

void DisplayManager::print(const char* str) {
    m_display.print(str);
}

void DisplayManager::printf(const char* fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    m_display.print(buf);
}

// ─── Header / Footer helpers ─────────────────────────────────────────────────

void DisplayManager::drawHeader(const char* title, const char* rightText) {
    fillRect(0, 0, EPD_WIDTH, HEADER_H, GxEPD_BLACK);
    setFont(FONT_SMALL);
    setTextColor(GxEPD_WHITE, GxEPD_BLACK);
    setCursor(6, 19);
    print(title);
    if (rightText) {
        int16_t tbx, tby;
        uint16_t tbw, tbh;
        m_display.getTextBounds((char*)rightText, 0, 0, &tbx, &tby, &tbw, &tbh);
        setCursor(EPD_WIDTH - tbw - 6, 19);
        print(rightText);
    }
}

void DisplayManager::drawFooter(const char* left, const char* center, const char* right) {
    int footerY = EPD_HEIGHT - FOOTER_H;
    fillRect(0, footerY, EPD_WIDTH, FOOTER_H, GxEPD_BLACK);
    setFont(FONT_SMALL);
    setTextColor(GxEPD_WHITE, GxEPD_BLACK);

    if (left) {
        setCursor(4, footerY + 11);
        print(left);
    }
    if (center) {
        int16_t tbx, tby;
        uint16_t tbw, tbh;
        m_display.getTextBounds((char*)center, 0, 0, &tbx, &tby, &tbw, &tbh);
        setCursor((EPD_WIDTH - tbw) / 2, footerY + 11);
        print(center);
    }
    if (right) {
        int16_t tbx, tby;
        uint16_t tbw, tbh;
        m_display.getTextBounds((char*)right, 0, 0, &tbx, &tby, &tbw, &tbh);
        setCursor(EPD_WIDTH - tbw - 4, footerY + 11);
        print(right);
    }
}

void DisplayManager::drawProgressBar(int x, int y, int w, int h, float pct) {
    fillRect(x, y, w, h, GxEPD_WHITE);
    int fillW = (int)(pct * w / 100.0f);
    if (fillW > 0) fillRect(x, y, fillW, h, GxEPD_BLACK);
    // Border
    m_display.drawRect(x, y, w, h, GxEPD_BLACK);
}

// ─── Screens ─────────────────────────────────────────────────────────────────

void DisplayManager::drawSplash() {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(FONT_LARGE);
        setTextColor(GxEPD_BLACK);
        setCursor(60, 100);
        print("Mini Lector");
        setFont(FONT_MEDIUM);
        setCursor(60, 140);
        print("v2.0 — ESP32-S3");
        setFont(FONT_SMALL);
        setCursor(110, 175);
        print("4.2\" SSD1683 e-Paper");
        setCursor(130, 200);
        print("EPUB + TXT");
        setFont(FONT_SMALL);
        setTextColor(GxEPD_BLACK);
        setCursor(130, 240);
        print("Cargando...");
    } while (m_display.nextPage());
    delay(1500);
}

void DisplayManager::drawFileBrowser(const char* files[], int count, int selected, const char* title) {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        drawHeader(title, "v2.0");

        // Progress info area
        const int startY = HEADER_H + 8;
        const int itemH = 18;
        const int visible = 13;

        int scrollOff = 0;
        if (count > visible) {
            scrollOff = selected - 5;
            if (scrollOff < 0) scrollOff = 0;
            if (scrollOff + visible > count) scrollOff = count - visible;
        }

        for (int i = 0; i < visible && (i + scrollOff) < count; i++) {
            int idx = i + scrollOff;
            int y = startY + i * itemH;
            bool isSelected = (idx == selected);

            if (isSelected) {
                fillRect(2, y, EPD_WIDTH - 4, itemH - 1, GxEPD_BLACK);
                setTextColor(GxEPD_WHITE, GxEPD_BLACK);
            } else {
                setTextColor(GxEPD_BLACK, GxEPD_WHITE);
            }

            char line[72];
            snprintf(line, sizeof(line), "%2d. %s", idx + 1, files[idx]);
            if (strlen(line) > FILENAME_DISPLAY_LEN) {
                line[FILENAME_DISPLAY_LEN - 3] = '.';
                line[FILENAME_DISPLAY_LEN - 2] = '.';
                line[FILENAME_DISPLAY_LEN - 1] = '.';
                line[FILENAME_DISPLAY_LEN] = 0;
            }
            setCursor(6, y + 12);
            print(line);
        }

        // Scrollbar
        if (count > visible) {
            int barH = visible * itemH;
            int thumbH = max(8, barH * visible / count);
            int thumbY = startY + (selected * (barH - thumbH)) / max(1, count - 1);
            m_display.drawRect(EPD_WIDTH - 7, startY, 6, barH, GxEPD_BLACK);
            m_display.fillRect(EPD_WIDTH - 6, thumbY, 4, thumbH, GxEPD_BLACK);
        }

        char footerTxt[64];
        snprintf(footerTxt, sizeof(footerTxt), "[^]Subir  [v]Bajar  [OK]Abrir  [<-]Atras");
        drawFooter(footerTxt);
    } while (m_display.nextPage());
}

void DisplayManager::drawReadingPage(const char* lines[], int lineCount, int pageNum,
                                     int totalPages, const char* filename, int progress) {
    const ReaderSettings& s = g_settings.current();

    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);

        // Header
        drawHeader(filename, nullptr);

        // Progress bar under header
        int barY = HEADER_H + 1;
        drawProgressBar(4, barY, EPD_WIDTH - 8, 4, (float)progress);

        // Content area
        const int contentTop = HEADER_H + 10;
        const int contentBottom = EPD_HEIGHT - FOOTER_H - 4;
        int y = contentTop + s.charHeight();

        setFont(s.fontSize == 0 ? FONT_SMALL : (s.fontSize == 1 ? FONT_MEDIUM : FONT_LARGE));
        setTextColor(GxEPD_BLACK, GxEPD_WHITE);

        for (int i = 0; i < lineCount && lines[i] != nullptr; i++) {
            if (y + s.charHeight() > contentBottom) break;
            setCursor(PAGE_MARGIN_X, y);
            print(lines[i]);
            y += s.charHeight() + s.lineSpacingPx();
        }

        // Footer
        char footer[64];
        snprintf(footer, sizeof(footer), "Pag. %d/%d", pageNum, totalPages);
        drawFooter("[<-]Atras", footer, "[OK]Capitulos");
    } while (m_display.nextPage());
}

void DisplayManager::drawMessage(const char* title, const char* body) {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(FONT_LARGE);
        setTextColor(GxEPD_BLACK);
        setCursor(30, 120);
        print(title);
        setFont(FONT_SMALL);
        setCursor(20, 160);
        print(body);
    } while (m_display.nextPage());
    delay(200);
}

void DisplayManager::drawSleepScreen() {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(FONT_LARGE);
        setTextColor(GxEPD_BLACK);
        setCursor(140, 150);
        print("ZzZz...");
    } while (m_display.nextPage());
}

void DisplayManager::drawCover(const char* coverPath, const char* title, const char* author) {
    (void)coverPath;
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        setFont(FONT_LARGE);
        setTextColor(GxEPD_BLACK);
        // Draw a simple cover frame
        m_display.drawRect(40, 30, EPD_WIDTH - 80, EPD_HEIGHT - 120, GxEPD_BLACK);
        m_display.drawRect(44, 34, EPD_WIDTH - 88, EPD_HEIGHT - 128, GxEPD_BLACK);

        setCursor(50, 80);
        int16_t tbx, tby;
        uint16_t tbw, tbh;
        m_display.getTextBounds((char*)title, 0, 0, &tbx, &tby, &tbw, &tbh);
        setCursor((EPD_WIDTH - tbw) / 2, 80);
        print(title);

        setFont(FONT_MEDIUM);
        setCursor((EPD_WIDTH - tbw) / 2, 115);
        print(author);

        setFont(FONT_SMALL);
        setCursor(60, EPD_HEIGHT - 60);
        print("[OK] Continuar");
    } while (m_display.nextPage());
}

void DisplayManager::drawToc(const char* chapters[], int chapterCount, int selected) {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        drawHeader("Indice", nullptr);

        const int startY = HEADER_H + 8;
        const int itemH = 18;
        const int visible = 13;

        int scrollOff = 0;
        if (chapterCount > visible) {
            scrollOff = selected - 5;
            if (scrollOff < 0) scrollOff = 0;
            if (scrollOff + visible > chapterCount) scrollOff = max(0, chapterCount - visible);
        }

        for (int i = 0; i < visible && (i + scrollOff) < chapterCount; i++) {
            int idx = i + scrollOff;
            int y = startY + i * itemH;
            if (idx == selected) {
                fillRect(2, y, EPD_WIDTH - 4, itemH - 1, GxEPD_BLACK);
                setTextColor(GxEPD_WHITE, GxEPD_BLACK);
            } else {
                setTextColor(GxEPD_BLACK, GxEPD_WHITE);
            }
            setCursor(10, y + 12);
            print(chapters[idx]);
        }

        if (chapterCount > visible) {
            int barH = visible * itemH;
            int thumbH = max(8, barH * visible / chapterCount);
            int thumbY = startY + (selected * (barH - thumbH)) / max(1, chapterCount - 1);
            m_display.drawRect(EPD_WIDTH - 7, startY, 6, barH, GxEPD_BLACK);
            m_display.fillRect(EPD_WIDTH - 6, thumbY, 4, thumbH, GxEPD_BLACK);
        }

        drawFooter("[OK]Ir  [<-]Volver", nullptr, nullptr);
    } while (m_display.nextPage());
}

void DisplayManager::drawReadingConfig(const char* filename, int chapter, int totalCh, const char* chapterTitle) {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        drawHeader(filename, nullptr);

        int y = HEADER_H + 30;
        setFont(FONT_SMALL);
        setTextColor(GxEPD_BLACK, GxEPD_WHITE);

        char buf[32];
        snprintf(buf, sizeof(buf), "Capitulo %d/%d", chapter + 1, totalCh);
        setCursor(PAGE_MARGIN_X, y);
        print(buf);

        if (chapterTitle) {
            y += 22;
            setCursor(PAGE_MARGIN_X, y);
            print(chapterTitle);
        }

        y += 30;
        setCursor(PAGE_MARGIN_X, y);
        setFont(FONT_SMALL);
        print("[^v] Tamano  [<>]Interlineado");
        y += 20;
        setCursor(PAGE_MARGIN_X, y);
        print("[OK]Guardar  [<-]Cancelar");

        drawFooter(nullptr);
    } while (m_display.nextPage());
}

void DisplayManager::drawSettingsScreen(int selectedIdx, const ReaderSettings& s) {
    m_display.setFullWindow();
    m_display.firstPage();
    do {
        fillScreen(GxEPD_WHITE);
        drawHeader("Configuracion", nullptr);

        int y = HEADER_H + 16;
        const char* items[] = {
            "Tamano Fuente",
            "Interlineado",
            "Rotacion",
            "Invertir Colores",
            "Guardar"
        };
        static const char* fontLabels[] = { "Chico", "Mediano", "Grande" };
        static const char* spacLabels[] = { "Compacta", "Normal", "Espaciosa" };
        static const char* rotLabels[] = { "0°", "90°", "180°", "270°" };
        const char* values[] = {
            fontLabels[s.fontSize],
            spacLabels[s.lineSpacing],
            rotLabels[s.rotation],
            s.invertColors ? "Si" : "No",
            ""
        };

        setFont(FONT_SMALL);
        for (int i = 0; i < 5; i++) {
            if (i == selectedIdx) {
                fillRect(2, y - 10, EPD_WIDTH - 4, 16, GxEPD_BLACK);
                setTextColor(GxEPD_WHITE, GxEPD_BLACK);
            } else {
                setTextColor(GxEPD_BLACK, GxEPD_WHITE);
            }
            setCursor(8, y + 2);
            print(items[i]);
            if (values[i][0]) {
                int16_t tbx, tby; uint16_t tbw, tbh;
                m_display.getTextBounds((char*)values[i], 0, 0, &tbx, &tby, &tbw, &tbh);
                setCursor(EPD_WIDTH - tbw - 10, y + 2);
                print(values[i]);
            }
            y += 18;
        }

        setTextColor(GxEPD_BLACK, GxEPD_WHITE);
        drawFooter("[^v]Cambiar", nullptr, "[OK]Aceptar  [<-]Salir");
    } while (m_display.nextPage());
}
