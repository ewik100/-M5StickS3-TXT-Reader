#pragma once

#include <Arduino.h>

void startWiFiAndWeb();
void handleWebServer();
bool takePendingBook(String& path);
uint8_t connectedClients();
bool toggleWiFi();
bool wifiIsEnabled();
