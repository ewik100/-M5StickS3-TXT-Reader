#include "ui.h"
#include "config.h"
#include "storage.h"
#include "reader.h"
#include "web.h"
#include <M5Unified.h>
#include <M5GFX.h>
#include "fonts/reader_cyrillic.h"
#include <vector>

static std::vector<BookInfo> books;
static int selectedBook = 0;
static bool readerScreen = false;

static int screenW() { return M5.Display.width(); }
static int screenH() { return M5.Display.height(); }

static void prepareDisplay() {
    M5.Display.setTextWrap(false);
    M5.Display.setFont(&M5ReaderFont::font);
    M5.Display.setTextSize(1);
}

static String fitText(String value, int maxWidth) {
    if (M5.Display.textWidth(value) <= maxWidth) return value;
    while (!value.isEmpty() && M5.Display.textWidth(value + "...") > maxWidth) {
        int cut = value.length() - 1;
        while (cut > 0 && (static_cast<uint8_t>(value[cut]) & 0xC0) == 0x80) --cut;
        value.remove(cut);
    }
    return value + "...";
}

static void drawHeader(const char* section, const String& rightLabel) {
    const int w = screenW();
    M5.Display.fillRect(0, 0, w, 44, AppConfig::UI_PANEL);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawString("TXT READER", 8, 5);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.drawString(section, 8, 25);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    M5.Display.setTextDatum(TR_DATUM);
    M5.Display.drawString(rightLabel, w - 8, 14);
    M5.Display.setTextDatum(TL_DATUM);
}

static void drawFooter(const String& label) {
    const int w = screenW();
    const int h = screenH();
    M5.Display.fillRect(0, h - 23, w, 23, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.setTextSize(0.68f);
    M5.Display.drawString(fitText(label, w - 14), 7, h - 17);
    M5.Display.setTextSize(1);
}

void drawSplashScreen() {
    prepareDisplay();
    const int w = screenW();
    const int h = screenH();
    M5.Display.fillScreen(AppConfig::UI_BG);
    M5.Display.fillRoundRect(w / 2 - 49, h / 2 - 60, 98, 116, 18, AppConfig::UI_PANEL);
    M5.Display.fillRoundRect(w / 2 - 39, h / 2 - 49, 78, 82, 12, AppConfig::UI_PANEL_ALT);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawCentreString("TXT", w / 2, h / 2 - 31, 1);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    M5.Display.drawCentreString("Reader", w / 2, h / 2 - 3, 1);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.drawCentreString("M5StickS3", w / 2, h / 2 + 72, 1);
    M5.Display.fillRoundRect(w / 2 - 35, h / 2 + 96, 70, 4, 2, AppConfig::UI_LINE);
    M5.Display.fillRoundRect(w / 2 - 35, h / 2 + 96, 38, 4, 2, AppConfig::UI_ACCENT);
}

void showNotice(const String& title, const String& message, uint16_t accent) {
    prepareDisplay();
    const int w = screenW();
    const int h = screenH();
    M5.Display.fillScreen(AppConfig::UI_BG);
    M5.Display.fillRoundRect(9, h / 2 - 55, w - 18, 110, 14, AppConfig::UI_PANEL);
    M5.Display.fillRoundRect(9, h / 2 - 55, w - 18, 5, 3, accent);
    M5.Display.setTextColor(accent);
    M5.Display.drawString(fitText(title, w - 36), 18, h / 2 - 30);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    M5.Display.drawString(fitText(message, w - 36), 18, h / 2 + 2);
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
        showNotice("Не открыть", "Проверьте TXT-файл", AppConfig::UI_ACCENT_2);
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

    const int w = screenW();
    const int h = screenH();
    M5.Display.fillScreen(AppConfig::UI_BG);

    String status = String(connectedClients()) + " online";
    drawHeader("БИБЛИОТЕКА", status);

    if (books.empty()) {
        M5.Display.fillRoundRect(8, 60, w - 16, h - 112, 13, AppConfig::UI_PANEL);
        M5.Display.fillCircle(w / 2, 91, 16, AppConfig::UI_PANEL_ALT);
        M5.Display.setTextColor(AppConfig::UI_ACCENT);
        M5.Display.drawCentreString("+", w / 2, 78, 1);
        M5.Display.setTextColor(AppConfig::UI_TEXT);
        M5.Display.drawCentreString("Пока нет книг", w / 2, 119, 1);
        M5.Display.setTextColor(AppConfig::UI_MUTED);
        M5.Display.drawCentreString("Подключитесь к Wi-Fi", w / 2, 148, 1);
        M5.Display.drawCentreString("StickS3-Reader", w / 2, 167, 1);
        M5.Display.drawCentreString("и загрузите TXT", w / 2, 186, 1);
        drawFooter("A  ОБНОВИТЬ     B  НЕТ КНИГ");
        return;
    }

    const int visible = 4;
    const int top = 50;
    const int rowH = 38;
    const int gap = 4;
    int first = selectedBook - visible / 2;
    if (first < 0) first = 0;
    if (first + visible > static_cast<int>(books.size()))
        first = max(0, static_cast<int>(books.size()) - visible);

    for (int row = 0; row < visible && first + row < static_cast<int>(books.size()); ++row) {
        const int index = first + row;
        const int y = top + row * (rowH + gap);
        const bool selected = index == selectedBook;
        const uint16_t bg = selected ? AppConfig::UI_PANEL_ALT : AppConfig::UI_PANEL;

        M5.Display.fillRoundRect(7, y, w - 14, rowH, 9, bg);
        if (selected) {
            M5.Display.fillRoundRect(7, y, 4, rowH, 2, AppConfig::UI_ACCENT);
            M5.Display.drawRoundRect(7, y, w - 14, rowH, 9, AppConfig::UI_ACCENT);
        }

        M5.Display.fillRoundRect(14, y + 7, 25, 24, 5, AppConfig::UI_BG);
        M5.Display.setTextSize(0.62f);
        M5.Display.setTextColor(AppConfig::UI_ACCENT);
        M5.Display.drawCentreString("TXT", 26, y + 13, 1);
        M5.Display.setTextSize(1);

        M5.Display.setTextColor(selected ? AppConfig::UI_ACCENT : AppConfig::UI_TEXT);
        M5.Display.drawString(fitText(books[index].title, w - 62), 45, y + 4);
        M5.Display.setTextColor(AppConfig::UI_MUTED);
        String size = books[index].size < 1024
            ? String(books[index].size) + " B"
            : String(books[index].size / 1024) + " KB";
        M5.Display.drawString(size, 45, y + 21);
        if (selected) {
            M5.Display.fillCircle(w - 18, y + rowH / 2, 3, AppConfig::UI_ACCENT);
        }
    }

    String count = String(selectedBook + 1) + "/" + String(books.size());
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.setTextSize(0.62f);
    M5.Display.setTextDatum(TR_DATUM);
    M5.Display.drawString(count, w - 9, h - 31);
    M5.Display.setTextDatum(TL_DATUM);
    M5.Display.setTextSize(1);
    drawFooter("A  ВЫБРАТЬ     B  ОТКРЫТЬ");
}

void drawReaderScreen() {
    if (!Reader.hasBook()) { drawLibraryScreen(); return; }
    readerScreen = true;
    prepareDisplay();

    const int w = screenW();
    const int h = screenH();
    M5.Display.fillScreen(AppConfig::UI_BG);

    M5.Display.fillRect(0, 0, w, 48, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawString(fitText(Reader.title(), w - 16), 8, 5);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    String counter = "СТР. " + String(Reader.pageIndex() + 1) + " / " + String(Reader.pageCount());
    M5.Display.drawString(counter, 8, 25);

    const int barX = 8;
    const int barY = 43;
    const int barW = w - 16;
    M5.Display.fillRoundRect(barX, barY, barW, 3, 2, AppConfig::UI_LINE);
    int progress = (barW * Reader.progressPercent()) / 100;
    if (progress < 2) progress = 2;
    M5.Display.fillRoundRect(barX, barY, progress, 3, 2, AppConfig::UI_ACCENT);

    M5.Display.setTextColor(AppConfig::UI_TEXT);
    String pageText = Reader.currentPageText();
    int y = 55;
    int start = 0;
    const int lineStep = 18;
    while (start <= pageText.length() && y < h - 29) {
        int end = pageText.indexOf('\n', start);
        if (end < 0) end = pageText.length();
        String line = pageText.substring(start, end);
        M5.Display.drawString(line, 9, y);
        y += lineStep;
        if (end >= pageText.length()) break;
        start = end + 1;
    }

    drawFooter("A  СЛЕДУЮЩАЯ     B  НАЗАД");
}
