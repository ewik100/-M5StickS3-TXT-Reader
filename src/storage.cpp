#include "storage.h"
#include "config.h"
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>

BookStorage Storage;
static Preferences prefs;

static bool hasTxtExtension(const String& value) {
    String lower = value;
    lower.toLowerCase();
    return lower.endsWith(".txt");
}

bool BookStorage::begin() {
    if (!LittleFS.begin(false)) {
        Serial.println("LittleFS mount failed; trying format once...");
        if (!LittleFS.begin(true)) {
            Serial.println("LittleFS unavailable");
            return false;
        }
    }

    _fs = &LittleFS;
    _sdMounted = false;

    if (AppConfig::SD_CS_PIN >= 0 && AppConfig::SD_SCK_PIN >= 0 &&
        AppConfig::SD_MISO_PIN >= 0 && AppConfig::SD_MOSI_PIN >= 0) {
        SPI.begin(AppConfig::SD_SCK_PIN, AppConfig::SD_MISO_PIN,
                  AppConfig::SD_MOSI_PIN, AppConfig::SD_CS_PIN);
        if (SD.begin(AppConfig::SD_CS_PIN, SPI, 20000000)) {
            _fs = &SD;
            _sdMounted = true;
            Serial.println("External SD mounted");
        } else {
            Serial.println("External SD not found; using LittleFS");
        }
    }

    if (!_fs->exists(AppConfig::BOOKS_DIR)) {
        _fs->mkdir(AppConfig::BOOKS_DIR);
    }

    prefs.begin("txt-reader", false);
    return true;
}

fs::FS& BookStorage::fs() {
    return *_fs;
}

bool BookStorage::isUsingSD() const {
    return _sdMounted;
}

String BookStorage::storageName() const {
    return _sdMounted ? "microSD" : "Flash / LittleFS";
}

std::vector<BookInfo> BookStorage::listBooks() {
    std::vector<BookInfo> books;
    if (!_fs) return books;

    // Recover a book if power was lost between moving the previous file
    // to its backup name and installing the fully uploaded replacement.
    std::vector<String> backups;
    File recoveryDir = _fs->open(AppConfig::BOOKS_DIR, FILE_READ);
    if (recoveryDir && recoveryDir.isDirectory()) {
        File recoveryEntry = recoveryDir.openNextFile();
        while (recoveryEntry) {
            if (!recoveryEntry.isDirectory()) {
                String backup = String(recoveryEntry.name());
                if (!backup.startsWith("/")) backup = String(AppConfig::BOOKS_DIR) + "/" + backup;
                String lower = backup;
                lower.toLowerCase();
                if (lower.endsWith(".txt.bak")) backups.push_back(backup);
            }
            recoveryEntry.close();
            recoveryEntry = recoveryDir.openNextFile();
        }
    }
    recoveryDir.close();
    for (const String& backup : backups) {
        String original = backup.substring(0, backup.length() - 4);
        if (!_fs->exists(original)) _fs->rename(backup, original);
        else _fs->remove(backup);
    }

    File dir = _fs->open(AppConfig::BOOKS_DIR, FILE_READ);
    if (!dir || !dir.isDirectory()) return books;

    File entry = dir.openNextFile();
    while (entry) {
        if (!entry.isDirectory()) {
            String path = String(entry.name());
            if (!path.startsWith("/")) path = String(AppConfig::BOOKS_DIR) + "/" + path;
            if (hasTxtExtension(path)) {
                BookInfo info;
                info.path = path;
                int slash = path.lastIndexOf('/');
                String filename = slash >= 0 ? path.substring(slash + 1) : path;
                int dot = filename.lastIndexOf('.');
                info.title = dot > 0 ? filename.substring(0, dot) : filename;
                info.size = entry.size();
                books.push_back(info);
            }
        }
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();

    for (size_t i = 0; i < books.size(); ++i) {
        for (size_t j = i + 1; j < books.size(); ++j) {
            if (books[j].title < books[i].title) {
                BookInfo tmp = books[i];
                books[i] = books[j];
                books[j] = tmp;
            }
        }
    }
    return books;
}

bool BookStorage::exists(const String& path) {
    return _fs && _fs->exists(path);
}

bool BookStorage::removeBook(const String& path) {
    if (!_fs || !path.startsWith(String(AppConfig::BOOKS_DIR) + "/") ||
        path.indexOf("..") >= 0 || path.indexOf('\\') >= 0 ||
        !hasTxtExtension(path)) return false;
    return _fs->remove(path);
}

bool BookStorage::saveLastBook(const String& path, uint32_t page) {
    if (!prefs.isKey("lastBook") && path.isEmpty()) return false;
    prefs.putString("lastBook", path);
    prefs.putUInt("lastPage", page);
    return true;
}

String BookStorage::lastBook() const {
    return prefs.getString("lastBook", "");
}

uint32_t BookStorage::lastPage() const {
    return prefs.getUInt("lastPage", 0);
}

String BookStorage::safeBookPath(const String& incomingName) {
    String name = incomingName;
    name.replace('\\', '_');
    name.replace('/', '_');
    name.replace("..", "_");
    name.trim();
    if (name.isEmpty()) name = "book.txt";

    String clean;
    clean.reserve(name.length() + 1);
    for (size_t i = 0; i < name.length(); ++i) {
        uint8_t c = static_cast<uint8_t>(name[i]);
        if (c < 0x20 || c == 0x7F) continue;
        if (c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
            clean += '_';
        } else {
            clean += static_cast<char>(c); // Preserve UTF-8 bytes in Cyrillic filenames.
        }
    }
    if (!hasTxtExtension(clean)) clean += ".txt";
    if (clean.length() > 80) clean = clean.substring(0, 76) + ".txt";
    return String(AppConfig::BOOKS_DIR) + "/" + clean;
}
