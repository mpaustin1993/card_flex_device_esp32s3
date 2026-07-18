#pragma once

#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

extern WiFiManager wm;
extern const char* customCSS;

void resetWiFiSettings();
bool hasSavedWiFiCredentials();
bool connectToWiFi();