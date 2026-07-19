#include <Arduino.h>
#include <Preferences.h>
#include "DEV_Config.h"
#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"
#include "EPD/EPD.h"
#include "Paint/Paint.h"
#include "WiFi/WiFi.h"
#include "Image/Image.h"

void setup() {
  Serial.begin(115200);  
  Serial.println("\n\n=== Welcome to Flex Box ===");

  // Initialize device pintout
  DEV_Module_Init();
  
  // Initialize Waveshare's EPD_2IN13G_V2 Driver
  EPD_Init();

  // Initialize device image
  Image_Init();
  clearPaintDrawAndDisplay(20, 60, "Welcome to Flex Box!");
  delay(2000);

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
  
  delay(2000);
  
  Serial.println(F("WiFi connected!"));
  Serial.println(WiFi.localIP());

  // --- WiFi End ---  

  FreeAndNullifyBlackImage();

  Serial.println("Going to sleep...");
  EPD_Sleep();
  Serial.println("Message drawn, display hibernating");
}

void loop() {
}
