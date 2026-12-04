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
 String storageName() const;
 std::vector<BookInfo> listBooks();
 bool exists(const String& path);
 bool removeBook(const String& path);
 bool saveLastBook(const String& path, uint32_t page);
 String lastBook() const;
 uint32_t lastPage() const;
 static String safeBookPath(const String& incomingName, bool external = false);
private:
 fs::FS* _flashFS = nullptr;
 fs::FS* _sdFS = nullptr;
};
extern BookStorage Storage;
