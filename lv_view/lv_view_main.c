/*
 * lv_view_null.c
 *
 *  Created on: 2020年7月24日
 *      Author: Administrator
 */
#include "lv_view_main.h"
#include "lvf_router.h"
#include "lvgl/lvgl.h"
#include <stdio.h>
#include <stdlib.h>
//#include "event.h"

static void created(struct lvf_view_ins *vi);
static void destroyed(struct lvf_view_ins *vi);

static void goto_second_btn_event_cb(lv_event_t *e)
{
    lvf_router_push("/main/menu", NULL);
}

/*********************事件****************************/
lvf_view_t main_view = {
    .created        = created,
    .before_mount   = NULL,
    .mounted        = NULL,
    .unmounted      = NULL,
    .before_destroy = NULL,
    .destroyed      = destroyed,
};

static void created(struct lvf_view_ins *vi)
{
    // 创建背景容器
    lv_obj_t *container = lv_obj_create(vi->o);
    lv_obj_set_size(container, LV_PCT(100), LV_PCT(100));
    lv_obj_center(container);
    
    // 创建标题
    lv_obj_t *title = lv_label_create(container);
    lv_label_set_text(title, "Main");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 创建跳转按钮
    lv_obj_t *goto_btn = lv_btn_create(container);
    lv_obj_set_size(goto_btn, 150, 50);
    lv_obj_align(goto_btn, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(goto_btn, goto_second_btn_event_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *goto_label = lv_label_create(goto_btn);
    lv_label_set_text(goto_label, "Jump to second");
}

static void destroyed(struct lvf_view_ins *vi)
{

}