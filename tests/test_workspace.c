#ifdef NDEBUG
#undef NDEBUG
#endif
#include "eng_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    ui_init();
    UIWorkspace a={.count=3,.items={
        {.id=1,.position=220,.visible=true,.pinned=true,.zone=UI_DOCK_LEFT},
        {.id=2,.visible=true,.zone=UI_DOCK_TAB,.group=1},
        {.id=3,.visible=true,.zone=UI_DOCK_FLOAT,.rect={40,50,300,200}}}};
    assert(ui_workspace_apply(&a)&&ui_workspace_save("標準"));
    UIWorkspace b=a;b.items[0].position=300;b.items[2].visible=false;
    assert(ui_workspace_apply(&b)&&ui_workspace_save("作業用"));
    assert(ui_workspace_step(false)&&ui_workspace_current()->items[0].position==220);
    assert(ui_workspace_step(true)&&ui_workspace_current()->items[0].position==300);
    assert(ui_workspace_restore("標準")&&ui_workspace_current()->items[2].visible);
    UIWorkspaceProfile saved[UI_WORKSPACE_PROFILES];assert(ui_workspace_profiles(saved)==2);
    UIWorkspace bad=a;bad.items[1].id=1;
    assert(!ui_workspace_apply(&bad)&&ui_workspace_current()->items[0].position==220);
    bad=a;bad.items[2].rect.w=-1;assert(!ui_workspace_apply(&bad));
    UIWorkspaceProfile invalid[2]={saved[0],saved[0]};
    assert(!ui_workspace_import(invalid,2)&&ui_workspace_profiles(NULL)==2);
    ui_init();assert(ui_workspace_profiles(NULL)==0);
    assert(ui_workspace_import(saved,2)&&ui_workspace_restore("作業用")&&ui_workspace_current()->items[0].position==300);
    assert(ui_workspace_step(false)&&ui_workspace_current()->count==0);
    assert(ui_workspace_restore("標準")&&!ui_workspace_step(true));
    /* 同じ配置を繰返し適用しても履歴枠を使わない。履歴は最新32操作まで。 */
    for(int i=0;i<100;i++)assert(ui_workspace_apply(&a));
    assert(ui_workspace_step(false)&&ui_workspace_current()->count==0);
    for(int i=0;i<50;i++){a.items[0].position=i;assert(ui_workspace_apply(&a));}
    int count=0;while(ui_workspace_step(false))count++;assert(count==UI_WORKSPACE_HISTORY);
    puts("workspace snapshots passed");
}
