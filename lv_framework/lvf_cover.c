#include "lvf_cover.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LV_OBJX_NAME "lvf_cover"

static lv_style_t style_cover;
static lv_event_cb_t ancestor_event;


static void lvf_cover_event_cb(lv_event_t * e);
static void * lvf_cover_get_style(lv_obj_t * cont, uint32_t part);

void lvf_cover_init(void)
{
    lv_style_init(&style_cover);
}

lvf_cover_ins_t *lvf_cover_create(lv_obj_t *cont, lvf_cover_t *c)
{
    lvf_cover_ins_t *ci;
    
    ci = malloc(sizeof(*ci));
    if (NULL == ci) {
        return NULL;
    }
    memset(ci, 0, sizeof(*ci));

    ci->mounted = 0;

    ci->c = malloc(sizeof(*ci->c));
    if (NULL == ci->c) {
        free(ci);
        return NULL;
    }
    memset(ci->c, 0, sizeof(*ci->c));
    ci->c->created        = c->created;
    ci->c->before_mount   = c->before_mount;
    ci->c->mounted        = c->mounted;
    ci->c->unmounted      = c->unmounted;
    ci->c->before_destroy = c->before_destroy;
    ci->c->destroyed      = c->destroyed;

    ci->o = lv_obj_create(cont);
    lv_obj_set_user_data(ci->o, ci);
        
    //if (ancestor_event == NULL) {
    //    ancestor_event = lv_obj_get_event_cb(ci->o);
    //}
    lv_obj_add_event_cb(ci->o, lvf_cover_event_cb, LV_EVENT_ALL, ci);

    
    lv_obj_remove_style_all(ci->o);
    lv_obj_add_style(ci->o, &style_cover, 0);
    
    lv_obj_set_size(ci->o, lv_obj_get_width(cont), lv_obj_get_height(cont));
    lv_obj_clear_flag(ci->o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(ci->o, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(ci->o, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ci->o, LV_OBJ_FLAG_FLOATING);
    
    ci->zindex = 0;
    
    lv_obj_move_background(ci->o);

    if (ci->c->created) {
        ci->c->created(ci);
    }

    return ci;
}

void lvf_cover_destroy(lvf_cover_ins_t *ci)
{
    if (ci->c->before_destroy) {
        ci->c->before_destroy(ci);
    }

    lv_obj_del(ci->o);
    ci->o = NULL;

    if (ci->c->destroyed) {
        ci->c->destroyed(ci);
    }

    free(ci->c);
    free(ci);
}

void lvf_cover_mount(lvf_cover_ins_t *ci)
{
    if (ci->mounted) {
        return;
    }

    if (ci->c->before_mount) {
        ci->c->before_mount(ci);
    }

    lv_obj_clear_flag(ci->o, LV_OBJ_FLAG_HIDDEN);
    ci->mounted = 1;

    if (ci->c->mounted) {
        ci->c->mounted(ci);
    }
}

void lvf_cover_unmount(lvf_cover_ins_t *ci)
{
    if (!ci->mounted) {
        return;
    }

    lv_obj_add_flag(ci->o, LV_OBJ_FLAG_HIDDEN);
    ci->mounted = 0;

    if (ci->c->unmounted) {
        ci->c->unmounted(ci);
    }
}

void lvf_cover_set_zindex(lvf_cover_ins_t *ci, unsigned zindex)
{
    ci->zindex = zindex;

    lv_obj_t * parent = lv_obj_get_parent(ci->o);
    if (parent == NULL) return;

    // 获取子对象链表
    lv_obj_t * child = lv_obj_get_child(parent, -1); // 最后一个子对象
    lv_obj_t * target = NULL;
    
    // 找到正确的位置插入
    if (child != ci->o) {
        // 移动对象到正确位置
        lv_obj_move_to_index(ci->o, zindex);
    }
}

unsigned int lvf_cover_get_zindex(lvf_cover_ins_t *ci)
{
    return ci->zindex;
}

static void lvf_cover_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);
    lvf_cover_ins_t * ci = (lvf_cover_ins_t *)lv_obj_get_user_data(obj);
    
    #if 0
    if (code == LV_EVENT_GET_SELF_SIZE) {
        // 处理自大小事件
        if (ancestor_event) {
            ancestor_event(e);
        }
    }
    
    // 其他事件传递给祖先
    if (ancestor_event) {
        ancestor_event(e);
    }
    #endif
}