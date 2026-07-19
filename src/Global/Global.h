#pragma once

#include <Arduino.h>
#include <Preferences.h>

// Global variables
String currentCardId;
String currentGradingCompany;
String currentGrade;

volatile bool fetchRequested = false;
Preferences prefs;