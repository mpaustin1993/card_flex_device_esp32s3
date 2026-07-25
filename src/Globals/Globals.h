#pragma once

#include <Arduino.h>
#include <Preferences.h>

// BLE Globals
constexpr const char* SERVICE_UUID;
constexpr const char* CARD_ID_CHAR_UUID;
extern bool isDeviceConnected;
extern String deviceNameStr;

// Card fetching Globals
extern String currentCardId;
extern String currentGradingCompany;
extern String currentGrade;

extern volatile bool isFetchRequested;
extern Preferences preferences;

// Global functions

void PrefsAndCardParams_Init();
bool isCurrentCardIdSet();