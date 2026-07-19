#include <Arduino.h>
#include <Preferences.h>
#include "DEV_Config.h"
#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"
#include "Global/Global.h"
#include "EPD/EPD.h"
#include "Paint/Paint.h"
#include "WiFi/WiFi.h"
#include "Image/Image.h"
#include "API/Fetch.h"

void setup() {
  Serial.begin(115200);  
  Serial.println("\n\n=== Welcome to Flex Box ===");

  // Initialize Preferences (NVS) and load saved card payload if present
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
  
  // DEBUG: Hard-coded test for cardId (uncomment to test with a specific card without needing the app) ***
  currentCardId = "21485";
  fetchRequested = true;
  Serial.printf("Hard-coded test: fetching card ID: %s\n", currentCardId.c_str());

  // Initialize device pintout
  DEV_Module_Init();
  
  // Initialize Waveshare's EPD_2IN13G_V2 Driver
  EPD_Init();

  // Initialize device image
  Image_Init();
  clearPaintDrawAndDisplay(20, 60, "Welcome to Flex Box!");
  delay(1000);

  // --- WiFi Start ---

  // Uncomment to reset saved WiFi credentials (for testing)
  // resetWiFiSettings();
  WiFi.mode(WIFI_STA);  
  
  // Check if WiFi credentials are saved
  if(!hasSavedWiFiCredentials()) {
    clearPaint();
    draw(20, 30, "Please refer to");
    draw(20, 50, "instructions to");
    draw(20, 70, "setup WiFi.");
    EPD_Display(BlackImage);    
  } else {
    // Has saved credentials - show connecting message
    clearPaintDrawAndDisplay(20, 60, "Connecting to Wifi...");
  } 
  
  if(!connectToWiFi()) {
    clearPaintDrawAndDisplay(20, 60, "WiFi connection failed!");
    Serial.println("WiFi connection failed, halting.");
    return;
  }

  String network_name = WiFi.SSID() + ".";
  clearPaint();  
  draw(20, 45, "Connected to...");
  draw(20, 65, network_name.c_str());
  EPD_Display(BlackImage);
  
  delay(1000);
  
  Serial.println(F("WiFi connected!"));
  Serial.println(WiFi.localIP());

  // --- WiFi End ---
  
  // --- Fetch Begin ---

  fetchCardData(currentCardId, currentGradingCompany, currentGrade);

  // --- Fetch End ---

  FreeAndNullifyBlackImage();

  Serial.println("Going to sleep...");
  EPD_Sleep();
  Serial.println("Message drawn, display hibernating");
}

void loop() {

}
