#include "API/Config.h"
#include "HTTP/Client.h"

String createRequestUrl(String cardId, String gradingCompany, String grade){
   String requestUrl = String(API_BASE) + cardId + "?grading_company=" + gradingCompany;

    if (!gradingCompany.equalsIgnoreCase("raw")) {
            requestUrl += "&grade=" + grade;
    }

    return requestUrl;
};

HTTPResponse createHttpClientMakeRequestAndReturnResponse(String requestUrl){
    // Local instances so no TLS/socket state survives a failed request
    WiFiClientSecure wifiClientSecure;
    HTTPClient httpClient;

    // Skip cert verification for now
    wifiClientSecure.setInsecure();

    // Separate timeouts so a connect failure is distinguishable from a slow server
    httpClient.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
    httpClient.setTimeout(HTTP_READ_TIMEOUT_MS);
    if (!httpClient.begin(wifiClientSecure, requestUrl)) {
        Serial.println("http.begin failed");
        return {HTTPC_ERROR_CONNECTION_REFUSED, String()};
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
    Serial.printf("Free heap: %u bytes\n", ESP.getFreeHeap());
    Serial.println(F("--- End HTTP Request Debug ---"));

    // Get and print HTTP Response Code
    uint32_t requestStartMs = millis();
    int httpResponseCode = httpClient.GET();
    Serial.printf("HTTP Response Code: %d (after %lu ms)\n", httpResponseCode, millis() - requestStartMs);

    // Negative codes are client-side failures, not server statuses
    if (httpResponseCode < 0) {
        Serial.printf("HTTP Client Error: %s\n", HTTPClient::errorToString(httpResponseCode).c_str());
        httpClient.end();
        return {httpResponseCode, String()};
    }

    // Get and print HTTP Response payload
    String httpResponsePayload = httpClient.getString();
    Serial.println(F("--- HTTP Response Start ---"));
    Serial.println(httpResponsePayload);
    Serial.println(F("--- HTTP Response End ---"));

    // Release HTTP Client instance
    httpClient.end();

    return {httpResponseCode, httpResponsePayload};
}