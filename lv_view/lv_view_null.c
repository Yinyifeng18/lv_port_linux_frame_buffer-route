/*
 * lv_view_null.c
 *
 *  Created on: 2020年7月24日
 *      Author: Administrator
 */
#include "lv_view_null.h"
#include <stdio.h>
#include <stdlib.h>
//#include "event.h"


static void created(struct lvf_view_ins *vi);
static void destroyed(struct lvf_view_ins *vi);


/*********************事件****************************/
lvf_view_t null_view = {
    .created        = created,
    .before_mount   = NULL,
    .mounted        = NULL,
    .unmounted      = NULL,
    .before_destroy = NULL,
    .destroyed      = destroyed,
};


static void created(struct lvf_view_ins *vi)
{
    lv_obj_create(vi->o);
}

static void destroyed(struct lvf_view_ins *vi)
{

}

