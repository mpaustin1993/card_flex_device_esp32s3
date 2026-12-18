#pragma once

#include <Arduino.h>
#include "WiFi/WiFi.h"
#include "HTTP/structs.h"

// Generous read timeout: the proxy can cold-start well past the old 8s limit
#define HTTP_CONNECT_TIMEOUT_MS 10000
#define HTTP_READ_TIMEOUT_MS    20000

String createRequestUrl(String cardId, String gradingCompany, String grade);
HTTPResponse createHttpClientMakeRequestAndReturnResponse(String requestUrl);