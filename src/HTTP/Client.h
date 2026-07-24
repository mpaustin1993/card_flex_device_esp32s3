#pragma once

#include <Arduino.h>
#include "WiFi/WiFi.h"
#include "HTTP/structs.h"

extern WiFiClientSecure wifiClientSecure;  
extern HTTPClient httpClient;

String createRequestUrl(String cardId, String gradingCompany, String grade);
HTTPResponse createHttpClientMakeRequestAndReturnResponse(String requestUrl);