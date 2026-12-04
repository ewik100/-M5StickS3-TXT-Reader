#include "ui.h"
#include "config.h"
#include "storage.h"
#include "reader.h"
#include "web.h"
#include "settings.h"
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
    if (maxWidth <= 0) return "";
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
    M5.Display.setTextSize(1.15f);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.drawString("TXT READER", 8, 3);
    M5.Display.setTextSize(1.0f);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.drawString(section, 8, 25);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    String label = fitText(rightLabel, w / 2 - 12);
    M5.Display.drawString(label, w - 8 - M5.Display.textWidth(label), 14);
}

static void drawFooter(const String& label) {
    const int w = screenW();
    const int h = screenH();
    M5.Display.fillRect(0, h - 23, w, 23, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.setTextSize(1.0f);
    M5.Display.drawString(fitText(label, w - 14), 7, h - 17);
    M5.Display.setTextSize(1);
}

void drawSplashScreen() {
    prepareDisplay();
    const int w = screenW();
    const int h = screenH();
    M5.Display.fillScreen(AppConfig::UI_BG);

    const int cardX = w / 2 - 48;
    const int cardY = h / 2 - 67;
    M5.Display.fillRoundRect(cardX, cardY, 96, 116, 18, AppConfig::UI_PANEL);
    M5.Display.fillRoundRect(cardX + 10, cardY + 10, 76, 80, 12, AppConfig::UI_PANEL_ALT);
    M5.Display.drawRoundRect(cardX + 17, cardY + 17, 62, 66, 8, AppConfig::UI_LINE);
    M5.Display.fillRoundRect(cardX + 27, cardY + 29, 42, 4, 2, AppConfig::UI_ACCENT);
    M5.Display.fillRoundRect(cardX + 27, cardY + 41, 34, 3, 2, AppConfig::UI_MUTED);
    M5.Display.fillRoundRect(cardX + 27, cardY + 51, 38, 3, 2, AppConfig::UI_MUTED);
    M5.Display.setTextColor(AppConfig::UI_TEXT);
    M5.Display.drawCenterString("TXT", w / 2, cardY + 64, 1);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.drawCenterString("M5StickS3", w / 2, cardY + 96, 1);
    M5.Display.fillRoundRect(w / 2 - 35, cardY + 124, 70, 4, 2, AppConfig::UI_LINE);
    M5.Display.fillRoundRect(w / 2 - 35, cardY + 124, 48, 4, 2, AppConfig::UI_ACCENT);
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
    M5.Display.setTextSize(1.0f);
    M5.Display.drawString(fitText(message, w - 36), 18, h / 2 + 2);
    M5.Display.setTextSize(1);
}

void refreshBookList() {
    books = Storage.listBooks();
    if (books.empty()) selectedBook = 0;
    else if (selectedBook >= static_cast<int>(books.size())) selectedBook = static_cast<int>(books.size()) - 1;
}

void moveBookSelection(int delta) {
    if (books.empty()) {
        refreshBookList();
        if (books.empty()) {
            drawLibraryScreen();
            return;
        }
    }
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
    prepareDisplay();

    const int w = screenW();
    const int h = screenH();
    M5.Display.fillScreen(AppConfig::UI_BG);

    String status = String(connectedClients()) + " WI-FI";
    drawHeader("БИБЛИОТЕКА", status);

    if (books.empty()) {
        const int cardY = 58;
        const int cardH = h - 92;
        M5.Display.fillRoundRect(8, cardY, w - 16, cardH, 13, AppConfig::UI_PANEL);
        M5.Display.fillCircle(w / 2, cardY + 33, 17, AppConfig::UI_PANEL_ALT);
        M5.Display.setTextColor(AppConfig::UI_ACCENT);
        M5.Display.drawCenterString("+", w / 2, cardY + 21, 1);
        M5.Display.setTextColor(AppConfig::UI_TEXT);
        M5.Display.drawCenterString("Пока нет книг", w / 2, cardY + 61, 1);
        M5.Display.setTextColor(AppConfig::UI_MUTED);
        M5.Display.setTextSize(1.0f);
        M5.Display.drawCenterString("Подключитесь к Wi-Fi", w / 2, cardY + 88, 1);
        M5.Display.drawCenterString("StickS3-Reader", w / 2, cardY + 108, 1);
        M5.Display.drawCenterString("192.168.4.1", w / 2, cardY + 128, 1);
        M5.Display.setTextSize(1);
        drawFooter("A  ОБНОВИТЬ");
        return;
    }

    const int visible = min(3, max(1, (h - 68) / 55));
    const int top = 50;
    const int rowH = min(48, max(40, (h - 78) / visible - 4));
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

        M5.Display.fillRoundRect(14, y + 6, 25, rowH - 12, 5, AppConfig::UI_BG);
        M5.Display.setTextSize(1.0f);
        M5.Display.setTextColor(AppConfig::UI_ACCENT);
        M5.Display.drawCenterString("TXT", 26, y + rowH / 2 - 5, 1);
        M5.Display.setTextSize(1);

        M5.Display.setTextColor(selected ? AppConfig::UI_ACCENT : AppConfig::UI_TEXT);
        M5.Display.setTextSize(1.12f);
        M5.Display.drawString(fitText(books[index].title, w - 62), 45, y + 2);
        M5.Display.setTextSize(1.0f);
        M5.Display.setTextColor(AppConfig::UI_MUTED);
        String size = books[index].size < 1024
            ? String(books[index].size) + " B"
            : String(books[index].size / 1024) + " KB";
        size += books[index].path.startsWith("/sd/") ? " · SD" : " · FLASH";
        M5.Display.drawString(fitText(size, w - 58), 45, y + rowH - 14);
        M5.Display.setTextSize(1);
        if (selected) M5.Display.fillCircle(w - 18, y + rowH / 2, 3, AppConfig::UI_ACCENT);
    }

    String count = String(selectedBook + 1) + "/" + String(books.size());
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    M5.Display.setTextSize(1.0f);
    M5.Display.drawString(count, w - 9 - M5.Display.textWidth(count), h - 31);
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

    M5.Display.fillRect(0, 0, w, 49, AppConfig::UI_PANEL);
    M5.Display.setTextColor(AppConfig::UI_ACCENT);
    M5.Display.setTextSize(1.08f);
    M5.Display.drawString(fitText(Reader.title(), w - 16), 8, 4);
    M5.Display.setTextSize(1.0f);
    M5.Display.setTextColor(AppConfig::UI_MUTED);
    String counter = String(Reader.pageIndex() + 1) + "/" + String(Reader.pageCount());
    String percent = String(Reader.progressPercent()) + "%";
    M5.Display.drawString(counter, 8, 25);
    M5.Display.drawString(percent, w - 8 - M5.Display.textWidth(percent), 25);

    const int barX = 8;
    const int barY = 44;
    const int barW = w - 16;
    M5.Display.fillRoundRect(barX, barY, barW, 3, 2, AppConfig::UI_LINE);
    int progress = (barW * Reader.progressPercent()) / 100;
    if (progress < 2) progress = 2;
    M5.Display.fillRoundRect(barX, barY, progress, 3, 2, AppConfig::UI_ACCENT);

    const int paperX = 6;
    const int paperY = 55;
    const int paperW = w - 12;
    const int paperH = h - 81;
    M5.Display.fillRoundRect(paperX, paperY, paperW, paperH, 9, AppConfig::UI_PAPER);
    M5.Display.drawRoundRect(paperX, paperY, paperW, paperH, 9, AppConfig::UI_PAPER_LINE);

    const ReaderSettingsData settings = getReaderSettings();
    const uint16_t paperColor = settings.darkPaper ? 0x18E3 : AppConfig::UI_PAPER;
    const uint16_t inkColor = settings.darkPaper ? 0xFFFF : AppConfig::UI_INK;
    M5.Display.fillRoundRect(paperX, paperY, paperW, paperH, 9, paperColor);
    M5.Display.drawRoundRect(paperX, paperY, paperW, paperH, 9,
                             settings.darkPaper ? AppConfig::UI_LINE : AppConfig::UI_PAPER_LINE);
    M5.Display.setTextSize(settings.textScale);
    M5.Display.setTextColor(inkColor);
    String pageText = Reader.currentPageText();
    int y = paperY + 9;
    int start = 0;
    const int lineStep = static_cast<int>(17.0f * settings.textScale);
    while (start <= pageText.length() && y < paperY + paperH - 7) {
        int end = pageText.indexOf('\n', start);
        if (end < 0) end = pageText.length();
        String line = pageText.substring(start, end);
        M5.Display.drawString(fitText(line, paperW - 14), paperX + 7, y);
        y += lineStep;
        if (end >= pageText.length()) break;
        start = end + 1;
    }

    M5.Display.setTextSize(1.0f);
    drawFooter("A  СЛЕДУЮЩАЯ   B  НАЗАД · УДЕРЖ. ВЫХОД");
}
