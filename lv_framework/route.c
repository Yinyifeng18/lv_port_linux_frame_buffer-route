#include "route.h"
#include "lvf.h"

#include "lvgl/lvgl.h"
#include <stdio.h>
#include <stdlib.h>

#include "lv_view_main.h"
#include "lv_view_menu.h"

lvf_route_t lvf_routes[] = {
    {
        .path = "/main",
        .v    = &main_view,
    },
    {
        .path = "/main/menu",
        .v    = &menu_view,
    },
    {
        NULL,
    }
};