#pragma once

#include <Global/Global.h>

// Global variables
String currentCardId = "";
String currentGradingCompany = "";
String currentGrade = "";

volatile bool fetchRequested = false;
Preferences prefs;