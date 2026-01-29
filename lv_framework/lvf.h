#ifndef LVF_H
#define LVF_H

#include "lvgl/lvgl.h"
#include "lvf_view.h"
#include "lvf_cover.h"
#include "lvf_router.h"

extern lvf_route_t lvf_routes[];

void lvf_init(void);

#endif /* LVF_H */