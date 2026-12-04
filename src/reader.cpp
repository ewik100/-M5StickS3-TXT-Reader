#include "reader.h"
#include "config.h"
#include "settings.h"
#include <M5Unified.h>

TxtReader Reader;

static String basenameWithoutExtension(const String& path) {
    int slash = path.lastIndexOf('/');
    String name = slash >= 0 ? path.substring(slash + 1) : path;
    int dot = name.lastIndexOf('.');
    return dot > 0 ? name.substring(0, dot) : name;
}

bool TxtReader::open(const String& path) {
    // Keep the current book visible until the replacement has been fully read.
    if (!Storage.exists(path)) return false;

    fs::FS* filesystem = Storage.fsForPath(path);
    if (!filesystem) return false;
    File file = filesystem->open(Storage.physicalPath(path), FILE_READ);
    if (!file || file.isDirectory()) return false;
    size_t size = file.size();
    if (size > AppConfig::MAX_BOOK_BYTES) {
        file.close();
        return false;
    }

    String text;
    if (!text.reserve(size + 1)) {
        file.close();
        return false;
    }
    while (file.available()) {
        int c = file.read();
        if (c < 0) break;
        text += static_cast<char>(c);
    }
    file.close();
    if (text.length() != size) return false;

    if (text.startsWith("\xEF\xBB\xBF")) text.remove(0, 3); // UTF-8 BOM.
    text.replace("\r\n", "\n");
    text.replace('\r', '\n');

    close();
    _path = path;
    _title = basenameWithoutExtension(path);
    paginate(text);
    if (_pages.empty()) _pages.push_back("(Пустая книга)");

    uint32_t remembered = Storage.lastBook() == path ? Storage.lastPage() : 0;
    setPage(remembered);
    return true;
}

void TxtReader::paginate(const String& text) {
    _pages.clear();
    String page;
    String line;
    uint16_t linesOnPage = 0;
    const ReaderSettingsData settings = getReaderSettings();
    M5.Display.setTextSize(settings.textScale);
    const int16_t maxWidth = M5.Display.width() - 26;
    const int lineStep = static_cast<int>(17.0f * settings.textScale);
    const uint16_t maxLines = static_cast<uint16_t>(max(1, (M5.Display.height() - 104) / lineStep + 1));

    auto pushLine = [&]() {
        if (linesOnPage > 0) page += '\n';
        page += line;
        ++linesOnPage;
        line = "";
        if (linesOnPage >= maxLines) {
            _pages.push_back(page);
            page = "";
            linesOnPage = 0;
        }
    };

    size_t i = 0;
    while (i < text.length()) {
        uint8_t c = static_cast<uint8_t>(text[i]);
        if (c == '\n') {
            pushLine();
            ++i;
            continue;
        }

        size_t bytes = 1;
        if ((c & 0xE0) == 0xC0) bytes = 2;
        else if ((c & 0xF0) == 0xE0) bytes = 3;
        else if ((c & 0xF8) == 0xF0) bytes = 4;
        if (i + bytes > text.length()) bytes = 1;

        String glyph = text.substring(i, i + bytes);
        i += bytes;
        String candidate = line + glyph;
        if (!line.isEmpty() && M5.Display.textWidth(candidate) > maxWidth) {
            int lastSpace = line.lastIndexOf(' ');
            if (lastSpace >= 0) {
                String carry = line.substring(lastSpace + 1);
                line.remove(lastSpace);
                pushLine();
                line = carry + glyph;
            } else {
                pushLine();
                line = glyph;
            }
        } else {
            line = candidate;
        }
    }

    if (!line.isEmpty()) pushLine();
    if (linesOnPage > 0) _pages.push_back(page);
    M5.Display.setTextSize(1.0f);
}

bool TxtReader::hasBook() const { return !_path.isEmpty() && !_pages.empty(); }
void TxtReader::nextPage() { if (_page + 1 < _pages.size()) setPage(_page + 1); }
void TxtReader::previousPage() { if (_page > 0) setPage(_page - 1); }
void TxtReader::setPage(uint32_t page) {
    if (_pages.empty()) { _page = 0; return; }
    if (page >= _pages.size()) page = static_cast<uint32_t>(_pages.size() - 1);
    _page = page;
    Storage.saveLastBook(_path, _page);
}
uint32_t TxtReader::pageIndex() const { return _page; }
uint32_t TxtReader::pageCount() const { return static_cast<uint32_t>(_pages.size()); }
uint8_t TxtReader::progressPercent() const {
    if (_pages.size() <= 1) return 100;
    return static_cast<uint8_t>((static_cast<uint64_t>(_page + 1) * 100) / _pages.size());
}
String TxtReader::title() const { return _title; }
String TxtReader::currentPageText() const { return _pages.empty() ? "" : _pages[_page]; }
String TxtReader::currentPath() const { return _path; }
void TxtReader::close() {
    _path = "";
    _title = "";
    _pages.clear();
    _page = 0;
}
