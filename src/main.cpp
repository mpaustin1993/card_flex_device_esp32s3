#include <Arduino.h>
#include "DEV_Config.h"
#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"
#include <WiFi/WiFi.h>
#include <Paint/Paint.h>
#include <Image/Image.h>

// Waveshare 2.13" e-Paper HAT (G) V2, 250x122, Red/Yellow/Black/White
// Board: Lonely Binary ESP32-S3 N16R8 2.54mm Expansion Board
//
// Using Waveshare's own ESP32 reference driver (raw controller registers +
// bit-banged software SPI + GUI_Paint) instead of GxEPD2. Confirmed via the
// physical panel that this is V2 hardware (Waveshare revised this panel
// once; V2's init sequence is much shorter than V1's - just reset, busy,
// resolution, and power-on, no PSR/PWRR/POFS/BTST_P/CDI/TCON commands).
// Pins are remapped in DEV_Config.h to this board's verified-safe wiring.

void setup() {
  Serial.begin(115200);  
  Serial.println("\n\n=== Welcome to Flex Box ===");

  // Initialize device pintout
  DEV_Module_Init();
  
  // Initialize Waveshare's EPD_2IN13G_V2 Driver
  EPD_2IN13G_V2_Init();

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
    EPD_2IN13G_V2_Display(BlackImage);    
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
  EPD_2IN13G_V2_Display(BlackImage);
  
  delay(2000);
  
  Serial.println(F("WiFi connected!"));
  Serial.println(WiFi.localIP());

  // --- WiFi End ---  

  FreeAndNullifyBlackImage();

  Serial.println("Going to sleep...");
  EPD_2IN13G_V2_Sleep();
  Serial.println("Message drawn, display hibernating");
}

void loop() {
}
