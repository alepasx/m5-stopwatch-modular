#pragma once
#include "ui_drawing.h"
namespace demo_ui {
bool begin(M5Canvas& canvas);
bool home(M5Canvas& canvas,const ui::HomeMenu& menu,int battery,bool phone);
}
