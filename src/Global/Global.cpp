#include <Global/Global.h>

// Global variables
String currentCardId = "";
String currentGradingCompany = "raw";
String currentGrade = "";

volatile bool fetchRequested = false;
Preferences prefs;

// Initialize Preferences (NVS) and load saved card payload if present
void PrefsAndCardParams_Init() {
  prefs.begin("flexbox", false);
  String savedCard = prefs.getString("cardid", "");
  if (savedCard.length() > 0) {
    currentCardId = savedCard;
    currentGradingCompany = prefs.getString("gradco", "");
    currentGrade = prefs.getString("grade", "");
    Serial.printf("Loaded saved: card=%s company=%s grade=%s\n",
      currentCardId.c_str(), currentGradingCompany.c_str(), currentGrade.c_str());
    fetchRequested = true; // fetch on boot
  }
}

bool isCardIdSet(){
  return currentCardId != "";
}

