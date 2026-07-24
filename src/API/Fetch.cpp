#include <ArduinoJson.h>
#include "API/Config.h"
#include "API/Fetch.h"
#include "EPD/EPD.h"
#include "Paint/Paint.h"
#include "WiFi/WiFi.h"

void fetchCardData(String cardId, String gradingCompany, String grade) {

  clearPaintDrawAndDisplay(20, 50, "Fetching card data...");  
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
      draw(20, 20, nameText);      

      // Episode (row 2) with adaptive font sizing
      const char* episodeText = episode ? episode : "";
      draw(20, 40, episodeText);

      // Grading info (row 3) e.g. "PSA 10" or "Raw" for ungraded cards
      char gradeText[32];
      if (gradingCompany.equalsIgnoreCase("raw")) {
        snprintf(gradeText, sizeof(gradeText), "Raw");
      } else {
        String gradingCompanyUpper = gradingCompany;
        gradingCompanyUpper.toUpperCase();
        snprintf(gradeText, sizeof(gradeText), "%s %s", gradingCompanyUpper.c_str(), grade.c_str());
      }      
      draw(20, 60, gradeText);      

      // Price section (row 4)
      const char* priceText = priceStr ? priceStr : "0.00";
      char priceWithDollar[32];
      if (priceText[0] == '$') {
        snprintf(priceWithDollar, sizeof(priceWithDollar), "%s", priceText);
      } else {
        snprintf(priceWithDollar, sizeof(priceWithDollar), "$%s", priceText);
      }
      draw(20, 80, priceWithDollar);
      EPD_Display(BlackImage);

    } else {
      Serial.printf("JSON Error: %s\n", error.c_str());
      clearPaintDrawAndDisplay(20, 60, "Parse error.");
    }
  }