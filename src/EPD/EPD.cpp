#include "EPD.h"
#include "Paint/Paint.h"

void EPD_Init(){
    EPD_2IN13G_V2_Init();
};

void EPD_Display(UBYTE *Image){
    EPD_2IN13G_V2_Display(Image);  
};

void EPD_Sleep(){
    EPD_2IN13G_V2_Sleep();
};