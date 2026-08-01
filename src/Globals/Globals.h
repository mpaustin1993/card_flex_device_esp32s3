#pragma once

#include <Arduino.h>
#include <Preferences.h>

// BLE Globals
constexpr const char* SERVICE_UUID = "4fafc201-1fb5-459e-8fcc-c5c9c331914b";
constexpr const char* CARD_ID_CHAR_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26a8";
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