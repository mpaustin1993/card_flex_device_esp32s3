#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// BLE UUIDs
#define SERVICE_UUID           "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CARD_ID_CHAR_UUID      "beb5483e-36e1-4688-b7f5-ea07361b26a8"
// CARD_DATA_CHAR_UUID removed — device is receive-only now

// API / Proxy Configuration
// Use your Google Run proxy endpoint (returns compact card JSON)
const char* API_BASE = "https://card-flex-proxy-459352817410.europe-west1.run.app/cards/";
// Embed your proxy bearer token here (replace the placeholder)
const char* PROXY_BEARER = "card-flex-proxy-key";

// Global variables
String currentCardId = "";
String currentGradingCompany = "";
String currentGrade = "";
bool deviceConnected = false;
volatile bool fetchRequested = false;
Preferences prefs;
// forward declaration so callbacks can call it before it's defined
void fetchCardData(String cardId, String gradingCompany, String grade);
String deviceNameStr = "";

// OLED display settings (SPI)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// SPI pins for OLED (HSPI - safe pins for LILYGO T7_S3)
#define OLED_CS    15
#define OLED_DC    16
#define OLED_RST   17
#define OLED_SCK   14
#define OLED_MOSI  13

U8G2_SSD1306_128X64_NONAME_F_4W_HW_SPI u8g2(U8G2_R0, OLED_CS, OLED_DC, OLED_RST);

// BLE Server Callbacks
class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
    Serial.println("BLE Client Connected");
  }

  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    Serial.println("BLE Client Disconnected");
    BLEDevice::startAdvertising();
  }
};

// BLE Characteristic Callbacks - Receive card payload from app: <card_id>|<grading_company>|<grade>
class CardIdCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String value = pCharacteristic->getValue().c_str();
    if (value.length() > 0) {
      int sep1 = value.indexOf('|');
      int sep2 = (sep1 >= 0) ? value.indexOf('|', sep1 + 1) : -1;
      if (sep1 < 0 || sep2 < 0) {
        Serial.println("BLE write: invalid format, expected <card_id>|<grading_company>|<grade>");
        return;
      }
      currentCardId = value.substring(0, sep1);
      currentGradingCompany = value.substring(sep1 + 1, sep2);
      currentGrade = value.substring(sep2 + 1);
      prefs.putString("cardid", currentCardId);
      prefs.putString("gradco", currentGradingCompany);
      prefs.putString("grade", currentGrade);
      Serial.printf("Received: card=%s company=%s grade=%s\n",
        currentCardId.c_str(), currentGradingCompany.c_str(), currentGrade.c_str());
      fetchRequested = true; // defer actual fetch to main loop to avoid BLE callback deadlock
    }
  }
};

// Create and start BLE server/characteristics
void createBLE() {
  Serial.println(F("Init BLE: creating server and advertising"));
  BLEDevice::init(deviceNameStr.c_str());

  // Keep BLE objects as local references; no need for global pointers
  BLEServer* pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService = pServer->createService(SERVICE_UUID);

  // Card ID Characteristic (Write) - app sends card ID to device
  BLECharacteristic* pCardIdCharacteristic = pService->createCharacteristic(
    CARD_ID_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  pCardIdCharacteristic->setCallbacks(new CardIdCallbacks());

  pService->start();

  BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
  BLEAdvertisementData advData;
  BLEAdvertisementData scanResp;
  pAdvertising->addServiceUUID(BLEUUID(SERVICE_UUID));
  std::string mfr = "FlexBox;fw=v0.1";
  advData.setManufacturerData(mfr);
  scanResp.setName(deviceNameStr.c_str());
  pAdvertising->setAdvertisementData(advData);
  pAdvertising->setScanResponseData(scanResp);
  pAdvertising->start();
}

// Helper function to draw pixel-art pokeballs in the four corners
void drawCornerPokeballs() {
  auto drawPixelPokeball = [](int16_t cx, int16_t cy) {
    // Outer circle outline (pixelated)
    u8g2.drawPixel(cx - 1, cy - 3);
    u8g2.drawPixel(cx, cy - 3);
    u8g2.drawPixel(cx + 1, cy - 3);
    
    u8g2.drawPixel(cx - 2, cy - 2);
    u8g2.drawPixel(cx + 2, cy - 2);
    
    u8g2.drawPixel(cx - 3, cy - 1);
    u8g2.drawPixel(cx + 3, cy - 1);
    u8g2.drawPixel(cx - 3, cy);
    u8g2.drawPixel(cx + 3, cy);
    u8g2.drawPixel(cx - 3, cy + 1);
    u8g2.drawPixel(cx + 3, cy + 1);
    
    u8g2.drawPixel(cx - 2, cy + 2);
    u8g2.drawPixel(cx + 2, cy + 2);
    
    u8g2.drawPixel(cx - 1, cy + 3);
    u8g2.drawPixel(cx, cy + 3);
    u8g2.drawPixel(cx + 1, cy + 3);
    
    // Middle horizontal line (black band)
    u8g2.drawHLine(cx - 2, cy, 5);
    
    // Center button (small filled square/circle)
    u8g2.drawBox(cx - 1, cy - 1, 2, 2);
  };
  
  // Draw pokeballs in the four corners
  drawPixelPokeball(6, 6);                          // Top-left
  drawPixelPokeball(SCREEN_WIDTH - 6, 6);          // Top-right
  drawPixelPokeball(6, SCREEN_HEIGHT - 6);         // Bottom-left
  drawPixelPokeball(SCREEN_WIDTH - 6, SCREEN_HEIGHT - 6); // Bottom-right
}

void fetchCardData(String cardId, String gradingCompany, String grade) {

  u8g2.clearBuffer();
  drawCornerPokeballs();
  u8g2.setFont(u8g2_font_spleen8x16_mr);
  const char* msg1 = "Fetching";
  const char* msg2 = "Card Data...";
  int16_t x1 = (SCREEN_WIDTH - u8g2.getStrWidth(msg1)) / 2;
  int16_t x2 = (SCREEN_WIDTH - u8g2.getStrWidth(msg2)) / 2;
  u8g2.drawStr(x1, 24, msg1);
  u8g2.drawStr(x2, 40, msg2);
  u8g2.sendBuffer();

  String apiUrl = String(API_BASE) + cardId + "?grading_company=" + gradingCompany;
  if (!gradingCompany.equalsIgnoreCase("raw")) {
    apiUrl += "&grade=" + grade;
  }

  WiFiClientSecure client;
  client.setInsecure(); // skip cert verification for now

  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, apiUrl)) {
    Serial.println("http.begin failed");
  }
  // Add Authorization header for proxy
  char authHeader[192];
  snprintf(authHeader, sizeof(authHeader), "Bearer %s", PROXY_BEARER);
  http.addHeader("Authorization", authHeader);

  // Debug: print outgoing request details
  Serial.println(F("--- HTTP Request Debug ---"));
  Serial.printf("Method: GET\nURL: %s\n", apiUrl.c_str());
  Serial.printf("Header: Authorization: %s\n", authHeader);
  Serial.println(F("TLS: insecure (no cert verification)"));
  Serial.println(F("--- End HTTP Request Debug ---"));

  int httpCode = http.GET();
  Serial.printf("HTTP Code: %d\n", httpCode);
  
  if (httpCode == 200) {
    // Read full response (debug) and print it, then parse
    String payload = http.getString();
    Serial.println(F("--- HTTP Response Start ---"));
    Serial.println(payload);
    Serial.println(F("--- HTTP Response End ---"));

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);

    if (!error) {
      const char* name = doc["name"];
      const char* episode = doc["episode"];
      const char* priceStr = doc["price"];

      Serial.println(F("\n=== Card Info ==="));
      Serial.println(name ? name : "");
      Serial.println(episode ? episode : "");
      Serial.println(priceStr ? priceStr : "");

      // Device is display-only; no BLE notify/send back to app

      u8g2.clearBuffer();
      drawCornerPokeballs();
      
      const int16_t maxWidth = SCREEN_WIDTH - 16; // Leave margin for pokeballs

      // Card name (row 1)
      const char* nameText = name ? name : "";
      u8g2.setFont(u8g2_font_6x10_mr);
      int16_t nameX = (SCREEN_WIDTH - u8g2.getStrWidth(nameText)) / 2;
      u8g2.drawStr(nameX, 14, nameText);

      // Episode (row 2) with adaptive font sizing
      const char* episodeText = episode ? episode : "";
      u8g2.setFont(u8g2_font_5x7_mr);
      int16_t episodeWidth = u8g2.getStrWidth(episodeText);
      if (episodeWidth > maxWidth) {
        u8g2.setFont(u8g2_font_4x6_mr);
        episodeWidth = u8g2.getStrWidth(episodeText);
      }
      int16_t episodeX = (SCREEN_WIDTH - episodeWidth) / 2;
      u8g2.drawStr(episodeX, 24, episodeText);

      // Grading info (row 3) e.g. "PSA 10" or "Raw" for ungraded cards
      char gradeText[32];
      if (gradingCompany.equalsIgnoreCase("raw")) {
        snprintf(gradeText, sizeof(gradeText), "Raw");
      } else {
        String gradingCompanyUpper = gradingCompany;
        gradingCompanyUpper.toUpperCase();
        snprintf(gradeText, sizeof(gradeText), "%s %s", gradingCompanyUpper.c_str(), grade.c_str());
      }
      u8g2.setFont(u8g2_font_6x10_mr);
      int16_t gradeWidth = u8g2.getStrWidth(gradeText);
      if (gradeWidth > maxWidth) {
        u8g2.setFont(u8g2_font_5x7_mr);
        gradeWidth = u8g2.getStrWidth(gradeText);
      }
      int16_t gradeX = (SCREEN_WIDTH - gradeWidth) / 2;
      u8g2.drawStr(gradeX, 37, gradeText);

      // Draw horizontal separator line
      u8g2.drawLine(8, 43, SCREEN_WIDTH - 8, 43);

      // Price section (row 4)
      const char* priceText = priceStr ? priceStr : "0.00";
      char priceWithDollar[32];
      if (priceText[0] == '$') {
        snprintf(priceWithDollar, sizeof(priceWithDollar), "%s", priceText);
      } else {
        snprintf(priceWithDollar, sizeof(priceWithDollar), "$%s", priceText);
      }
      u8g2.setFont(u8g2_font_spleen8x16_mr);
      int16_t priceWidth = u8g2.getStrWidth(priceWithDollar);
      int16_t priceX = (SCREEN_WIDTH - priceWidth) / 2;
      u8g2.drawStr(priceX, 56, priceWithDollar);
      
      u8g2.sendBuffer();
    } else {
      Serial.printf("JSON Error: %s\n", error.c_str());
      u8g2.clearBuffer();
      drawCornerPokeballs();
      u8g2.setFont(u8g2_font_spleen8x16_mr);
      const char* msg = "Parse error";
      int16_t x = (SCREEN_WIDTH - u8g2.getStrWidth(msg)) / 2;
      u8g2.drawStr(x, 32, msg);
      u8g2.sendBuffer();
    }
  } else {
    Serial.printf("HTTP Error: %d\n", httpCode);
    u8g2.clearBuffer();
    drawCornerPokeballs();
    u8g2.setFont(u8g2_font_spleen8x16_mr);
    char errMsg[32];
    snprintf(errMsg, sizeof(errMsg), "HTTP Err: %d", httpCode);
    int16_t x = (SCREEN_WIDTH - u8g2.getStrWidth(errMsg)) / 2;
    u8g2.drawStr(x, 32, errMsg);
    u8g2.sendBuffer();
  }
  http.end(); 
}

void setup() {
  Serial.begin(9600);
  delay(2000);
  Serial.println(F("\n\n=== OLED Diagnostic Test ==="));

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
  // currentCardId = "21485";
  // fetchRequested = true;
  // Serial.printf("Hard-coded test: fetching card ID: %s\n", currentCardId.c_str());

  // Initialize SPI bus for OLED (HSPI: SCK=14, MOSI=13, CS=15)
  SPI.begin(OLED_SCK, -1, OLED_MOSI, OLED_CS);
  Serial.printf("SPI initialized on SCK=%d MOSI=%d CS=%d\n", OLED_SCK, OLED_MOSI, OLED_CS);

  // Try to initialize OLED (SPI)
  Serial.println(F("\nInitializing OLED (SPI)..."));
  u8g2.begin();
  u8g2.setBusClock(4000000);
  Serial.println(F("SUCCESS: OLED initialized (SPI)"));
  
  // WiFiManager - auto creates AP if no saved credentials
  WiFiManager wm;
  
  // Check if WiFi credentials are saved
  if(!wm.getWiFiIsSaved()) {
    // No saved credentials - will enter AP mode, show instructions
    u8g2.clearBuffer();
    drawCornerPokeballs();
    u8g2.setFont(u8g2_font_spleen8x16_mr);
    const char* initMsg1 = "Please refer to";
    const char* initMsg2 = "instructions to";
    const char* initMsg3 = "setup WiFi";
    int16_t initX1 = (SCREEN_WIDTH - u8g2.getStrWidth(initMsg1)) / 2;
    int16_t initX2 = (SCREEN_WIDTH - u8g2.getStrWidth(initMsg2)) / 2;
    int16_t initX3 = (SCREEN_WIDTH - u8g2.getStrWidth(initMsg3)) / 2;
    u8g2.drawStr(initX1, 16, initMsg1);
    u8g2.drawStr(initX2, 32, initMsg2);
    u8g2.drawStr(initX3, 48, initMsg3);
    u8g2.sendBuffer();
  } else {
    // Has saved credentials - show connecting message
    u8g2.clearBuffer();
    drawCornerPokeballs();
    u8g2.setFont(u8g2_font_spleen8x16_mr);
    const char* msg1 = "Connecting to";
    const char* msg2 = "WiFi...";
    int16_t x1 = (SCREEN_WIDTH - u8g2.getStrWidth(msg1)) / 2;
    int16_t x2 = (SCREEN_WIDTH - u8g2.getStrWidth(msg2)) / 2;
    u8g2.drawStr(x1, 24, msg1);
    u8g2.drawStr(x2, 40, msg2);
    u8g2.sendBuffer();
  }
  
  // Pokemon-themed colors for captive portal
  const char* customCSS = "<style>"
    "h1{background:#FFDE00;color:#000;padding:15px;margin:-8px -8px 20px -8px;}"
    "button{background:#FFDE00;color:#000;border:none;}"
    "button:hover{background:#FFC700;}"
    "</style>";
  
  wm.setCustomHeadElement(customCSS);
  
  // Uncomment to reset saved WiFi credentials (for testing)
  // wm.resetSettings();
  
  // Try to connect to saved WiFi, or start AP for configuration (no password)
  bool res = wm.autoConnect("Flex Box");
  
  if(!res) {
    Serial.println(F("Failed to connect"));
    u8g2.clearBuffer();
    drawCornerPokeballs();
    u8g2.setFont(u8g2_font_spleen8x16_mr);
    const char* msg = "WiFi Failed!";
    int16_t x = (SCREEN_WIDTH - u8g2.getStrWidth(msg)) / 2;
    u8g2.drawStr(x, 32, msg);
    u8g2.sendBuffer();
    for(;;);
  } 
  
  Serial.println(F("WiFi connected!"));
  Serial.println(WiFi.localIP());
  
  u8g2.clearBuffer();
  drawCornerPokeballs();
  u8g2.setFont(u8g2_font_spleen8x16_mr);
  const char* wifiMsg = "Connected to:";
  int16_t wifiX1 = (SCREEN_WIDTH - u8g2.getStrWidth(wifiMsg)) / 2;
  u8g2.drawStr(wifiX1, 24, wifiMsg);
  
  String ssid = WiFi.SSID();
  int16_t wifiX2 = (SCREEN_WIDTH - u8g2.getStrWidth(ssid.c_str())) / 2;
  u8g2.drawStr(wifiX2, 40, ssid.c_str());
  u8g2.sendBuffer();
  
  delay(2000);
  
  // Initialize BLE with unique device name
  Serial.println("Starting BLE...");
  uint64_t chipid = ESP.getEfuseMac();
  String deviceName = "Flex Box " + String((uint16_t)(chipid >> 32), HEX);
  deviceName.toUpperCase();
  
  deviceNameStr = deviceName;
  Serial.printf("BLE Name: %s\n", deviceName.c_str());
  createBLE();
  Serial.println("BLE advertising started");
  u8g2.clearBuffer();
  drawCornerPokeballs();
  u8g2.setFont(u8g2_font_spleen8x16_mr);
  const char* bleMsg1 = "Bluetooth Ready!";
  const char* bleMsg2 = "Connect app to";
  const char* bleMsg3 = "select a card";
  int16_t bleX1 = (SCREEN_WIDTH - u8g2.getStrWidth(bleMsg1)) / 2;
  int16_t bleX2 = (SCREEN_WIDTH - u8g2.getStrWidth(bleMsg2)) / 2;
  int16_t bleX3 = (SCREEN_WIDTH - u8g2.getStrWidth(bleMsg3)) / 2;
  u8g2.drawStr(bleX1, 16, bleMsg1);
  u8g2.drawStr(bleX2, 32, bleMsg2);
  u8g2.drawStr(bleX3, 48, bleMsg3);
  u8g2.sendBuffer();
}

void loop() {
  // Process any deferred fetch requests (triggered by BLE write callback)
  if (fetchRequested) {
    fetchRequested = false;
    if (currentCardId.length() > 0) {
      fetchCardData(currentCardId, currentGradingCompany, currentGrade);
    }
  }
  delay(10);
}