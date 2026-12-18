#pragma once

#include <Arduino.h>

struct HTTPResponse {
    int code;
    String payload;
};