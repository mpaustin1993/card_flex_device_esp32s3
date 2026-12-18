#pragma once

#include <Arduino.h>

boolean handleHttpResponseCode(int httpResponseCode);

void parseHttpResponsePayloadAndDraw(String httpResponsePayload, String gradingCompany, String grade);