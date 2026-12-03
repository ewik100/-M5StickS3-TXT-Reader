#pragma once

#include <Arduino.h>

void drawLibraryScreen();
void drawReaderScreen();
void drawSplashScreen();
void showNotice(const String& title, const String& message, uint16_t accent = 0x5F5B);
void refreshBookList();
void moveBookSelection(int delta);
void openSelectedBook();
void returnToLibrary();
bool isReaderScreen();
