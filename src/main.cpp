#include <Arduino.h>
#include "DEV_Config.h"
#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"
#include <WiFiSetup/WiFiSetup.h>

// Waveshare 2.13" e-Paper HAT (G) V2, 250x122, Red/Yellow/Black/White
// Board: Lonely Binary ESP32-S3 N16R8 2.54mm Expansion Board
//
// Using Waveshare's own ESP32 reference driver (raw controller registers +
// bit-banged software SPI + GUI_Paint) instead of GxEPD2. Confirmed via the
// physical panel that this is V2 hardware (Waveshare revised this panel
// once; V2's init sequence is much shorter than V1's - just reset, busy,
// resolution, and power-on, no PSR/PWRR/POFS/BTST_P/CDI/TCON commands).
// Pins are remapped in DEV_Config.h to this board's verified-safe wiring.

UBYTE *BlackImage = NULL;

void clearPaint() {
  Paint_Clear(EPD_2IN13G_V2_WHITE);
}

void draw(UWORD Xstart, UWORD Ystart, const char * drawString) {
  Paint_DrawString_EN(Xstart, Ystart, drawString, &Font16, EPD_2IN13G_V2_BLACK, EPD_2IN13G_V2_WHITE);
}

void clearPaintDrawAndDisplay(UWORD Xstart, UWORD Ystart, const char * drawString) {
  clearPaint();
  draw(Xstart, Ystart, drawString);
  EPD_2IN13G_V2_Display(BlackImage);
}

void setup() {
  Serial.begin(115200);  
  Serial.println("\n\n=== e-Paper (G) V2 Waveshare reference driver test ===");

  DEV_Module_Init();

  Serial.println("Calling EPD_2IN13G_V2_Init() - watch for the library's own "
    "'e-Paper busy' / 'e-Paper busy release' lines...");
  unsigned long t0 = millis();
  EPD_2IN13G_V2_Init();
  Serial.printf("\nEPD_2IN13G_V2_Init() returned after %lu ms. BUSY now reads %d\n",
    millis() - t0, digitalRead(EPD_BUSY_PIN));

  UWORD imageSize = ((EPD_2IN13G_V2_WIDTH % 4 == 0) ? (EPD_2IN13G_V2_WIDTH / 4) : (EPD_2IN13G_V2_WIDTH / 4 + 1)) * EPD_2IN13G_V2_HEIGHT;
  BlackImage = (UBYTE *)malloc(imageSize);
  if (BlackImage == NULL) {
    Serial.println("Failed to allocate image buffer!");
    return;
  }

  Paint_NewImage(BlackImage, EPD_2IN13G_V2_WIDTH, EPD_2IN13G_V2_HEIGHT, 90, EPD_2IN13G_V2_WHITE);
  Paint_SetScale(4);
  Paint_SelectImage(BlackImage);
  clearPaint();
  
  // Check if WiFi credentials are saved
  if(!hasSavedWifiCredentials()) {
    clearPaintDrawAndDisplay(20, 60, "Please refer to instructions to setup WiFi.");    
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
  
  delay(2000);
  
  Serial.println(F("WiFi connected!"));
  Serial.println(WiFi.localIP());

  Serial.println("Calling EPD_2IN13G_V2_Display() - this triggers the actual panel refresh...");
  t0 = millis();
  EPD_2IN13G_V2_Display(BlackImage);
  Serial.printf("\nEPD_2IN13G_V2_Display() returned after %lu ms. BUSY now reads %d\n",
    millis() - t0, digitalRead(EPD_BUSY_PIN));
    

  free(BlackImage);
  BlackImage = NULL;

  Serial.println("Going to sleep...");
  EPD_2IN13G_V2_Sleep();
  Serial.println("Message drawn, display hibernating");
}

void loop() {
}
