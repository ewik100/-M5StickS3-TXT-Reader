#include "ui.h"
#include "config.h"
#include "storage.h"
#include "reader.h"
#include <M5Unified.h>
#include <M5GFX.h>
#include "fonts/reader_cyrillic.h"
#include <vector>

static std::vector<BookInfo> books;
static int selectedBook = 0;
static bool readerScreen = false;

static void prepareDisplay() {
    M5.Display.setTextWrap(false);
    M5.Display.setFont(&M5ReaderFont::font); // Bundled UTF-8 font with Cyrillic glyphs.
    M5.Display.setTextSize(1);
}

void drawSplashScreen() {
    prepareDisplay();
    M5.Display.fillScreen(AppConfig::UI_BG);
    M5.Display.fillRoundRect(19, 57, 97, 112, 18, AppConfig::UI_PANEL);
    M5.Display.fillRoundRect(28, 68, 79, 88, 12, AppConfig::UI_PANEL_ALT);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawString("TXT", 46, 83);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    M5.Display.drawString("Reader", 37, 112);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.drawString("M5StickS3", 34, 178);
}

void showNotice(const String& title, const String& message, uint16_t accent) {
    prepareDisplay();
    M5.Display.fillScreen(AppConfig::UI_BG);
    M5.Display.fillRoundRect(10, 58, 115, 124, 14, AppConfig::UI_PANEL);
    M5.Display.fillRoundRect(10, 58, 115, 5, 3, accent);
    M5.Display.setTextColor(accent);
    M5.Display.drawString(title, 19, 77);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    M5.Display.drawString(message, 19, 111);
}

void refreshBookList() {
    books = Storage.listBooks();
    if (books.empty()) selectedBook = 0;
    else if (selectedBook >= static_cast<int>(books.size())) selectedBook = static_cast<int>(books.size()) - 1;
}

void moveBookSelection(int delta) {
    if (books.empty()) return;
    selectedBook += delta;
    if (selectedBook < 0) selectedBook = static_cast<int>(books.size()) - 1;
    if (selectedBook >= static_cast<int>(books.size())) selectedBook = 0;
    drawLibraryScreen();
}

void openSelectedBook() {
    if (books.empty() || selectedBook < 0 || selectedBook >= static_cast<int>(books.size())) return;
    if (Reader.open(books[selectedBook].path)) {
        readerScreen = true;
        drawReaderScreen();
    } else {
        showNotice("Не открыть", "Проверьте TXT", AppConfig::UI_ACCENT_2);
    }
}

void returnToLibrary() {
    readerScreen = false;
    refreshBookList();
    drawLibraryScreen();
}

bool isReaderScreen() { return readerScreen; }

void drawLibraryScreen() {
    readerScreen = false;
    refreshBookList();
    prepareDisplay();
    M5.Display.fillScreen(AppConfig::UI_BG);

    M5.Display.fillRect(0, 0, 135, 47, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawString("M5  /  TXT", 9, 7);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.drawString("КНИГИ", 9, 28);
    M5.Display.fillCircle(119, 17, 4, AppConfig::UI_ACCENT);

    M5.Display.setTextColor(AppConfig::UI_TEXT);
    if (books.empty()) {
        M5.Display.fillRoundRect(9, 65, 117, 118, 12, AppConfig::UI_PANEL);
        M5.Display.setTextColor(AppConfig::UI_ACCENT_2);
        M5.Display.drawString("Библиотека", 20, 84);
        M5.Display.setTextColor(AppConfig::UI_TEXT);
        M5.Display.drawString("пока пуста", 20, 108);
        M5.Display.setTextColor(AppConfig::UI_MUTED);
        M5.Display.drawString("Подключитесь к", 20, 137);
        M5.Display.drawString("Wi-Fi и загрузите", 20, 155);
        M5.Display.drawString("TXT-файл", 20, 173);
    } else {
        uint8_t visible = 3;
        int start = selectedBook > 1 ? selectedBook - 1 : 0;
        if (start + visible > static_cast<int>(books.size())) start = max(0, static_cast<int>(books.size()) - visible);
        for (uint8_t row = 0; row < visible && start + row < static_cast<int>(books.size()); ++row) {
            int index = start + row;
            int y = 62 + row * 53;
            bool selected = index == selectedBook;
            uint16_t bg = selected ? AppConfig::UI_PANEL_ALT : AppConfig::UI_PANEL;
            M5.Display.fillRoundRect(8, y, 119, 45, 9, bg);
            if (selected) M5.Display.fillRoundRect(8, y, 4, 45, 2, AppConfig::UI_ACCENT);
            M5.Display.setTextColor(selected ? AppConfig::UI_ACCENT : AppConfig::UI_TEXT);
            M5.Display.drawString("TXT", 13, y + 9);
            M5.Display.setTextColor(AppConfig::UI_TEXT);
            M5.Display.drawString(books[index].title, 37, y + 5);
            M5.Display.setTextColor(AppConfig::UI_MUTED);
            String size = books[index].size < 1024 ? String(books[index].size) + " B" : String(books[index].size / 1024) + " KB";
            M5.Display.drawString(size, 37, y + 26);
        }
    }

    M5.Display.fillRect(0, 218, 135, 22, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.setTextSize(0.72f);
    M5.Display.drawString("A:MOVE     B:OPEN", 8, 222);
}

void drawReaderScreen() {
    if (!Reader.hasBook()) { drawLibraryScreen(); return; }
    readerScreen = true;
    prepareDisplay();
    M5.Display.fillScreen(AppConfig::UI_BG);

    M5.Display.fillRect(0, 0, 135, 42, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawString(Reader.title(), 8, 5);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    String counter = String(Reader.pageIndex() + 1) + "/" + String(Reader.pageCount());
    M5.Display.drawString(counter, 8, 24);

    M5.Display.setTextColor(AppConfig::UI_TEXT);
    String pageText = Reader.currentPageText();
    int y = 52;
    int start = 0;
    while (start <= pageText.length() && y < 213) {
        int end = pageText.indexOf('\n', start);
        if (end < 0) end = pageText.length();
        String line = pageText.substring(start, end);
        M5.Display.drawString(line, 9, y);
        y += 18;
        if (end >= pageText.length()) break;
        start = end + 1;
    }

    M5.Display.fillRect(0, 218, 135, 22, AppConfig::UI_PANEL);
    uint16_t trackW = 119;
    M5.Display.fillRoundRect(8, 220, trackW, 3, 2, AppConfig::UI_LINE);
    uint16_t progressWidth = (trackW * Reader.progressPercent()) / 100;
    if (progressWidth < 2) progressWidth = 2;
    M5.Display.fillRoundRect(8, 220, progressWidth, 3, 2, AppConfig::UI_ACCENT);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.setTextSize(0.62f);
    M5.Display.drawString("A:NEXT  B:PREV  B-HOLD:LIB", 8, 225);
}
