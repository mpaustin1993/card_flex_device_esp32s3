#pragma once

#include <Arduino.h>
#include <Preferences.h>

// BLE UUIDs
extern String SERVICE_UUID;
extern String CARD_ID_CHAR_UUID;

// Global variables
extern String currentCardId;
extern String currentGradingCompany;
extern String currentGrade;

extern volatile bool isFetchRequested;
extern Preferences preferences;

void PrefsAndCardParams_Init();
bool isCardIdSet();