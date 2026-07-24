#pragma once

#include <Arduino.h>
#include <Preferences.h>

// Global variables
extern String currentCardId;
extern String currentGradingCompany;
extern String currentGrade;

extern volatile bool fetchRequested;
extern Preferences prefs;

void PrefsAndCardParams_Init();
bool isCardIdSet();