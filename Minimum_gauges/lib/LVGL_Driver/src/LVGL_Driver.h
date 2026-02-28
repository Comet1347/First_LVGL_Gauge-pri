#ifndef LVGL_DRIVER_H
#define LVGL_DRIVER_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// LVGL flush callback
void lvgl_flush_callback(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);

// Initialize LVGL
void lvgl_init(void);

#ifdef __cplusplus
}
#endif

#endif // LVGL_DRIVER_H
