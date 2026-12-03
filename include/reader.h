#pragma once

#include <Arduino.h>
#include <vector>
#include "storage.h"

class TxtReader {
public:
    bool open(const String& path);
    bool hasBook() const;
    void nextPage();
    void previousPage();
    void setPage(uint32_t page);
    uint32_t pageIndex() const;
    uint32_t pageCount() const;
    uint8_t progressPercent() const;
    String title() const;
    String currentPageText() const;
    String currentPath() const;
    void close();

private:
    void paginate(const String& text);
    String _path;
    String _title;
    std::vector<String> _pages;
    uint32_t _page = 0;
};

extern TxtReader Reader;
