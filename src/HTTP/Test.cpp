#include <Arduino.h>
#include "Global/Global.h"

/* DEBUG: Hard-coded test using
  currentCardId,
  currentGradingCompany,
  currentGrade
  */ 
void setCardParamsForTesting() {
    currentCardId = "19395";
    currentGradingCompany = "PSA";
    currentGrade = "7";
    fetchRequested = true;
    Serial.printf("Fetching: card=%s company=%s grade=%s\n",
        currentCardId.c_str(), currentGradingCompany.c_str(), currentGrade.c_str());
}