#include "API/Config.h"
#include "HTTP/Client.h"

WiFiClientSecure wifiClientSecure;
HTTPClient httpClient;

String createRequestUrl(String cardId, String gradingCompany, String grade){
   String requestUrl = String(API_BASE) + cardId + "?grading_company=" + gradingCompany;

    if (!gradingCompany.equalsIgnoreCase("raw")) {
            requestUrl += "&grade=" + grade;
    }

    return requestUrl;
};

HTTPResponse createHttpClientMakeRequestAndReturnResponse(String requestUrl){
    // Skip cert verification for now    
    wifiClientSecure.setInsecure(); 

    httpClient.setTimeout(8000);
    if (!httpClient.begin(wifiClientSecure, requestUrl)) {
        Serial.println("http.begin failed");
    }
  
    // Add Authorization header for proxy
    char authHeader[192];
    snprintf(authHeader, sizeof(authHeader), "Bearer %s", PROXY_BEARER);
    httpClient.addHeader("Authorization", authHeader);

    // Debug: print outgoing request details
    Serial.println(F("--- HTTP Request Debug ---"));
    Serial.printf("Method: GET\nURL: %s\n", requestUrl.c_str());
    Serial.printf("Header: Authorization: %s\n", authHeader);
    Serial.println(F("TLS: insecure (no cert verification)"));
    Serial.println(F("--- End HTTP Request Debug ---"));

    // Get and print HTTP Response Code
    int httpResponseCode = httpClient.GET();
    Serial.printf("HTTP Response Code: %d\n", httpResponseCode);
  
    // Get and print HTTP Response payload
    String httpResponsePayload = httpClient.getString();
    Serial.println(F("--- HTTP Response Start ---"));
    Serial.println(httpResponsePayload);
    Serial.println(F("--- HTTP Response End ---"));

    // Release HTTP Client instance
    httpClient.end(); 

    return {code: httpResponseCode, payload: httpResponsePayload};
}