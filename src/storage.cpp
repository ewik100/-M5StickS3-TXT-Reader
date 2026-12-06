#include "storage.h"
#include "config.h"
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <algorithm>
#include <functional>
#include <esp_partition.h>
BookStorage Storage;
static Preferences prefs;

static bool hasTxtExtension(const String& value) {
 String lower = value; lower.toLowerCase(); return lower.endsWith(".txt");
}
static String cleanFileName(const String& incomingName) {
 String name = incomingName;
 name.replace('\\', '_'); name.replace('/', '_'); name.replace("..", "_"); name.trim();
 if (name.isEmpty()) name = "book.txt";
 String clean; clean.reserve(name.length() + 1);
 for (size_t i=0;i<name.length();++i) {
  uint8_t c=static_cast<uint8_t>(name[i]);
  if (c<0x20 || c==0x7F) continue;
  if (c==':' || c=='*' || c=='?' || c=='"' || c=='<' || c=='>' || c=='|') clean+='_';
  else clean+=static_cast<char>(c);
 }
 if (!hasTxtExtension(clean)) clean += ".txt";
 if (clean.length()>80) clean=clean.substring(0,76)+".txt";
 return clean;
}
static bool littleFsPartitionIsBlank() {
 const esp_partition_t* partition = esp_partition_find_first(
     ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
 if (!partition) return false;
 uint8_t header[64];
 if (esp_partition_read(partition, 0, header, sizeof(header)) != ESP_OK) return false;
 for (uint8_t value : header) if (value != 0xFF) return false;
 return true;
}

bool BookStorage::begin() {
 // Never format an established filesystem. A format is allowed only when
 // the actual SPIFFS partition header is entirely erased (all 0xFF).
 prefs.begin("txt-reader", false);
 bool flashMounted = LittleFS.begin(false);
 if (!flashMounted && littleFsPartitionIsBlank()) {
  Serial.println("Blank LittleFS partition detected; initializing it once");
  flashMounted = LittleFS.begin(true);
 }
 if (flashMounted) {
  _flashFS = &LittleFS;
  if (!_flashFS->exists(AppConfig::BOOKS_DIR)) _flashFS->mkdir(AppConfig::BOOKS_DIR);
 } else {
  _flashFS = nullptr;
  Serial.println("LittleFS mount failed; existing data was not formatted");
 }

 _sdFS = nullptr;
 _sdLastProbeMs = millis();
 // StickS3 Hat2 SPI bus: SCK=5, MISO=4, MOSI=6, CS=7.
 if (AppConfig::SD_CS_PIN>=0 && AppConfig::SD_SCK_PIN>=0 &&
     AppConfig::SD_MISO_PIN>=0 && AppConfig::SD_MOSI_PIN>=0) {
  SPI.begin(AppConfig::SD_SCK_PIN,AppConfig::SD_MISO_PIN,AppConfig::SD_MOSI_PIN,AppConfig::SD_CS_PIN);
  if (SD.begin(AppConfig::SD_CS_PIN,SPI,20000000)) {
   File root = SD.open("/", FILE_READ);
   const bool rootReady = root && root.isDirectory();
   if (root) root.close();
   if (rootReady) {
    _sdFS=&SD;
    if (!_sdFS->exists(AppConfig::BOOKS_DIR)) _sdFS->mkdir(AppConfig::BOOKS_DIR);
    Serial.println("External microSD mounted");
   } else {
    SD.end();
    Serial.println("External microSD could not be verified");
   }
  } else Serial.println("External microSD not found; continuing with internal Flash");
 }
 if (!_flashFS && !_sdFS) {
  Serial.println("No usable storage is available");
  return false;
 }
 return true;
}
fs::FS& BookStorage::fs() { return *(_flashFS ? _flashFS : _sdFS); }
fs::FS* BookStorage::fsForPath(const String& path) const { return path.startsWith("/sd/") ? _sdFS : _flashFS; }
String BookStorage::physicalPath(const String& path) const { return path.startsWith("/sd/") ? path.substring(3) : path; }
bool BookStorage::isUsingSD() const { return _sdFS!=nullptr; }
bool BookStorage::externalMounted() const { return _sdFS!=nullptr; }
bool BookStorage::flashAvailable() const { return _flashFS!=nullptr; }

bool BookStorage::pollExternalStorage() {
 const uint32_t now = millis();
 if (now - _sdLastProbeMs < 1800) return false;
 _sdLastProbeMs = now;

 if (_sdFS) {
  // Opening the root directory performs real filesystem I/O. This is more
  // useful for SPI hot-plug detection than cardType(), which is cached.
  File root = _sdFS->open("/", FILE_READ);
  const bool available = root && root.isDirectory();
  if (root) root.close();
  if (available) return false;

  _sdFS = nullptr;
  SD.end();
  Serial.println("External microSD removed or unavailable; internal Flash remains active");
  return true;
 }

 // The card may have been inserted while the reader was running. Reuse the
 // initialized SPI bus and mount it only after a successful root-directory test.
 if (!SD.begin(AppConfig::SD_CS_PIN, SPI, 20000000)) return false;
 File root = SD.open("/", FILE_READ);
 const bool available = root && root.isDirectory();
 if (root) root.close();
 if (!available) {
  SD.end();
  return false;
 }

 _sdFS = &SD;
 if (!_sdFS->exists(AppConfig::BOOKS_DIR)) _sdFS->mkdir(AppConfig::BOOKS_DIR);
 Serial.println("External microSD detected and mounted");
 return true;
}

size_t BookStorage::flashTotalBytes() const {
 return _flashFS ? LittleFS.totalBytes() : 0;
}
size_t BookStorage::flashUsedBytes() const {
 return _flashFS ? LittleFS.usedBytes() : 0;
}

String BookStorage::storageName() const {
 if (_flashFS && _sdFS) return "Flash + microSD";
 if (_sdFS) return "microSD (Flash unavailable)";
 if (_flashFS) return "Flash / LittleFS";
 return "Нет доступной памяти";
}

std::vector<BookInfo> BookStorage::listBooks() {
 std::vector<BookInfo> books;
 static constexpr size_t MAX_SCANNED_DIRECTORIES = 4096;
 static constexpr size_t MAX_BOOKS = 2048;

 auto scanFilesystem = [&](fs::FS* filesystem, const String& prefix) {
  if (!filesystem || books.size() >= MAX_BOOKS) return;

  // Use an explicit directory stack rather than recursion. This lets the
  // library find TXT files in deeply nested folders without risking stack
  // exhaustion on the ESP32.
  std::vector<String> pendingFolders;
  pendingFolders.reserve(64);
  pendingFolders.push_back("/");
  size_t scannedDirectories = 0;

  while (!pendingFolders.empty() &&
         scannedDirectories < MAX_SCANNED_DIRECTORIES &&
         books.size() < MAX_BOOKS) {
   String folder = pendingFolders.back();
   pendingFolders.pop_back();
   ++scannedDirectories;

   // Recover an interrupted atomic upload before listing this directory.
   std::vector<String> backups;
   File recovery = filesystem->open(folder, FILE_READ);
   if (!recovery || !recovery.isDirectory()) {
    recovery.close();
    continue;
   }
   File recoveryEntry = recovery.openNextFile();
   while (recoveryEntry) {
    if (!recoveryEntry.isDirectory()) {
     String p = String(recoveryEntry.name());
     if (!p.startsWith("/")) p = (folder == "/" ? "/" : folder + "/") + p;
     String lower = p;
     lower.toLowerCase();
     if (lower.endsWith(".txt.bak")) backups.push_back(p);
    }
    recoveryEntry.close();
    recoveryEntry = recovery.openNextFile();
   }
   recovery.close();

   for (const String& backup : backups) {
    String original = backup.substring(0, backup.length() - 4);
    if (!filesystem->exists(original)) filesystem->rename(backup, original);
    else filesystem->remove(backup);
   }

   File dir = filesystem->open(folder, FILE_READ);
   if (!dir || !dir.isDirectory()) {
    dir.close();
    continue;
   }

   File entry = dir.openNextFile();
   while (entry && books.size() < MAX_BOOKS) {
    String itemName = String(entry.name());
    String physical = itemName;
    if (!physical.startsWith("/"))
     physical = (folder == "/" ? "/" : folder + "/") + itemName;

    const bool isDirectory = entry.isDirectory();
    const size_t fileSize = entry.size();
    entry.close();

    if (isDirectory) {
     if (!itemName.startsWith(".") &&
         scannedDirectories + pendingFolders.size() < MAX_SCANNED_DIRECTORIES) {
      pendingFolders.push_back(physical);
     }
    } else if (hasTxtExtension(physical)) {
     String virtualPath = prefix + physical;
     const int slash = virtualPath.lastIndexOf('/');
     String filename = slash >= 0 ? virtualPath.substring(slash + 1) : virtualPath;
     const int dot = filename.lastIndexOf('.');
     BookInfo info;
     info.path = virtualPath;
     info.title = dot > 0 ? filename.substring(0, dot) : filename;
     info.size = fileSize;
     books.push_back(info);
    }

    entry = dir.openNextFile();
   }
   dir.close();
  }

  if (!pendingFolders.empty()) {
   Serial.println("TXT library scan reached its safe directory limit");
  }
 };

 // Both storage devices are scanned from their roots. Only .txt files are
 // added to the library; other files and folders are never shown as books.
 scanFilesystem(_flashFS, "");
 scanFilesystem(_sdFS, "/sd");

 std::sort(books.begin(), books.end(), [](const BookInfo& a, const BookInfo& b) {
  const int cmp = a.title.compareTo(b.title);
  return cmp == 0 ? a.path < b.path : cmp < 0;
 });
 return books;
}

bool BookStorage::exists(const String& path) {
 fs::FS* f=fsForPath(path); return f && f->exists(physicalPath(path));
}
bool BookStorage::removeBook(const String& path) {
 bool external=path.startsWith("/sd/");
 bool internal=path.startsWith("/") && !external;
 if((!internal&&!external)||path.indexOf("..")>=0||path.indexOf('\\')>=0||!hasTxtExtension(path)) return false;
 fs::FS* f=fsForPath(path); return f && f->remove(physicalPath(path));
}
bool BookStorage::saveLastBook(const String& path,uint32_t page) {
 if(!prefs.isKey("lastBook")&&path.isEmpty()) return false;
 prefs.putString("lastBook",path); prefs.putUInt("lastPage",page); return true;
}
String BookStorage::lastBook() const { return prefs.getString("lastBook",""); }
uint32_t BookStorage::lastPage() const { return prefs.getUInt("lastPage",0); }
String BookStorage::safeBookPath(const String& incomingName,bool external) {
 if (external && !_sdFS) return "";
 if (!external && !_flashFS) return "";
 return (external?"/sd":"")+String(AppConfig::BOOKS_DIR)+"/"+cleanFileName(incomingName);
}
