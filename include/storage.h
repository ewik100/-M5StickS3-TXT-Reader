#pragma once
#include <Arduino.h>
#include <FS.h>
#include <vector>
struct BookInfo { String path; String title; size_t size = 0; };
class BookStorage {
public:
 bool begin();
 fs::FS& fs();
 fs::FS* fsForPath(const String& virtualPath) const;
 String physicalPath(const String& virtualPath) const;
 bool isUsingSD() const;
 bool externalMounted() const;
 bool flashAvailable() const;
 bool pollExternalStorage(); // true when the card is inserted or removed
 size_t flashTotalBytes() const;
 size_t flashUsedBytes() const;
 String storageName() const;
 std::vector<BookInfo> listBooks();
 bool exists(const String& path);
 bool removeBook(const String& path);
 bool saveLastBook(const String& path, uint32_t page);
 String lastBook() const;
 uint32_t lastPage() const;
 String safeBookPath(const String& incomingName, bool external = false);
private:
 fs::FS* _flashFS = nullptr;
 fs::FS* _sdFS = nullptr;
 uint32_t _sdLastProbeMs = 0;
};
extern BookStorage Storage;
