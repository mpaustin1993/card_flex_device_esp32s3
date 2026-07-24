#pragma once

#include "EPD_2in13g_V2.h"
#include "GUI_Paint.h"

extern UBYTE *BlackImage;

void clearPaint();

void drawBlackText(UWORD Xstart, UWORD Ystart, const char * drawString);

void drawRedText(UWORD Xstart, UWORD Ystart, const char * drawString);

void clearPaintDrawAndDisplay(UWORD Xstart, UWORD Ystart, const char * drawString);