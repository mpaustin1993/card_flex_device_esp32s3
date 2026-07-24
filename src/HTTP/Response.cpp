#include <ArduinoJson.h>
#include "Paint/Paint.h"
#include "EPD/EPD.h"
#include "HTTP/Response.h"

boolean handleHttpResponseCode(int httpResponseCode){
    if(httpResponseCode == 200){
        return true;
    }
    Serial.printf("HTTP Error: %d\n", httpResponseCode);

    clearPaint();
    char errMsg[32];
    snprintf(errMsg, sizeof(errMsg), "HTTP Err: %d", httpResponseCode);
    draw(20, 50, errMsg);
    EPD_Display(BlackImage);

    return false;
}

void parseHttpResponsePayloadAndDraw(String httpResponsePayload, String gradingCompany, String grade){
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, httpResponsePayload);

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
};