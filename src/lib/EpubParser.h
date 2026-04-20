#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>

struct EpubChapter {
    std::string title;
    std::string href;
    int spineIndex;
};

struct EpubMetadata {
    std::string title;
    std::string author;
    std::string language;
    int spineCount;
};

class EpubParser {
public:
    EpubParser(const char* filepath);
    ~EpubParser();

    bool open();
    void close();
    bool isOpen() const { return m_opened; }

    const EpubMetadata& metadata() const { return m_meta; }
    int chapterCount() const { return m_chapters.size(); }
    const EpubChapter& chapter(int idx) const { return m_chapters[idx]; }

    // Read chapter HTML content into a buffer; returns bytes read
    size_t readChapter(int spineIndex, char* buf, size_t maxLen);

    // Cover art
    bool hasCover() const { return !m_coverPath.empty(); }
    const char* coverPath() const { return m_coverPath.c_str(); }

    // Strip HTML tags from input, produce plain text into output
    static size_t htmlToPlain(const char* html, size_t htmlLen,
                               char* plain, size_t maxPlain);

    // Word-wrap plain text into lines
    static int wrapText(const char* plain, size_t plainLen,
                        char* out, size_t maxOut,
                        int maxCharsPerLine);

private:
    std::string m_filepath;
    std::string m_basePath;
    std::string m_opfPath;
    std::string m_coverPath;

    // Manifest: href -> (id, mediaType)
    struct ManifestItem { std::string id; std::string href; std::string mediaType; };
    std::vector<ManifestItem> m_manifest;

    // Spine: ordered manifest indices
    std::vector<int> m_spine;

    // TOC entries
    std::vector<EpubChapter> m_chapters;

    EpubMetadata m_meta;
    bool m_opened;

    // ZIP cached data (owned)
    uint8_t* m_zipData = nullptr;
    size_t m_zipSize = 0;

    // ZIP central directory (cached after open)
    struct ZipEntry {
        char filename[256];
        uint32_t localOffset;
        uint32_t compSize;
        uint32_t uncompSize;
        uint16_t compMethod;
    };
    ZipEntry* m_entries = nullptr;
    int m_entryCount = 0;

    // Parse OPF XML
    bool parseOpf(const char* opfData, size_t opfLen);

    // Find manifest item by id
    int findManifestById(const std::string& id) const;
    // Get href full path
    std::string manifestPath(int idx) const;

    // Read a file from the cached ZIP
    bool readZipEntry(const char* path, char* buf, size_t* size) const;

    // Parse ZIP central directory (uses cached data)
    bool parseCentralDir();

    // Decompress deflate data
    static bool decompressDeflate(const uint8_t* src, size_t srcLen,
                                   uint8_t* dst, size_t* dstLen);
};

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