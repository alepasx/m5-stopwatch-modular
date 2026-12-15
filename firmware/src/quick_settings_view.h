#pragma once
#include "ui_drawing.h"

namespace ui {
void quickSettings(M5Canvas& canvas,bool quiet,bool pending,bool saveFailed,int page=0,int value=0,
                   uint8_t homeLayout=0,uint8_t statusStyle=0,const char* timeText="--:--",
                   int battery=-1,bool charging=false,bool wifi=false,bool relayReady=false);
}
