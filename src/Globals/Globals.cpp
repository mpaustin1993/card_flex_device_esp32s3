#include <Globals/Globals.h>

// BLE Global Constants
constexpr const char* SERVICE_UUID = "4fafc201-1fb5-459e-8fcc-c5c9c331914b";
constexpr const char* CARD_ID_CHAR_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26a8";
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

