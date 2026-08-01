#include <Arduino.h>
#include <Preferences.h>
#include "DEV_Config.h"
#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"
#include "Globals/Globals.h"
#include "EPD/EPD.h"
#include "Paint/Paint.h"
#include "Image/Image.h"
#include "WiFi/WiFi.h"
#include "BLE/BLE.h"
#include "HTTP/Client.h"
#include "HTTP/Response.h"
#include "HTTP/Test.h"

void setup() {
  Serial.begin(115200);  
  Serial.println("\n\n=== Welcome to Flex Box ===");

  // Initialize preferences and card params
  PrefsAndCardParams_Init();
  
  // Manually sets card params - uncomment for testing
  setCardParamsForTesting();

  // Initialize device pintout
  DEV_Module_Init();
  
  // Initialize Waveshare's EPD_2IN13G_V2 Driver
  EPD_Init();

  // Initialize device image
  Image_Init();

  clearPaint();
  drawBlackText(20, 42, "Welcome to");
  drawBlackText(20, 68, "Flex Box!");    
  EPD_Display(BlackImage);
  delay(1000);

  // --- WiFi Start ---

  // Uncomment to reset saved WiFi credentials (for testing)
  // resetWiFiSettings();
  WiFi.mode(WIFI_STA);  
  
  // Check if WiFi credentials are saved
  if(!hasSavedWiFiCredentials()) {
    clearPaint();
    drawBlackText(20, 26, "Please refer to");
    drawBlackText(20, 52, "instructions to");
    drawBlackText(20, 78, "setup WiFi.");
    EPD_Display(BlackImage);    
  } else {
    // Has saved credentials - show connecting message
    clearPaint();
    drawBlackText(20, 42, "Connecting to");
    drawBlackText(20, 68, "WiFi...");    
    EPD_Display(BlackImage);
  } 
  
  if(!connectToWiFi()) {
    clearPaint();
    drawBlackText(20, 42, "WiFi connection");
    drawBlackText(20, 68, "failed!");    
    EPD_Display(BlackImage);
    Serial.println("WiFi connection failed, halting.");
    return;
  }

  String network_name = WiFi.SSID() + ".";
  clearPaint();  
  drawBlackText(20, 42, "Connected to");
  drawBlackText(20, 68, network_name.c_str());
  EPD_Display(BlackImage);
  
  delay(1000);
  
  Serial.println(F("WiFi connected!"));
  Serial.println(WiFi.localIP());

  // --- WiFi End ---

  // --- BLE Begin ---

  // Initialize BLE with unique device name
  Serial.println("Starting BLE...");
  uint64_t chipid = ESP.getEfuseMac();
  String deviceName = "Flex Box " + String((uint16_t)(chipid >> 32), HEX);
  deviceName.toUpperCase();
  
  deviceNameStr = deviceName;
  Serial.printf("BLE Name: %s\n", deviceName.c_str());
  createAndStartBLEServer();
  Serial.println("BLE advertising started");

  // --- BLE End ---
  
  // --- HTTP Begin ---

  // The boot fetch is handled right here, so clear the flag before loop() sees it
  isFetchRequested = false;

  if(isCurrentCardIdSet()){
    String requestUrl = createRequestUrl(currentCardId, currentGradingCompany, currentGrade);
    HTTPResponse httpResponse = createHttpClientMakeRequestAndReturnResponse(requestUrl);
    if(handleHttpResponseCode(httpResponse.code)){
      parseHttpResponsePayloadAndDraw(httpResponse.payload, currentGradingCompany, currentGrade);
    };
  }
  else {
    drawBlackText(20, 42, "No card selected.");
    drawBlackText(20, 68, "Please select a card.");
  }

  // --- HTTP End ---

  // Keep the image buffer allocated - loop() redraws into it on every BLE fetch
  Serial.println("Going to sleep...");
  EPD_Sleep();
  Serial.println("Message drawn, display hibernating");
}

void loop() {
  // Process any deferred fetch requests (triggered by BLE write callback)
  if (isFetchRequested) {
    isFetchRequested = false;
    if (isCurrentCardIdSet()) {
      String requestUrl = createRequestUrl(currentCardId, currentGradingCompany, currentGrade);
      HTTPResponse httpResponse = createHttpClientMakeRequestAndReturnResponse(requestUrl);
      // Wake the panel back up - setup() put it to sleep after the boot draw
      EPD_Init();
      if(handleHttpResponseCode(httpResponse.code)){
        parseHttpResponsePayloadAndDraw(httpResponse.payload, currentGradingCompany, currentGrade);
      };
      EPD_Sleep();
    }
  }
  delay(10);
}
