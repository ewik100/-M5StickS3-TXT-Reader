#include "storage.h"
#include "config.h"
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include <algorithm>
#include <functional>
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
bool BookStorage::begin() {
 if (!LittleFS.begin(false)) {
  Serial.println("LittleFS mount failed; trying format once...");
  if (!LittleFS.begin(true)) { Serial.println("LittleFS unavailable"); return false; }
 }
 _flashFS=&LittleFS; _sdFS=nullptr;
 // StickS3 Hat2 SPI bus: SCK=5, MISO=4, MOSI=6, CS=7.
 if (AppConfig::SD_CS_PIN>=0 && AppConfig::SD_SCK_PIN>=0 &&
     AppConfig::SD_MISO_PIN>=0 && AppConfig::SD_MOSI_PIN>=0) {
  SPI.begin(AppConfig::SD_SCK_PIN,AppConfig::SD_MISO_PIN,AppConfig::SD_MOSI_PIN,AppConfig::SD_CS_PIN);
  if (SD.begin(AppConfig::SD_CS_PIN,SPI,20000000)) { _sdFS=&SD; Serial.println("External microSD mounted"); }
  else Serial.println("External microSD not found; internal flash remains available");
 }
 if (!_flashFS->exists(AppConfig::BOOKS_DIR)) _flashFS->mkdir(AppConfig::BOOKS_DIR);
 if (_sdFS && !_sdFS->exists(AppConfig::BOOKS_DIR)) _sdFS->mkdir(AppConfig::BOOKS_DIR);
 prefs.begin("txt-reader",false);
 return true;
}
fs::FS& BookStorage::fs() { return *_flashFS; }
fs::FS* BookStorage::fsForPath(const String& path) const { return path.startsWith("/sd/") ? _sdFS : _flashFS; }
String BookStorage::physicalPath(const String& path) const { return path.startsWith("/sd/") ? path.substring(3) : path; }
bool BookStorage::isUsingSD() const { return _sdFS!=nullptr; }
bool BookStorage::externalMounted() const { return _sdFS!=nullptr; }
String BookStorage::storageName() const { return _sdFS ? "Flash + microSD" : "Flash / LittleFS"; }

std::vector<BookInfo> BookStorage::listBooks() {
 std::vector<BookInfo> books;
 auto scan=[&](fs::FS* filesystem,const String& prefix) {
  if (!filesystem) return;
  const String root=AppConfig::BOOKS_DIR;
  std::vector<String> backups;
  File recovery=filesystem->open(root,FILE_READ);
  if (recovery && recovery.isDirectory()) {
   File item=recovery.openNextFile();
   while(item) {
    if(!item.isDirectory()) {
     String p=String(item.name()); if(!p.startsWith("/")) p=root+"/"+p;
     String low=p; low.toLowerCase(); if(low.endsWith(".txt.bak")) backups.push_back(p);
    }
    item.close(); item=recovery.openNextFile();
   }
  }
  recovery.close();
  for(const String& backup:backups) {
   String original=backup.substring(0,backup.length()-4);
   if(!filesystem->exists(original)) filesystem->rename(backup,original);
   else filesystem->remove(backup);
  }
  File dir=filesystem->open(root,FILE_READ);
  if(!dir || !dir.isDirectory()) { dir.close(); return; }
  File entry=dir.openNextFile();
  while(entry) {
   if(!entry.isDirectory()) {
    String p=String(entry.name()); if(!p.startsWith("/")) p=root+"/"+p;
    if(hasTxtExtension(p)) {
     String virtualPath=prefix+p; int slash=virtualPath.lastIndexOf('/');
     String filename=slash>=0?virtualPath.substring(slash+1):virtualPath;
     int dot=filename.lastIndexOf('.');
     BookInfo info; info.path=virtualPath; info.title=dot>0?filename.substring(0,dot):filename;
     info.size=entry.size(); books.push_back(info);
    }
   }
   entry.close(); entry=dir.openNextFile();
  }
  dir.close();
 };
 scan(_flashFS,""); scan(_sdFS,"/sd");
 // Discover TXT files in the root and user folders of both filesystems.
 // /books is already scanned above and is skipped here to avoid duplicates.
 auto scanOtherFolders = [&](fs::FS* filesystem,const String& prefix) {
  if (!filesystem) return;
  std::function<void(const String&,uint8_t)> walk = [&](const String& folder,uint8_t depth) {
   if (depth>4) return;
   File dir=filesystem->open(folder,FILE_READ);
   if (!dir || !dir.isDirectory()) { dir.close(); return; }
   File entry=dir.openNextFile();
   while(entry) {
    String itemName=String(entry.name());
    String physical=itemName;
    if(!physical.startsWith("/")) physical=(folder=="/" ? "/" : folder+"/")+itemName;
    bool isDir=entry.isDirectory();
    size_t fileSize=entry.size();
    entry.close();
    if(isDir) {
     if(physical != String(AppConfig::BOOKS_DIR) && !itemName.startsWith("."))
      walk(physical,depth+1);
    } else if(hasTxtExtension(physical)) {
     String virtualPath=prefix+physical;
     int slash=virtualPath.lastIndexOf('/');
     String filename=slash>=0?virtualPath.substring(slash+1):virtualPath;
     int dot=filename.lastIndexOf('.');
     BookInfo info; info.path=virtualPath;
     info.title=dot>0?filename.substring(0,dot):filename;
     info.size=fileSize; books.push_back(info);
    }
    entry=dir.openNextFile();
   }
   dir.close();
  };
  walk("/",0);
 };
 scanOtherFolders(_flashFS,"");
 scanOtherFolders(_sdFS,"/sd");
 std::sort(books.begin(),books.end(),[](const BookInfo&a,const BookInfo&b){
  int cmp=a.title.compareTo(b.title); return cmp==0?a.path<b.path:cmp<0;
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
 if(external&&!_sdFS) return "";
 return (external?"/sd":"")+String(AppConfig::BOOKS_DIR)+"/"+cleanFileName(incomingName);
}
