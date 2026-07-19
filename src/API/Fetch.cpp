#include <ArduinoJson.h>
#include "API/Config.h"
#include "API/Fetch.h"
#include "Paint/Paint.h"
#include "WiFi/WiFi.h"

void fetchCardData(String cardId, String gradingCompany, String grade) {

  clearPaintDrawAndDisplay(20, 50, "Fetching card data...");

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

      // Card name (row 1)
      const char* nameText = name ? name : "";
      clearPaint();      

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