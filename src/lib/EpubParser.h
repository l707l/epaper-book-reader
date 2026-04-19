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
    std::string m_cacheDir;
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

    // Parse OPF XML
    bool parseOpf(const char* opfData, size_t opfLen);

    // Find manifest item by id
    int findManifestById(const std::string& id) const;
    // Get href full path
    std::string manifestPath(int idx) const;

    // Read a file from the ZIP
    bool readZipEntry(const char* path, char* buf, size_t* size) const;

    // Extract cover image
    bool extractCover();
};
