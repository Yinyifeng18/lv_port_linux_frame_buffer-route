/*
 * lv_view_second.c
 *
 *  Created on: 2026年1月28日
 *      Author: Lingma
 */
#include "lv_view_menu.h"
#include "lvf_router.h"
#include "lvgl/lvgl.h"
#include <stdio.h>
#include <stdlib.h>

static void created(struct lvf_view_ins *vi);
static void destroyed(struct lvf_view_ins *vi);

/*********************事件****************************/
lvf_view_t menu_view = {
    .created        = created,
    .before_mount   = NULL,
    .mounted        = NULL,
    .unmounted      = NULL,
    .before_destroy = NULL,
    .destroyed      = destroyed,
};

static void back_btn_event_cb(lv_event_t *e)
{
    lvf_router_back(NULL);
}

static void created(struct lvf_view_ins *vi)
{
    // 创建背景容器
    lv_obj_t *container = lv_obj_create(vi->o);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_center(container);
    
    // 创建标题
    lv_obj_t *title = lv_label_create(container);
    lv_label_set_text(title, "Second Page");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(container);
    lv_obj_set_size(back_btn, 120, 50);
    lv_obj_align(back_btn, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(back_btn, back_btn_event_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "Back Main Page");
}

static void destroyed(struct lvf_view_ins *vi)
{

}