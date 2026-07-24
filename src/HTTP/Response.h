#pragma once

#include "HTTP/structs.h"

boolean handleHttpResponseCode(int httpResponseCode);

void parseHttpResponsePayloadAndDraw(String httpResponsePayload, String gradingCompany, String grade);