#include <Globals/Globals.h>

// BLE Global Constants
bool isDeviceConnected = false;
String deviceNameStr = "";

// Card fetching Globals
String currentCardId = "";
String currentGradingCompany = "raw";
String currentGrade = "";

volatile bool isFetchRequested = false;
Preferences preferences;

// Global functions

// Initialize Preferences (NVS) and load saved card payload if present
void PrefsAndCardParams_Init() {
  preferences.begin("flexbox", false);
  String savedCard = preferences.getString("cardid", "");
  if (savedCard.length() > 0) {
    currentCardId = savedCard;
    currentGradingCompany = preferences.getString("gradco", "");
    currentGrade = preferences.getString("grade", "");
    Serial.printf("Loaded saved: card=%s company=%s grade=%s\n",
      currentCardId.c_str(), currentGradingCompany.c_str(), currentGrade.c_str());
    isFetchRequested = true; // fetch on boot
  }
}

bool isCurrentCardIdSet(){
  return currentCardId != "";
}

