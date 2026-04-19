#pragma once
#include <cstdint>

struct ReaderSettings {
    // Display
    uint8_t fontSize;       // 0=small, 1=medium, 2=large
    uint8_t lineSpacing;    // 0=compact, 1=normal, 2=relaxed
    uint8_t rotation;       // 0-3 (0=portrait, 1=landscape, etc.)
    bool invertColors;      // white text on black bg

    // Reading
    bool autoSleep;         // auto sleep after timeout
    uint16_t sleepTimeoutS; // seconds

    // Defaults
    ReaderSettings()
        : fontSize(1)
        , lineSpacing(1)
        , rotation(1)         // landscape-ish fits 400x300 better
        , invertColors(false)
        , autoSleep(true)
        , sleepTimeoutS(120)
    {}
};

class SettingsManager {
public:
    SettingsManager();

    void load();
    void save();

    ReaderSettings& current() { return m_settings; }

    // Font metrics for current font size
    int charWidth() const;
    int charHeight() const;
    int linesPerPage() const;
    int lineSpacingPx() const;

    // Computed available page area
    int pageContentW() const;
    int pageContentH() const;
    int contentMarginX() const;
    int contentMarginY() const;
    int headerH() const;
    int footerH() const;

private:
    ReaderSettings m_settings;
};

extern SettingsManager g_settings;
