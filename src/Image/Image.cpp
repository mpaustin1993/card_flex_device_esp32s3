#include "Image.h"
#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"
#include "Paint/Paint.h"

void Image_Init() {
    UWORD imageSize = ((EPD_2IN13G_V2_WIDTH % 4 == 0) ? (EPD_2IN13G_V2_WIDTH / 4) : (EPD_2IN13G_V2_WIDTH / 4 + 1)) * EPD_2IN13G_V2_HEIGHT;
    BlackImage = (UBYTE *)malloc(imageSize);
    if (BlackImage == NULL) {
        Serial.println("Failed to allocate image buffer!");
        return;
    }

    Paint_NewImage(BlackImage, EPD_2IN13G_V2_WIDTH, EPD_2IN13G_V2_HEIGHT, 90, EPD_2IN13G_V2_WHITE);
    Paint_SetScale(4);
    Paint_SelectImage(BlackImage);
    clearPaint();
}

void freeAndNullifyBlackImage() {
    free(BlackImage);
    BlackImage = NULL;
}