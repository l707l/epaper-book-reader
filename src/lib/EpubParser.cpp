#include "EpubParser.h"
#include <FS.h>
#include <SPIFFS.h>
#include <cstring>
#include <cstdlib>

// ─── Minimal XML helpers ──────────────────────────────────────────────────────

static bool xmlFindAttr(const char* xml, size_t len, const char* tag,
                        const char* attr, std::string& out) {
    char buf[64];
    snprintf(buf, sizeof(buf), "<%s", tag);
    const char* p = strstr(xml, buf);
    if (!p) return false;
    p += strlen(buf);
    char attrBuf[64];
    snprintf(attrBuf, sizeof(attrBuf), "%s=\"", attr);
    const char* ap = strstr(p, attrBuf);
    if (!ap || ap >= xml + len) return false;
    ap += strlen(attrBuf);
    const char* end = strchr(ap, '"');
    if (!end) return false;
    out.assign(ap, end - ap);
    return true;
}

static bool xmlReadTag(const char* xml, size_t len, const char* tag,
                       std::string& out) {
    char buf[64];
    snprintf(buf, sizeof(buf), "<%s", tag);
    const char* p = strstr(xml, buf);
    if (!p) return false;
    p = strchr(p, '>');
    if (!p) return false;
    p++;
    const char* end = strstr(p, "</");
    if (!end) return false;
    out.assign(p, end - p);
    return true;
}

// ─── Simple in-memory ZIP ─────────────────────────────────────────────────────
// Supports: stored (uncompressed) deflate entries

struct ZipCentralDir {
    char filename[256];
    uint32_t localOffset;
    uint16_t compSize;
    uint16_t uncompSize;
    uint8_t compMethod;
};

static bool parseZipCentralDir(const uint8_t* data, size_t dataLen,
                                ZipCentralDir* entries, int maxEntries,
                                int* outCount) {
    if (dataLen < 22) return false;
    // Find End of Central Directory
    const uint8_t* p = data + dataLen - 22;
    while (p > data && !(p[0] == 0x50 && p[1] == 0x4b && p[2] == 0x05 && p[3] == 0x06)) {
        p--;
        if (p < data + 4) return false;
    }
    if (p[0] != 0x50 || p[1] != 0x4b || p[2] != 0x05 || p[3] != 0x06) return false;

    uint16_t numEntries = *(uint16_t*)(p + 10);
    uint32_t cdOffset = *(uint32_t*)(p + 16);

    if (numEntries > (uint16_t)maxEntries) numEntries = maxEntries;
    *outCount = 0;

    const uint8_t* cd = data + cdOffset;
    for (uint16_t i = 0; i < numEntries; i++) {
        if (cd[0] != 0x50 || cd[1] != 0x4b || cd[2] != 0x01 || cd[3] != 0x02) break;
        uint16_t fnameLen = *(uint16_t*)(cd + 28);
        uint16_t extraLen = *(uint16_t*)(cd + 30);
        uint16_t commentLen = *(uint16_t*)(cd + 32);
        entries[*outCount].compMethod = *(uint16_t*)(cd + 10);
        entries[*outCount].compSize = *(uint32_t*)(cd + 20);
        entries[*outCount].uncompSize = *(uint32_t*)(cd + 24);
        entries[*outCount].localOffset = *(uint32_t*)(cd + 42);
        if (fnameLen >= 256) fnameLen = 255;
        memcpy(entries[*outCount].filename, cd + 46, fnameLen);
        entries[*outCount].filename[fnameLen] = 0;
        (*outCount)++;
        cd += 46 + fnameLen + extraLen + commentLen;
    }
    return true;
}

static bool decompressDeflate(const uint8_t* src, size_t srcLen,
                               uint8_t* dst, size_t* dstLen) {
    // Use zlib-style inflate
    // Simple wrapper - use Arduino's built-in
    // Try to use inflateInit2
    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    strm.next_in = (Bytef*)src;
    strm.avail_in = srcLen;

    if (inflateInit2(&strm, -15) != Z_OK) return false;

    strm.next_out = dst;
    strm.avail_out = *dstLen;

    int ret = inflate(&strm, Z_FINISH);
    *dstLen = strm.total_out;
    inflateEnd(&strm);
    return ret == Z_STREAM_END;
}

// ─── EPUB Parser ──────────────────────────────────────────────────────────────

EpubParser::EpubParser(const char* filepath) : m_opened(false), m_meta{} {
    m_filepath = filepath;
}

EpubParser::~EpubParser() { close(); }

bool EpubParser::open() {
    close();
    File f = SPIFFS.open(m_filepath.c_str(), "r");
    if (!f) {
        // Try as absolute path
        f = SPIFFS.open(m_filepath.c_str(), "r");
    }
    if (!f) return false;

    size_t fileSize = f.size();
    uint8_t* zipData = (uint8_t*)malloc(fileSize);
    if (!zipData) { f.close(); return false; }
    f.read(zipData, fileSize);
    f.close();

    ZipCentralDir entries[128];
    int numEntries = 0;
    if (!parseZipCentralDir(zipData, fileSize, entries, 128, &numEntries)) {
        free(zipData);
        return false;
    }

    // Find container.xml
    char containerXml[4096];
    size_t containerSize = sizeof(containerXml);
    if (!readZipEntry("/META-INF/container.xml", containerXml, &containerSize)) {
        free(zipData);
        return false;
    }

    // Get OPF path from container.xml
    std::string opfRel;
    if (!xmlFindAttr(containerXml, containerSize, "rootfile", "full-path", opfRel)) {
        free(zipData);
        return false;
    }

    m_opfPath = opfRel;
    // Base path is the directory containing the OPF
    size_t lastSlash = m_opfPath.rfind('/');
    if (lastSlash != std::string::npos) {
        m_basePath = m_opfPath.substr(0, lastSlash + 1);
    } else {
        m_basePath = "";
    }

    // Read OPF
    char opfData[8192];
    size_t opfSize = sizeof(opfData);
    if (!readZipEntry(m_opfPath.c_str(), opfData, &opfSize)) {
        free(zipData);
        return false;
    }

    // Set up a path from which we can read entries
    // For simplicity, store the zipData in the object
    // (we'll re-use entries array to read from zipData directly)

    // Re-parse to find manifest items and spine
    parseOpf(opfData, opfSize);

    m_meta.spineCount = m_spine.size();

    // Find cover (look for item with cover-image property)
    for (auto& item : m_manifest) {
        if (item.mediaType.find("image") != std::string::npos &&
            (item.href.find("cover") != std::string::npos ||
             item.href.find("Cover") != std::string::npos)) {
            m_coverPath = m_basePath + item.href;
            break;
        }
    }

    // Try to read nav file for TOC (EPUB 3)
    for (auto& item : m_manifest) {
        if (item.mediaType == "application/xhtml+xml" &&
            item.href.find("nav") != std::string::npos) {
            char navData[8192];
            size_t navSize = sizeof(navData);
            std::string navPath = m_basePath + item.href;
            if (readZipEntry(navPath.c_str(), navData, &navSize)) {
                // Parse nav for TOC entries
                const char* navp = navData;
                const char* tocEnd = strstr(navp, "</nav>");
                while (navp && navp < tocEnd) {
                    const char* a = strstr(navp, "<a ");
                    if (!a || a > tocEnd) break;
                    const char* hrefStart = strstr(a, "href=\"");
                    const char* hrefEnd = hrefStart ? strchr(hrefStart + 6, '"') : nullptr;
                    const char* textStart = a + 4;
                    while (textStart < tocEnd && *textStart != '>') textStart++;
                    const char* textEnd = strstr(textStart, "</a>");
                    if (hrefStart && hrefEnd && textEnd && textEnd < tocEnd) {
                        EpubChapter ch;
                        ch.href.assign(hrefStart + 6, hrefEnd - hrefStart - 6);
                        ch.title.assign(textStart + 1, textEnd - textStart - 1);
                        // Strip any inner tags
                        char tmp[256];
                        htmlToPlain(ch.title.c_str(), ch.title.size(), tmp, sizeof(tmp));
                        ch.title = tmp;
                        ch.spineIndex = -1;
                        m_chapters.push_back(ch);
                        navp = textEnd + 4;
                    } else {
                        break;
                    }
                }
            }
        }
    }

    // Map TOC hrefs to spine indices
    for (auto& ch : m_chapters) {
        int idx = -1;
        for (int i = 0; i < (int)m_manifest.size(); i++) {
            if (m_manifest[i].href == ch.href) {
                idx = i;
                break;
            }
        }
        if (idx >= 0) {
            for (int s = 0; s < (int)m_spine.size(); s++) {
                if (m_spine[s] == idx) {
                    ch.spineIndex = s;
                    break;
                }
            }
        }
    }

    m_opened = true;
    // Note: zipData leak — for now we keep it in memory
    // In production, we'd cache the zip or individual entries
    free(zipData);
    return true;
}

void EpubParser::close() {
    m_opened = false;
    m_manifest.clear();
    m_spine.clear();
    m_chapters.clear();
    m_meta = EpubMetadata();
    m_coverPath.clear();
}

bool EpubParser::readZipEntry(const char* path, char* buf, size_t* size) const {
    File f = SPIFFS.open(m_filepath.c_str(), "r");
    if (!f) return false;
    size_t fileSize = f.size();
    uint8_t* zipData = (uint8_t*)malloc(fileSize);
    if (!zipData) { f.close(); return false; }
    f.read(zipData, fileSize);
    f.close();

    ZipCentralDir entries[128];
    int numEntries = 0;
    if (!parseZipCentralDir(zipData, fileSize, entries, 128, &numEntries)) {
        free(zipData);
        return false;
    }

    bool found = false;
    for (int i = 0; i < numEntries; i++) {
        if (strcmp(entries[i].filename, path) == 0 ||
            strcmp(entries[i].filename, path + 1) == 0) {
            const uint8_t* lh = zipData + entries[i].localOffset;
            if (lh[0] != 0x50 || lh[1] != 0x4b || lh[2] != 0x03 || lh[3] != 0x04) continue;
            uint16_t fnameLen = *(uint16_t*)(lh + 26);
            uint16_t extraLen = *(uint16_t*)(lh + 28);
            const uint8_t* dataStart = lh + 30 + fnameLen + extraLen;
            uint32_t compSize = entries[i].compMethod == 0
                ? entries[i].compSize
                : entries[i].compSize;
            if (entries[i].compMethod == 0) {
                // Stored
                size_t toCopy = min(*size, (size_t)entries[i].uncompSize);
                memcpy(buf, dataStart, toCopy);
                *size = toCopy;
                found = true;
            } else {
                // Deflate
                size_t dstLen = *size;
                if (decompressDeflate(dataStart, compSize, (uint8_t*)buf, &dstLen)) {
                    *size = dstLen;
                    found = true;
                }
            }
            break;
        }
    }

    free(zipData);
    return found;
}

bool EpubParser::parseOpf(const char* opfData, size_t opfLen) {
    // Parse manifest items
    const char* p = opfData;
    while ((p = strstr(p, "<item")) != nullptr && p < opfData + opfLen) {
        ManifestItem item;
        if (xmlFindAttr(opfData, opfLen, "item", "id", item.id) &&
            xmlFindAttr(opfData, opfLen, "item", "href", item.href) &&
            xmlFindAttr(opfData, opfLen, "item", "media-type", item.mediaType)) {
            m_manifest.push_back(item);
        }
        p++;
    }

    // Parse spine
    const char* spineStart = strstr(opfData, "<spine");
    if (spineStart) {
        const char* p2 = spineStart;
        while ((p2 = strstr(p2, "<itemref")) != nullptr && p2 < opfData + opfLen) {
            std::string idref;
            if (xmlFindAttr(opfData, opfLen - (p2 - opfData), "itemref", "idref", idref)) {
                int mi = findManifestById(idref);
                if (mi >= 0) m_spine.push_back(mi);
            }
            p2++;
        }
    }

    // Metadata
    xmlReadTag(opfData, opfLen, "dc:title", m_meta.title);
    xmlReadTag(opfData, opfLen, "dc:creator", m_meta.author);
    xmlReadTag(opfData, opfLen, "dc:language", m_meta.language);

    if (m_meta.title.empty()) m_meta.title = "Sin titulo";
    if (m_meta.author.empty()) m_meta.author = "Autor desconocido";

    return true;
}

int EpubParser::findManifestById(const std::string& id) const {
    for (int i = 0; i < (int)m_manifest.size(); i++) {
        if (m_manifest[i].id == id) return i;
    }
    return -1;
}

std::string EpubParser::manifestPath(int idx) const {
    if (idx < 0 || idx >= (int)m_manifest.size()) return "";
    return m_basePath + m_manifest[idx].href;
}

size_t EpubParser::readChapter(int spineIndex, char* buf, size_t maxLen) {
    if (spineIndex < 0 || spineIndex >= (int)m_spine.size()) return 0;
    int mi = m_spine[spineIndex];
    std::string path = manifestPath(mi);
    size_t htmlSize = maxLen;
    if (!readZipEntry(path.c_str(), buf, &htmlSize)) return 0;
    buf[htmlSize] = 0;

    // Strip HTML tags
    static char plain[16384];
    size_t plainLen = htmlToPlain(buf, htmlSize, plain, sizeof(plain) - 1);
    plain[plainLen] = 0;

    // Word wrap
    static char wrapped[16384];
    int wrappedLen = wrapText(plain, plainLen, wrapped, sizeof(wrapped) - 1, 58);
    wrapped[wrappedLen] = 0;

    size_t outLen = min(maxLen - 1, (size_t)wrappedLen);
    memcpy(buf, wrapped, outLen);
    buf[outLen] = 0;
    return outLen;
}

// ─── HTML → Plain Text ─────────────────────────────────────────────────────────

size_t EpubParser::htmlToPlain(const char* html, size_t htmlLen,
                                char* plain, size_t maxPlain) {
    size_t outIdx = 0;
    bool inTag = false;
    bool inEntity = false;
    char entity[8];
    int entityIdx = 0;

    for (size_t i = 0; i < htmlLen && outIdx + 1 < maxPlain; i++) {
        char c = html[i];

        if (inEntity) {
            entity[entityIdx++] = c;
            if (c == ';') {
                entity[entityIdx] = 0;
                // Decode common entities
                if (strcmp(entity, "&nbsp;") == 0 || strcmp(entity, "&#160;") == 0) {
                    plain[outIdx++] = ' ';
                } else if (strcmp(entity, "&lt;") == 0) {
                    plain[outIdx++] = '<';
                } else if (strcmp(entity, "&gt;") == 0) {
                    plain[outIdx++] = '>';
                } else if (strcmp(entity, "&amp;") == 0) {
                    plain[outIdx++] = '&';
                } else if (strcmp(entity, "&quot;") == 0 || strcmp(entity, "&#34;") == 0) {
                    plain[outIdx++] = '"';
                } else if (entity[0] == '&' && entity[1] == '#') {
                    int code = atoi(entity + 2);
                    if (code >= 32 && code < 128) plain[outIdx++] = (char)code;
                } else if (entityIdx < 7) {
                    // Unknown entity — skip &
                    for (int k = 0; k < entityIdx - 1; k++) {
                        if (outIdx < maxPlain - 1) plain[outIdx++] = entity[k];
                    }
                }
                inEntity = false;
                entityIdx = 0;
            } else if (entityIdx >= 7) {
                inEntity = false;
                entityIdx = 0;
            }
            continue;
        }

        if (c == '<') {
            inTag = true;
            // Handle <br> and <p> as newlines
            if (strncmp(html + i, "<br", 3) == 0 || strncmp(html + i, "<p", 2) == 0 || strncmp(html + i, "<div", 4) == 0) {
                if (outIdx > 0 && plain[outIdx - 1] != '\n') {
                    plain[outIdx++] = '\n';
                }
            }
            continue;
        }
        if (c == '&') {
            inEntity = true;
            entityIdx = 0;
            continue;
        }
        if (inTag) {
            if (c == '>') inTag = false;
            continue;
        }

        // Normal character
        if (c >= 32 || c == '\t' || c == '\n' || c == '\r') {
            // Collapse whitespace
            if (c == ' ' && outIdx > 0 && plain[outIdx - 1] == ' ') {
                continue; // skip duplicate space
            }
            if ((c == '\n' || c == '\r') && outIdx > 0 && plain[outIdx - 1] == '\n') {
                continue; // skip blank line
            }
            plain[outIdx++] = c;
        }
    }

    // Trim trailing whitespace/newlines
    while (outIdx > 0 && (plain[outIdx - 1] == ' ' || plain[outIdx - 1] == '\n')) {
        outIdx--;
    }
    return outIdx;
}

// ─── Word Wrap ────────────────────────────────────────────────────────────────

int EpubParser::wrapText(const char* plain, size_t plainLen,
                         char* out, size_t maxOut,
                         int maxCharsPerLine) {
    int outIdx = 0;
    int lineStart = 0;
    int lastSpace = -1;
    int lastSpaceIdx = -1;

    for (int i = 0; i < (int)plainLen && outIdx < (int)maxOut - 1; i++) {
        char c = plain[i];
        if (c == '\n') {
            // Hard newline
            for (int j = lineStart; j < i && outIdx < (int)maxOut - 1; j++) {
                out[outIdx++] = plain[j];
            }
            out[outIdx++] = '\n';
            lineStart = i + 1;
            lastSpace = -1;
            lastSpaceIdx = -1;
            continue;
        }

        if (c == ' ' || c == '\t') {
            lastSpace = c;
            lastSpaceIdx = i;
        }

        int lineLen = i - lineStart;
        if (lineLen >= maxCharsPerLine) {
            if (lastSpaceIdx >= lineStart) {
                // Break at last space
                for (int j = lineStart; j < lastSpaceIdx && outIdx < (int)maxOut - 1; j++) {
                    out[outIdx++] = plain[j];
                }
                out[outIdx++] = '\n';
                lineStart = lastSpaceIdx + 1;
                lastSpace = -1;
                lastSpaceIdx = -1;
            } else {
                // Force break
                out[outIdx++] = '\n';
                lineStart = i;
            }
        }
    }

    // Flush remaining
    for (int j = lineStart; j < (int)plainLen && outIdx < (int)maxOut - 1; j++) {
        out[outIdx++] = plain[j];
    }

    return outIdx;
}
