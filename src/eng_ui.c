/**
 * src/eng_ui.c — IMGUI スタイル UI 実装
 *
 * Copyright (c) 2026 Reo Shiozawa — MIT License
 */
#include "eng_ui.h"
#include <string.h>
#include <math.h>
#include <stdio.h>

/* ── グローバル UI 状態 ──────────────────────────────────*/
#define UI_MAX_WIDGETS 128
#define UI_MAX_TEXTFIELDS 16
#define UI_TEXTFIELD_LEN 256

typedef struct {
    int   id;
    bool  used;
    /* チェックボックス / ラジオ / トグル */
    bool  checked;
    bool  initialized;
    bool  is_radio;
    int   group_id;   /* ラジオグループ識別子 / タブグループID */
    /* スライダー / プログレス */
    float norm_val;
    /* スクロール */
    float scroll;
    /* ボタン前フレーム状態 */
    int   btn_state;
    /* ドロップダウン */
    int   dropdown_selected;
    bool  dropdown_open;
    /* スピナー */
    float spin_val;
    /* タブ */
    int   tab_selected;   /* このウィジェットが属するグループで選択中のID */
} UIWidget;

typedef struct {
    int  id;
    bool used;
    char buf[UI_TEXTFIELD_LEN];
} UITextField;

static struct {
    float mx, my;
    bool  is_down;
    bool  just_clicked;
    bool  just_released;
    int pane_capture;            /* 分割バー同士では同時にひとつだけ捕捉する。 */
    double pane_offset;          /* つまみ内の握った位置。初回に境界が飛ぶのを防ぐ。 */
    bool pane_click_claimed;
    UIWidget     widgets[UI_MAX_WIDGETS];
    UITextField  fields[UI_MAX_TEXTFIELDS];
    /* レイアウト */
    float layout_x, layout_y, layout_col_w, layout_gap;
} g;

/* ── ヘルパー ────────────────────────────────────────────*/
static bool rect_contains(float x, float y, float w, float h,
                           float px, float py) {
    return px >= x && px < x+w && py >= y && py < y+h;
}

static UIWidget* widget_get(int id) {
    for (int i = 0; i < UI_MAX_WIDGETS; ++i) {
        if (g.widgets[i].used && g.widgets[i].id == id)
            return &g.widgets[i];
    }
    /* 新規作成 */
    for (int i = 0; i < UI_MAX_WIDGETS; ++i) {
        if (!g.widgets[i].used) {
            g.widgets[i].id      = id;
            g.widgets[i].used    = true;
            g.widgets[i].norm_val = 0.5f;
            return &g.widgets[i];
        }
    }
    return NULL;
}

static UITextField* field_get(int id) {
    for (int i = 0; i < UI_MAX_TEXTFIELDS; ++i)
        if (g.fields[i].used && g.fields[i].id == id) return &g.fields[i];
    for (int i = 0; i < UI_MAX_TEXTFIELDS; ++i) {
        if (!g.fields[i].used) {
            g.fields[i].id   = id;
            g.fields[i].used = true;
            g.fields[i].buf[0] = '\0';
            return &g.fields[i];
        }
    }
    return NULL;
}

/* 配置もコンテキスト初期化と同じ寿命。 */
static UIWorkspace ws_current, ws_undo[UI_WORKSPACE_HISTORY+1];
static UIWorkspaceProfile ws_saved[UI_WORKSPACE_PROFILES];
static int ws_count, ws_pos, ws_profiles;

/* ── 初期化・更新 ────────────────────────────────────────*/
void ui_init(void) {
    memset(&g,0,sizeof(g));memset(&ws_current,0,sizeof(ws_current));
    memset(ws_undo,0,sizeof(ws_undo));memset(ws_saved,0,sizeof(ws_saved));
    ws_count=ws_pos=ws_profiles=0;
}

void ui_update(float mx, float my, bool is_down,
               bool just_clicked, bool just_released) {
    /* 表示を外したバーが次のクリックまで所有権を残さないようにする。
     * 解放そのもののフレームだけは最終ポインター位置を渡せるよう保持。 */
    if (just_clicked || (!is_down && !just_released)) g.pane_capture = 0;
    g.pane_click_claimed = false;
    g.mx = mx; g.my = my;
    g.is_down      = is_down;
    g.just_clicked  = just_clicked;
    g.just_released = just_released;
}

/* ── ヒットテスト ────────────────────────────────────────*/
bool ui_hover(float x, float y, float w, float h) {
    return rect_contains(x, y, w, h, g.mx, g.my);
}
bool ui_click(float x, float y, float w, float h) {
    return g.just_clicked && rect_contains(x, y, w, h, g.mx, g.my);
}
bool ui_release(float x, float y, float w, float h) {
    return g.just_released && rect_contains(x, y, w, h, g.mx, g.my);
}
bool ui_held(float x, float y, float w, float h) {
    return g.is_down && rect_contains(x, y, w, h, g.mx, g.my);
}

/* ── ボタン ─────────────────────────────────────────────*/
int ui_button(int id, float x, float y, float w, float h) {
    (void)id; /* Stateless buttons do not need persistent widget slots. */
    bool over  = rect_contains(x, y, w, h, g.mx, g.my);
    bool click = over && g.just_clicked;
    if (click) return 3;          /* クリック完了 */
    if (over && g.is_down) return 2; /* 押下中 */
    if (over) return 1;           /* ホバー */
    return 0;                     /* 通常 */
}

/* ── チェックボックス ────────────────────────────────────*/
bool ui_checkbox(int id, float x, float y, float w, float h, bool initial_val) {
    UIWidget* wid = widget_get(id);
    if (!wid) return initial_val;
    /* 初回:  initial_val で初期化 */
    if (!wid->initialized) { wid->checked = initial_val; wid->initialized = true; }

    if (rect_contains(x, y, w, h, g.mx, g.my) && g.just_clicked)
        wid->checked = !wid->checked;
    return wid->checked;
}

/* ── スライダー (水平) ────────────────────────────────────*/
float ui_slider(int id, float x, float y, float w, float h, float norm_val) {
    UIWidget* wid = widget_get(id);
    if (!wid) return norm_val;
    if (!wid->initialized) { wid->norm_val = fminf(1, fmaxf(0, norm_val)); wid->initialized = true; }
    if (rect_contains(x, y, w, h, g.mx, g.my) && g.is_down) {
        float t = (g.mx - x) / w;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        wid->norm_val = t;
    }
    return wid->norm_val;
}

/* ── スクロール ──────────────────────────────────────────*/
float ui_scroll(int id, float x, float y, float w, float view_h,
                float content_h, float wheel_dy) {
    UIWidget* wid = widget_get(id);
    if (!wid) return 0.0f;
    if (content_h <= view_h) { wid->scroll = 0.0f; return 0.0f; }

    if (rect_contains(x, y, w, view_h, g.mx, g.my) && wheel_dy != 0.0f) {
        float max_scroll = content_h - view_h;
        wid->scroll += wheel_dy * 20.0f;
        if (wid->scroll < 0.0f) wid->scroll = 0.0f;
        if (wid->scroll > max_scroll) wid->scroll = max_scroll;
    }
    /* スクロールバードラッグ */
    float bar_h = view_h * (view_h / content_h);
    float bar_y = y + wid->scroll / (content_h - view_h) * (view_h - bar_h);
    float bar_x = x + w - 12;
    if (rect_contains(bar_x, bar_y, 12, bar_h, g.mx, g.my) && g.is_down) {
        float t = (g.my - y) / view_h;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        wid->scroll = t * (content_h - view_h);
    }
    return wid->scroll;
}

/* ── テキスト入力 ────────────────────────────────────────*/
const char* ui_text_field(int id, const char* append, int backspace_count,
                           int max_len) {
    UITextField* f = field_get(id);
    if (!f) return "";
    size_t cur = strlen(f->buf);
    while (backspace_count > 0 && cur > 0) {
        --backspace_count;
        do { --cur; } while (cur && ((unsigned char)f->buf[cur] & 0xc0u) == 0x80u);
        f->buf[cur] = '\0';
    }
    size_t limit = max_len > 0 && max_len < UI_TEXTFIELD_LEN
                    ? (size_t)max_len : sizeof(f->buf)-1;
    if (append && cur < limit) {
        /* Limit bytes as before, but copy only complete UTF-8 code points. */
        size_t remaining = limit-cur;
        size_t add = 0;
        while (add < remaining && append[add]) ++add;
        if (add && append[add] && ((unsigned char)append[add] & 0xc0u) == 0x80u)
            do { --add; } while (add && ((unsigned char)append[add] & 0xc0u) == 0x80u);
        memmove(f->buf+cur, append, add);
        f->buf[cur+add] = '\0';
    }
    return f->buf;
}
void ui_text_field_clear(int id) {
    UITextField* f = field_get(id);
    if (f) f->buf[0] = '\0';
}

/* ── レイアウト ──────────────────────────────────────────*/
void ui_layout_begin(float ox, float oy, float col_w, float gap) {
    g.layout_x   = ox;
    g.layout_y   = oy;
    g.layout_col_w = col_w;
    g.layout_gap   = gap;
}
void ui_layout_next_row(float h) {
    g.layout_y += h + g.layout_gap;
}
float ui_layout_x(void) { return g.layout_x; }
float ui_layout_y(void) { return g.layout_y; }

/* ── カラーヘルパー ─────────────────────────────────────*/
void ui_button_color(int state,
                     float* r, float* g2, float* b, float* a) {
    *a = 1.0f;
    switch (state) {
    case 3: /* クリック */ *r=0.4f; *g2=0.7f; *b=1.0f; break;
    case 2: /* 押下 */    *r=0.2f; *g2=0.5f; *b=0.9f; break;
    case 1: /* ホバー */  *r=0.7f; *g2=0.7f; *b=0.9f; break;
    default:              *r=0.5f; *g2=0.5f; *b=0.7f; break;
    }
}
void ui_hp_color(float hp_ratio, float* r, float* g, float* b) {
    if (hp_ratio > 0.5f) {
        /* 緑→黄 */
        *r = (1.0f - hp_ratio) * 2.0f;
        *g = 1.0f;
        *b = 0.0f;
    } else {
        /* 黄→赤 */
        *r = 1.0f;
        *g = hp_ratio * 2.0f;
        *b = 0.0f;
    }
}

/* ── プログレスバー ──────────────────────────────────────*/
float ui_progress(int id, float x, float y, float w, float h, float value) {
    (void)x; (void)y; (void)w; (void)h;
    UIWidget* wid = widget_get(id);
    if (value < 0.0f) value = 0.0f;
    if (value > 1.0f) value = 1.0f;
    if (wid) wid->norm_val = value;
    return value;
}

/* ── ラジオボタン ────────────────────────────────────────*/
bool ui_radio(int id, int group_id, float x, float y, float w, float h,
              bool initial_selected) {
    UIWidget* wid = widget_get(id);
    if (!wid) return false;
    wid->group_id = group_id;
    /* 初回 initial_selected で初期化 */
    if (!wid->initialized) {
        wid->checked = initial_selected;
        for (int i = 0; i < UI_MAX_WIDGETS; ++i)
            if (g.widgets[i].is_radio && g.widgets[i].group_id == group_id && g.widgets[i].checked)
                wid->checked = false;
        wid->is_radio = true;
        wid->initialized = true;
    }
    if (rect_contains(x, y, w, h, g.mx, g.my) && g.just_clicked) {
        /* 同グループの他ウィジェットを全て OFF にしてから自分を ON */
        for (int i = 0; i < UI_MAX_WIDGETS; ++i) {
            if (g.widgets[i].is_radio && g.widgets[i].group_id == group_id)
                g.widgets[i].checked = false;
        }
        wid->checked = true;
    }
    return wid->checked;
}

/* ── トグルボタン ────────────────────────────────────────*/
bool ui_toggle(int id, float x, float y, float w, float h, bool initial_val) {
    UIWidget* wid = widget_get(id);
    if (!wid) return initial_val;
    /* 初回 initial_val で初期化 */
    if (!wid->initialized) { wid->checked = initial_val; wid->initialized = true; }
    if (rect_contains(x, y, w, h, g.mx, g.my) && g.just_clicked)
        wid->checked = !wid->checked;
    return wid->checked;
}

/* ── ドロップダウン ─────────────────────────────────────*/
/* 戻り値: 現在選択中インデックス (0始まり)。
 * items[]: 各選択肢文字列の配列。count: 要素数。
 * 内部状態として「開閉」と「選択値」を保持する。
 * 実際の描画はゲーム側で状態を見て行う想定。 */
int ui_dropdown(int id, float x, float y, float w, float h,
                const char** items, int count, int initial) {
    UIWidget* wid = widget_get(id);
    if (!wid) return initial;
    (void)items; /* 描画はゲーム側 */

    /* 初回選択値を設定 */
    if (!wid->initialized && count > 0) {
        wid->dropdown_selected = initial >= 0 && initial < count ? initial : 0;
        wid->initialized = true;
    }
    if (wid->dropdown_selected >= count) wid->dropdown_selected = 0;

    /* ヘッダー部分クリックで開閉トグル */
    if (rect_contains(x, y, w, h, g.mx, g.my) && g.just_clicked) {
        wid->dropdown_open = !wid->dropdown_open;
    }

    /* 開いているときは選択肢エリアのクリックを拾う */
    if (wid->dropdown_open && count > 0) {
        if (g.just_clicked && h > 0 && g.mx >= x && g.mx < x+w) {
            double index = floor(((double)g.my-y-h)/h);
            if (index >= 0 && index < count) {
                wid->dropdown_selected=(int)index;
                wid->dropdown_open=false;
            }
        }
    }
    return wid->dropdown_selected;
}

/* ドロップダウンが開いているか */
bool ui_dropdown_open(int id) {
    UIWidget* wid = widget_get(id);
    return wid ? wid->dropdown_open : false;
}

/* ── スピナー ───────────────────────────────────────────*/
/* 戻り値: 現在値。+/-ボタンのレイアウト: 右半分に ▲▼ ボタン想定。 */
float ui_spinner(int id, float x, float y, float w, float h,
                 float val, float min, float max, float step) {
    UIWidget* wid = widget_get(id);
    if (!wid) return val;

    /* 初期値 (初回のみ) */
    if (!wid->initialized) { wid->spin_val = val; wid->initialized = true; }

    /* + ボタン: 右上 1/4 */
    float bw = w * 0.25f;
    if (rect_contains(x + w - bw, y, bw, h * 0.5f, g.mx, g.my) && g.just_clicked) {
        wid->spin_val += step;
        if (wid->spin_val > max) wid->spin_val = max;
    }
    /* - ボタン: 右下 1/4 */
    if (rect_contains(x + w - bw, y + h * 0.5f, bw, h * 0.5f, g.mx, g.my) && g.just_clicked) {
        wid->spin_val -= step;
        if (wid->spin_val < min) wid->spin_val = min;
    }
    return wid->spin_val;
}

/* ── タブ ──────────────────────────────────────────────*/
/* 戻り値: このタブが選択されているか。
 * group_id で複数タブを束ねる。initial=true のタブがデフォルト選択。 */
bool ui_tab(int id, int group_id, float x, float y, float w, float h,
            bool initial) {
    UIWidget* wid = widget_get(id);
    if (!wid) return false;
    wid->group_id = group_id;

    /* グループ内の selected_id を探す (まずグループのデフォルト初期化) */
    bool any_selected = false;
    for (int i = 0; i < UI_MAX_WIDGETS; i++) {
        if (g.widgets[i].used && g.widgets[i].group_id == group_id
                && g.widgets[i].tab_selected != 0) {
            any_selected = true; break;
        }
    }
    if (!any_selected && initial) {
        /* このタブをグループのデフォルト選択に */
        for (int i = 0; i < UI_MAX_WIDGETS; i++) {
            if (g.widgets[i].used && g.widgets[i].group_id == group_id)
                g.widgets[i].tab_selected = id;
        }
        wid->tab_selected = id;
    }

    /* クリックで選択 */
    if (rect_contains(x, y, w, h, g.mx, g.my) && g.just_clicked) {
        /* グループ全体の tab_selected を自分のIDに設定 */
        for (int i = 0; i < UI_MAX_WIDGETS; i++) {
            if (g.widgets[i].used && g.widgets[i].group_id == group_id)
                g.widgets[i].tab_selected = id;
        }
        wid->tab_selected = id;
    }
    return wid->tab_selected == id;
}

/* グループで現在選択されているタブIDを返す (0=未選択) */
int ui_tab_selected(int group_id) {
    for (int i = 0; i < UI_MAX_WIDGETS; i++) {
        if (g.widgets[i].used && g.widgets[i].group_id == group_id)
            return g.widgets[i].tab_selected;
    }
    return 0;
}


/* 座標の上限はUI更新側(float)でも1pxを区別できる範囲に絞る。
 * 不正・過小な寸法を強引に丸めて、負の子領域を返すことはしない。 */
bool ui_pane_layout(UIPaneRect p, bool vertical, double position,
                    double a, double b, double grip, UIPaneSplit *out) {
    const double limit = 8000000;
    if (!out || !isfinite(p.x) || !isfinite(p.y) || !isfinite(p.w) || !isfinite(p.h) ||
        !isfinite(position) || !isfinite(a) || !isfinite(b) || !isfinite(grip) ||
        fabs(p.x) > limit || fabs(p.y) > limit || p.w <= 0 || p.h <= 0 ||
        p.w > limit || p.h > limit || fabs(p.x+p.w) > limit || fabs(p.y+p.h) > limit ||
        a < 0 || b < 0 || grip <= 0) return false;
    double extent = vertical ? p.h : p.w;
    if (grip > extent || a > extent-grip || b > extent-grip-a) return false;
    double pos = fmin(extent - grip - b, fmax(a, position));
    UIPaneSplit result = {.first=p, .grip=p, .second=p, .position=pos};
    if (vertical) {
        result.first.h = pos;
        result.grip.y = p.y + pos; result.grip.h = grip;
        result.second.y = result.grip.y + grip; result.second.h = extent - pos - grip;
    } else {
        result.first.w = pos;
        result.grip.x = p.x + pos; result.grip.w = grip;
        result.second.x = result.grip.x + grip; result.second.w = extent - pos - grip;
    }
    *out = result;
    return true;
}

bool ui_pane_cancel(int id) {
    if (id <= 0 || g.pane_capture != id) return false;
    g.pane_capture = 0;
    return true;
}

bool ui_pane_update(int id, UIPaneRect parent, bool vertical, double position,
                    double a, double b, double grip, UIPaneSplit *out) {
    if (id <= 0 || !ui_pane_layout(parent, vertical, position, a, b, grip, out)) {
        ui_pane_cancel(id);
        return false;
    }
    const UIPaneRect bar = out->grip;
    double local = vertical ? g.my-parent.y : g.mx-parent.x;
    if (!isfinite(local) || !isfinite(g.mx) || !isfinite(g.my)) {
        ui_pane_cancel(id);
        return true;
    }
    if (!g.pane_capture && !g.pane_click_claimed && g.just_clicked &&
        g.mx >= bar.x && g.mx < bar.x+bar.w && g.my >= bar.y && g.my < bar.y+bar.h) {
        g.pane_capture = id;
        g.pane_offset = local - out->position;
        g.pane_click_claimed = true;
    }
    if (g.pane_capture == id) {
        /* 境界の外へ出ても捕捉を続け、離したフレームの最終位置も取り込む。 */
        if (g.is_down || g.just_released)
            ui_pane_layout(parent, vertical, local-g.pane_offset, a, b, grip, out);
        if (g.just_released || !g.is_down) g.pane_capture = 0;
        out->dragging = g.pane_capture == id;
    }
    return true;
}


bool ui_workspace_validate(const UIWorkspace*layout) {
    if(!layout||layout->count<0||layout->count>UI_WORKSPACE_ITEMS)return false;
    for(int i=0;i<layout->count;i++){
        const UIWorkspaceItem*item=layout->items+i;UIPaneRect r=item->rect;
        if(item->id<=0||item->group<0||!isfinite(item->position)||item->position<0||item->position>8000000||
           item->zone<UI_DOCK_LEFT||item->zone>UI_DOCK_FLOAT)return false;
        for(int j=0;j<i;j++)if(layout->items[j].id==item->id)return false;
        if(item->zone==UI_DOCK_FLOAT){
            if(!isfinite(r.x)||!isfinite(r.y)||!isfinite(r.w)||!isfinite(r.h)||fabs(r.x)>8000000||fabs(r.y)>8000000||
               r.w<1||r.h<1||r.w>8000000||r.h>8000000||fabs(r.x+r.w)>8000000||fabs(r.y+r.h)>8000000)return false;
        } else if(r.x!=0||r.y!=0||r.w!=0||r.h!=0)return false;
    }
    return true;
}
static bool ws_equal(const UIWorkspace*a,const UIWorkspace*b){
    if(a->count!=b->count)return false;
    for(int i=0;i<a->count;i++){
        const UIWorkspaceItem*x=a->items+i,*y=b->items+i;
        if(x->id!=y->id||x->group!=y->group||x->position!=y->position||x->visible!=y->visible||x->pinned!=y->pinned||
           x->zone!=y->zone||x->rect.x!=y->rect.x||x->rect.y!=y->rect.y||x->rect.w!=y->rect.w||x->rect.h!=y->rect.h)return false;
    }return true;
}
bool ui_workspace_apply(const UIWorkspace*layout){
    if(!ui_workspace_validate(layout))return false;
    if(ws_equal(layout,&ws_current))return true;
    UIWorkspace copy=*layout;
    ws_count=ws_pos;
    if(ws_count==UI_WORKSPACE_HISTORY){
        memmove(ws_undo,ws_undo+1,UI_WORKSPACE_HISTORY*sizeof(UIWorkspace));ws_count--;
    }
    ws_undo[++ws_count]=copy;ws_pos=ws_count;ws_current=copy;
    return true;
}
const UIWorkspace*ui_workspace_current(void){return &ws_current;}
bool ui_workspace_step(bool redo){
    if((redo&&ws_pos==ws_count)||(!redo&&!ws_pos))return false;
    ws_pos+=redo?1:-1;ws_current=ws_undo[ws_pos];return true;
}
static bool ws_name_valid(const char*name){
    if(!name)return false;
    size_t n=0;while(n<64&&name[n])n++;
    return n>0&&n<64&&!strpbrk(name,"\r\n\t");
}
static int ws_profile(const char*name){
    if(!ws_name_valid(name))return -1;
    for(int i=0;i<ws_profiles;i++)if(!strcmp(ws_saved[i].name,name))return i;
    return -1;
}
bool ui_workspace_save(const char*name){
    if(!ws_name_valid(name))return false;
    int i=ws_profile(name);if(i<0){if(ws_profiles==UI_WORKSPACE_PROFILES)return false;i=ws_profiles++;}
    snprintf(ws_saved[i].name,64,"%s",name);ws_saved[i].layout=ws_current;return true;
}
bool ui_workspace_restore(const char*name){
    int i=ws_profile(name);return i>=0&&ui_workspace_apply(&ws_saved[i].layout);
}
int ui_workspace_profiles(UIWorkspaceProfile out[UI_WORKSPACE_PROFILES]){
    if(out)memcpy(out,ws_saved,ws_profiles*sizeof(UIWorkspaceProfile));
    return ws_profiles;
}
bool ui_workspace_import(const UIWorkspaceProfile*profiles,int count){
    if(count<0||count>UI_WORKSPACE_PROFILES||(count&&!profiles))return false;
    for(int i=0;i<count;i++){
        if(!ws_name_valid(profiles[i].name)||!ui_workspace_validate(&profiles[i].layout))return false;
        for(int j=0;j<i;j++)if(!strcmp(profiles[j].name,profiles[i].name))return false;
    }
    if(count)memmove(ws_saved,profiles,count*sizeof(UIWorkspaceProfile));
    ws_profiles=count;return true;
}
