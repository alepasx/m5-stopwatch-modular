#include "lvgl_launcher.h"
#include <lvgl.h>
#include <esp_heap_caps.h>
namespace {
lv_display_t* display=nullptr;
lv_obj_t* root=nullptr;
lv_obj_t* label(const char* value,int x,int y,const lv_font_t* font,uint32_t color) {
    auto* out=lv_label_create(root);lv_label_set_text(out,value);
    lv_obj_set_style_text_font(out,font,0);lv_obj_set_style_text_color(out,lv_color_hex(color),0);
    lv_obj_set_style_text_align(out,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_width(out,340);
    lv_obj_align(out,LV_ALIGN_TOP_MID,x,y);return out;
}
void flush(lv_display_t* d,const lv_area_t* area,uint8_t* pixels) {
    auto* canvas=static_cast<M5Canvas*>(lv_display_get_user_data(d));
    canvas->pushImage(area->x1,area->y1,area->x2-area->x1+1,area->y2-area->y1+1,reinterpret_cast<uint16_t*>(pixels));
    lv_display_flush_ready(d);
}
}
namespace demo_ui {
bool begin(M5Canvas& canvas) {
    if(display) return true;
    lv_init();
    auto* pixels=heap_caps_malloc(466*40*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!pixels) return false;
    display=lv_display_create(466,466);
    if(!display) { free(pixels);return false; }
    lv_display_set_color_format(display,LV_COLOR_FORMAT_RGB565);
    lv_display_set_user_data(display,&canvas);lv_display_set_flush_cb(display,flush);
    lv_display_set_buffers(display,pixels,nullptr,466*40*2,LV_DISPLAY_RENDER_MODE_PARTIAL);
    root=lv_screen_active();lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
    return true;
}
bool home(M5Canvas& canvas,const ui::HomeMenu& menu,int battery,bool phone) {
    if(!display) return false;
    lv_obj_clean(root);lv_obj_set_style_bg_color(root,lv_color_hex(0x101b2c),0);
    const char* groups[]={"HOME","POCKET","TOOLS"};
    label(groups[menu.space],0,58,&lv_font_montserrat_20,0xa3badc);
    for(int slot=0;slot<menu.visibleCount();++slot) {
        const auto bounds=menu.circle(slot);
        auto* orb=lv_obj_create(root);lv_obj_set_size(orb,bounds.radius*2,bounds.radius*2);
        lv_obj_set_pos(orb,bounds.x-bounds.radius,bounds.y-bounds.radius);
        lv_obj_set_style_radius(orb,LV_RADIUS_CIRCLE,0);lv_obj_set_style_bg_color(orb,lv_color_hex(slot?0x233956:0x334f75),0);
        lv_obj_set_style_border_width(orb,slot?0:3,0);lv_obj_set_style_border_color(orb,lv_color_hex(0x84b9ff),0);
        auto* name=lv_label_create(orb);lv_label_set_text(name,i18n::text(launcher::names[menu.app(slot)]));
        lv_obj_set_style_text_font(name,slot?&lv_font_montserrat_14:&lv_font_montserrat_20,0);
        lv_obj_set_style_text_color(name,lv_color_hex(0xf2f7ff),0);lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);
        lv_obj_set_width(name,bounds.radius*2-18);lv_obj_center(name);
    }
    for(bool next:{false,true}) {
        const auto bounds=menu.arrow(next);
        auto* arrow=label(next?LV_SYMBOL_RIGHT:LV_SYMBOL_LEFT,bounds.x-233,bounds.y-14,&lv_font_montserrat_28,0x84b9ff);
        lv_obj_set_width(arrow,42);
    }
    label(i18n::italian?"B APRI    A SUCCESSIVA":"B OPEN    A NEXT",0,385,&lv_font_montserrat_14,0xa3badc);
    const String status=String(battery<0?0:battery)+"%  "+(phone?"BLE":"");
    label(status.c_str(),0,415,&lv_font_montserrat_14,0xa3badc);
    lv_obj_invalidate(root);lv_refr_now(display);
    (void)canvas;return true;
}
}
