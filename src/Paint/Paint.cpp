#include "Paint.h"
#include "EPD/EPD.h"

UBYTE *BlackImage = NULL;

void clearPaint() {
  Paint_Clear(EPD_2IN13G_V2_YELLOW);
}

void drawBlackText(UWORD Xstart, UWORD Ystart, const char * drawString) {
  Paint_DrawString_EN(Xstart, Ystart, drawString, &Font20, EPD_2IN13G_V2_BLACK, EPD_2IN13G_V2_YELLOW);
}

void drawRedText(UWORD Xstart, UWORD Ystart, const char * drawString) {
  Paint_DrawString_EN(Xstart, Ystart, drawString, &Font20, EPD_2IN13G_V2_RED, EPD_2IN13G_V2_YELLOW);
}

void clearPaintDrawAndDisplay(UWORD Xstart, UWORD Ystart, const char * drawString) {
  clearPaint();
  drawBlackText(Xstart, Ystart, drawString);
  EPD_Display(BlackImage);
}