#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eng_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    ui_init(); ui_update(2,2,false,false,false);
    assert(ui_checkbox(1,0,0,10,10,true));
    assert(ui_slider(2,0,0,10,10,0.25f)==0.25f);
    ui_update(2,2,true,true,false);
    assert(!ui_checkbox(1,0,0,10,10,true));
    ui_update(2,2,false,false,false);
    assert(!ui_checkbox(1,0,0,10,10,true));
    assert(ui_radio(3,5,10,10,10,10,true));
    ui_update(2,2,true,true,false);
    assert(ui_radio(4,5,0,0,10,10,false));
    ui_update(2,2,false,false,false);
    assert(!ui_radio(3,5,10,10,10,10,true));
    assert(!strcmp(ui_text_field(1,"日本",0,20),"日本"));
    assert(!strcmp(ui_text_field(1,"",1,20),"日"));
    assert(!strcmp(ui_text_field(1,"本",0,5),"日"));
    assert(!strcmp(ui_text_field(1,"a",0,2000),"日a"));
    puts("widget tests passed");
}
