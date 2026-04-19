#include "Settings.h"
#include <SPIFFS.h>
#include <cstdio>

#define SETTINGS_FILE "/settings.bin"

SettingsManager g_settings;

SettingsManager::SettingsManager() {}

// Each "size level" adds 3px to both width and height
int SettingsManager::charWidth() const {
    return 6 + m_settings.fontSize * 3;   // 6 / 9 / 12
}

int SettingsManager::charHeight() const {
    return 14 + m_settings.fontSize * 3; // 14 / 17 / 20
}

int SettingsManager::linesPerPage() const {
    int available = pageContentH();
    int lh = charHeight() + lineSpacingPx();
    if (lh == 0) lh = 1;
    return max(1, available / lh);
}

int SettingsManager::lineSpacingPx() const {
    return m_settings.lineSpacing * 3; // 0 / 3 / 6
}

int SettingsManager::pageContentW() const {
    return (m_settings.rotation == 0 || m_settings.rotation == 2) ? 400 : 300;
}

int SettingsManager::pageContentH() const {
    return (m_settings.rotation == 0 || m_settings.rotation == 2) ? 300 : 400;
}

int SettingsManager::contentMarginX() const { return 8; }
int SettingsManager::contentMarginY() const { return 10; }
int SettingsManager::headerH() const { return 28; }
int SettingsManager::footerH() const { return 16; }

void SettingsManager::load() {
    File f = SPIFFS.open(SETTINGS_FILE, "r");
    if (!f) return;
    size_t n = f.read((uint8_t*)&m_settings, sizeof(ReaderSettings));
    f.close();
    if (n != sizeof(ReaderSettings)) {
        m_settings = ReaderSettings();
    }
}

void SettingsManager::save() {
    File f = SPIFFS.open(SETTINGS_FILE, "w");
    if (!f) return;
    f.write((const uint8_t*)&m_settings, sizeof(ReaderSettings));
    f.close();
}
