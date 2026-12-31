/**
 * src/plugin.c — jp-engine_ui はじむプラグインエントリ
 *
 * Copyright (c) 2026 Reo Shiozawa — MIT License
 */
#include "eng_ui.h"
#include <hajimu_plugin.h>
#include <stdio.h>
#include <limits.h>
#include <math.h>
#include <float.h>
#include <string.h>

/* ── マクロ ──────────────────────────────────────────────*/
#define NEED(n)  if (argc < (n)) return hajimu_null()
#define NUM(i) (args[i].type==VALUE_NUMBER && args[i].number>=-FLT_MAX && args[i].number<=FLT_MAX ? (float)args[i].number : 0.0f)
#define INT_ARG(i) (args[i].type==VALUE_NUMBER && args[i].number>=INT_MIN && args[i].number<=INT_MAX ? (int)args[i].number : 0)
#define STR(i) (args[i].type==VALUE_STRING && args[i].string.data ? args[i].string.data : "")
#define BOOL_(i) (args[i].type==VALUE_BOOL && args[i].boolean)

/* ── 初期化・更新 ────────────────────────────────────────*/
static Value fn_ui_init(int argc, Value* args) {
    (void)argc; (void)args;
    ui_init();
    return hajimu_null();
}

static Value fn_ui_update(int argc, Value* args) {
    NEED(5);
    ui_update(NUM(0), NUM(1), BOOL_(2), BOOL_(3), BOOL_(4));
    return hajimu_null();
}

/* ── ヒットテスト ────────────────────────────────────────*/
static Value fn_ui_hover(int argc, Value* args) {
    NEED(4);
    return hajimu_bool(ui_hover(NUM(0), NUM(1), NUM(2), NUM(3)));
}
static Value fn_ui_click(int argc, Value* args) {
    NEED(4);
    return hajimu_bool(ui_click(NUM(0), NUM(1), NUM(2), NUM(3)));
}
static Value fn_ui_release(int argc, Value* args) {
    NEED(4);
    return hajimu_bool(ui_release(NUM(0), NUM(1), NUM(2), NUM(3)));
}
static Value fn_ui_held(int argc, Value* args) {
    NEED(4);
    return hajimu_bool(ui_held(NUM(0), NUM(1), NUM(2), NUM(3)));
}

/* ── ウィジェット ────────────────────────────────────────*/
static Value fn_ui_button(int argc, Value* args) {
    NEED(5);
    return hajimu_number((double)ui_button(
        INT_ARG(0), NUM(1), NUM(2), NUM(3), NUM(4)));
}

static Value fn_ui_checkbox(int argc, Value* args) {
    NEED(6);
    return hajimu_bool(ui_checkbox(
        INT_ARG(0), NUM(1), NUM(2), NUM(3), NUM(4), BOOL_(5)));
}

static Value fn_ui_slider(int argc, Value* args) {
    NEED(6);
    return hajimu_number((double)ui_slider(
        INT_ARG(0), NUM(1), NUM(2), NUM(3), NUM(4), NUM(5)));
}

static Value fn_ui_scroll(int argc, Value* args) {
    NEED(7);
    return hajimu_number((double)ui_scroll(
        INT_ARG(0), NUM(1), NUM(2), NUM(3), NUM(4), NUM(5), NUM(6)));
}

/* ── テキスト入力 ────────────────────────────────────────*/
static Value fn_ui_text_field(int argc, Value* args) {
    NEED(4);
    const char* s = ui_text_field(
        INT_ARG(0),
        STR(1),
        INT_ARG(2),
        INT_ARG(3));
    return hajimu_string(s);
}

static Value fn_ui_text_clear(int argc, Value* args) {
    NEED(1);
    ui_text_field_clear(INT_ARG(0));
    return hajimu_null();
}

/* ── レイアウト ──────────────────────────────────────────*/
static Value fn_ui_layout_begin(int argc, Value* args) {
    NEED(4);
    ui_layout_begin(NUM(0), NUM(1), NUM(2), NUM(3));
    return hajimu_null();
}

static Value fn_ui_layout_next_row(int argc, Value* args) {
    NEED(1);
    ui_layout_next_row(NUM(0));
    return hajimu_null();
}

static Value fn_ui_layout_x(int argc, Value* args) {
    (void)argc; (void)args;
    return hajimu_number((double)ui_layout_x());
}

static Value fn_ui_layout_y(int argc, Value* args) {
    (void)argc; (void)args;
    return hajimu_number((double)ui_layout_y());
}

/* ── カラーヘルパー ─────────────────────────────────────*/
/* 返値: "r,g,b,a" の CSV 文字列 */
static Value fn_ui_btn_color(int argc, Value* args) {
    NEED(1);
    float r, g, b, a;
    ui_button_color(INT_ARG(0), &r, &g, &b, &a);
    char buf[64];
    snprintf(buf, sizeof(buf), "%.3f,%.3f,%.3f,%.3f", r, g, b, a);
    return hajimu_string(buf);
}

/* 返値: "r,g,b" の CSV 文字列 */
static Value fn_ui_hp_color(int argc, Value* args) {
    NEED(1);
    float r, g, b;
    ui_hp_color(NUM(0), &r, &g, &b);
    char buf[48];
    snprintf(buf, sizeof(buf), "%.3f,%.3f,%.3f", r, g, b);
    return hajimu_string(buf);
}

/* ── 追加ウィジェット ────────────────────────────────────*/
static Value fn_ui_progress(int argc, Value* args) {
    NEED(6);
    return hajimu_number((double)ui_progress(
        INT_ARG(0), NUM(1), NUM(2), NUM(3), NUM(4), NUM(5)));
}

static Value fn_ui_radio(int argc, Value* args) {
    NEED(7);
    return hajimu_bool(ui_radio(
        INT_ARG(0), INT_ARG(1),
        NUM(2), NUM(3), NUM(4), NUM(5), BOOL_(6)));
}

static Value fn_ui_toggle(int argc, Value* args) {
    NEED(6);
    return hajimu_bool(ui_toggle(
        INT_ARG(0), NUM(1), NUM(2), NUM(3), NUM(4), BOOL_(5)));
}

/* ── v1.2.0 追加ウィジェット ─────────────────────────────*/
static Value fn_ui_dropdown(int argc, Value* args) {
    /* 引数: id, x, y, w, h, initial → 選択中インデックスを返す
     * items は jp 側で管理; C側はインデックスと開閉状態のみ */
    NEED(6);
    int id = INT_ARG(0);
    /* items はゲーム側で描画するため NULLを渡す */
    return hajimu_number(ui_dropdown(id, NUM(1), NUM(2), NUM(3), NUM(4),
                                     NULL, argc >= 7 ? INT_ARG(6) : 0, INT_ARG(5)));
}
static Value fn_ui_dropdown_open(int argc, Value* args) {
    NEED(1);
    return hajimu_bool(ui_dropdown_open(INT_ARG(0)));
}
static Value fn_ui_spinner(int argc, Value* args) {
    /* id, x, y, w, h, val, min, max, step */
    NEED(9);
    return hajimu_number(ui_spinner(INT_ARG(0),
                                    NUM(1), NUM(2), NUM(3), NUM(4),
                                    NUM(5), NUM(6), NUM(7), NUM(8)));
}
static Value fn_ui_tab(int argc, Value* args) {
    /* id, group_id, x, y, w, h, initial */
    NEED(7);
    return hajimu_bool(ui_tab(INT_ARG(0), INT_ARG(1),
                               NUM(2), NUM(3), NUM(4), NUM(5), BOOL_(6)));
}
static Value fn_ui_tab_selected(int argc, Value* args) {
    NEED(1);
    return hajimu_number(ui_tab_selected(INT_ARG(0)));
}

/* ── プラグインテーブル ─────────────────────────────────*/
/* 分割ペインはレンダラーを所有しない。他のペインの返した矩形もそのまま入力できる。 */
static Value pane_rect_value(UIPaneRect r) {
    Value list = hajimu_array();
    hajimu_array_push(&list, hajimu_number(r.x)); hajimu_array_push(&list, hajimu_number(r.y));
    hajimu_array_push(&list, hajimu_number(r.w)); hajimu_array_push(&list, hajimu_number(r.h));
    return list;
}
static bool pane_id(Value v) {
    return v.type == VALUE_NUMBER && v.number >= 1 && v.number <= INT_MAX && floor(v.number) == v.number;
}
static Value pane_call(int argc, Value *args, bool interactive) {
    if (argc != (interactive ? 7 : 6)) return hajimu_null();
    int id = 0;
    if (interactive) {
        if (!pane_id(args[0])) return hajimu_null();
        id = (int)args[0].number;
        ++args;
    }
    Value rect = args[0], axis = args[1];
    if (rect.type != VALUE_ARRAY || rect.array.length != 4 || !rect.array.elements ||
        axis.type != VALUE_STRING || !axis.string.data || axis.string.byte_length != 6) goto invalid;
    bool vertical;
    if (!memcmp(axis.string.data, "左右", 6)) vertical = false;
    else if (!memcmp(axis.string.data, "上下", 6)) vertical = true;
    else goto invalid;
    double r[4];
    for (int i = 0; i < 4; ++i) {
        if (rect.array.elements[i].type != VALUE_NUMBER || args[i+2].type != VALUE_NUMBER) goto invalid;
        r[i] = rect.array.elements[i].number;
    }
    UIPaneRect p = {r[0],r[1],r[2],r[3]};
    UIPaneSplit result;
    double pos=args[2].number, a=args[3].number, b=args[4].number, bar=args[5].number;
    bool ok = interactive ? ui_pane_update(id,p,vertical,pos,a,b,bar,&result) :
                            ui_pane_layout(p,vertical,pos,a,b,bar,&result);
    if (!ok) goto invalid;
    Value out = hajimu_array();
    hajimu_array_push(&out, pane_rect_value(result.first));
    hajimu_array_push(&out, pane_rect_value(result.grip));
    hajimu_array_push(&out, pane_rect_value(result.second));
    hajimu_array_push(&out, hajimu_number(result.position));
    hajimu_array_push(&out, hajimu_bool(result.dragging));
    return out;
invalid:
    if (interactive) ui_pane_cancel(id);
    return hajimu_null();
}
static Value fn_pane_layout(int argc, Value* args) { return pane_call(argc,args,false); }
static Value fn_pane_update(int argc, Value* args) { return pane_call(argc,args,true); }
static Value fn_pane_cancel(int argc, Value* args) {
    return hajimu_bool(argc == 1 && pane_id(args[0]) && ui_pane_cancel((int)args[0].number));
}

static HajimuPluginFunc funcs[] = {
    { "UI分割配置", fn_pane_layout, 6, 6 },
    { "UI分割操作", fn_pane_update, 7, 7 },
    { "UI分割取消", fn_pane_cancel, 1, 1 },
    /* 初期化・更新 */
    { "UI初期化",         fn_ui_init,          0, 0 },
    { "UI更新",           fn_ui_update,        5, 5 },
    /* ヒットテスト */
    { "UIホバー",         fn_ui_hover,         4, 4 },
    { "UIクリック",       fn_ui_click,         4, 4 },
    { "UI離した",         fn_ui_release,       4, 4 },
    { "UI押下中",         fn_ui_held,          4, 4 },
    /* ウィジェット */
    { "UIボタン",         fn_ui_button,        5, 5 },
    { "UIチェックボックス", fn_ui_checkbox,    6, 6 },
    { "UIスライダー",     fn_ui_slider,        6, 6 },
    { "UIスクロール",     fn_ui_scroll,        7, 7 },
    /* テキスト */
    { "UIテキスト入力",   fn_ui_text_field,    4, 4 },
    { "UIテキストクリア", fn_ui_text_clear,    1, 1 },
    /* レイアウト */
    { "UIレイアウト開始", fn_ui_layout_begin,  4, 4 },
    { "UI次行",           fn_ui_layout_next_row, 1, 1 },
    { "UIカーソルX",      fn_ui_layout_x,      0, 0 },
    { "UIカーソルY",      fn_ui_layout_y,      0, 0 },
    /* カラー */
    { "UIボタン色",       fn_ui_btn_color,     1, 1 },
    { "UIHPバー色",       fn_ui_hp_color,      1, 1 },
    /* 追加ウィジェット */
    { "UIプログレス",     fn_ui_progress,      6, 6 },
    { "UIラジオ",         fn_ui_radio,         7, 7 },
    { "UIトグル",         fn_ui_toggle,        6, 6 },
    /* v1.2.0 */
    { "UIドロップダウン",     fn_ui_dropdown,      6, 7 },
    { "UIドロップダウン開閉", fn_ui_dropdown_open, 1, 1 },
    { "UIスピナー",           fn_ui_spinner,       9, 9 },
    { "UIタブ",               fn_ui_tab,           7, 7 },
    { "UIタブ選択",           fn_ui_tab_selected,  1, 1 },
};

HAJIMU_PLUGIN_ABI_EXPORT()

HAJIMU_PLUGIN_EXPORT HajimuPluginInfo* hajimu_plugin_init(void) {
    static HajimuPluginInfo info = {
        .name           = "engine_ui",
        .version        = "1.2.1",
        .functions      = funcs,
        .function_count = sizeof(funcs) / sizeof(funcs[0]),
    };
    return &info;
}
