#include "Paint/Paint.h"
#include "EPD/EPD.h"
#include "HTTP/Response.h"

boolean handleHttpResponse(HTTPResponse httpResponse){
    if(httpResponse.code == 200){
        return true;
    }
    Serial.printf("HTTP Error: %d\n", httpResponse.code);

    clearPaint();
    char errMsg[32];
    snprintf(errMsg, sizeof(errMsg), "HTTP Err: %d", httpResponse.code);
    draw(20, 50, errMsg);
    EPD_Display(BlackImage);

    return false;
}