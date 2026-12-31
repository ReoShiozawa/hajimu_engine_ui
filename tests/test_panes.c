#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eng_ui.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
    UIPaneRect area={10,20,300,200};
    UIPaneSplit s, nested, other;
    ui_init();
    assert(ui_pane_layout(area,false,130,90,70,6,&s));
    assert(s.first.w==130 && s.grip.x==140 && s.second.x==146 && s.second.w==164);
    assert(ui_pane_layout(s.second,true,100,40,50,8,&nested));
    assert(nested.first.x==146 && nested.second.y==128 && nested.second.h==92);
    assert(ui_pane_layout(area,false,999,90,70,6,&s) && s.position==224);
    assert(ui_pane_layout(area,false,-9,90,70,6,&s) && s.position==90);
    assert(!ui_pane_layout(area,false,10,250,50,6,&s));
    assert(!ui_pane_layout(area,false,NAN,90,70,6,&s));
    assert(!ui_pane_layout(area,false,10,-1,0,6,&s));

    /* 重なる二本で押すと先に処理した一本だけが捕捉。つまみ中央で握っても飛ばない。 */
    ui_update(143,30,true,true,false);
    assert(ui_pane_update(21,area,false,130,90,70,6,&s) && s.dragging && s.position==130);
    assert(ui_pane_update(22,area,false,130,90,70,6,&other) && !other.dragging);
    ui_update(240,400,true,false,false); /* 領域外にドラッグ */
    assert(ui_pane_update(21,area,false,130,90,70,6,&s) && s.dragging && s.position==224);
    ui_update(206,300,false,false,true); /* release座標も採用する */
    assert(ui_pane_update(21,area,false,s.position,90,70,6,&s) && !s.dragging && s.position==193);

    ui_update(143,22,true,true,false); assert(ui_pane_update(21,area,false,130,90,70,6,&s));
    assert(ui_pane_cancel(21) && !ui_pane_cancel(21));
    assert(ui_pane_update(22,area,false,130,90,70,6,&s) && !s.dragging);
    ui_update(143,22,true,true,false); assert(ui_pane_update(21,area,false,130,90,70,6,&s) && s.dragging);
    ui_update(143,22,true,false,false);
    assert(!ui_pane_update(21,area,false,130,250,70,6,&s) && !ui_pane_cancel(21));
    /* 表示しなかったフレーム中に離しても、新たなクリックは別のバーに渡る。 */
    ui_update(143,30,true,true,false); assert(ui_pane_update(21,area,false,130,90,70,6,&s) && s.dragging);
    ui_update(143,30,false,false,true);
    ui_update(40,122,true,true,false); assert(ui_pane_update(22,area,true,100,30,60,8,&s) && s.dragging);
    ui_update(40,150,false,false,true);
    assert(ui_pane_update(22,area,true,100,30,60,8,&s) && s.position==128 && !s.dragging);
    puts("split panes passed");
}
