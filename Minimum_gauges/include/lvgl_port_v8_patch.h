#ifndef LVGL_PORT_V8_PATCH_H
#define LVGL_PORT_V8_PATCH_H

// Provide missing macros
#define ESP_PANEL_CHECK_FALSE_RET(cond, ret, msg) do { if (!(cond)) { return ret; } } while(0)
#define ESP_PANEL_CHECK_NULL_RET(ptr, ret, msg) do { if ((ptr) == NULL) { return ret; } } while(0)
#define ESP_PANEL_CHECK_ERR_RET(func, ret, msg) do { if ((func) != ESP_OK) { return ret; } } while(0)

// Provide missing definitions
#ifndef ESP_PANEL_LCD_WIDTH
#define ESP_PANEL_LCD_WIDTH 480
#endif

#ifndef ESP_PANEL_LCD_HEIGHT
#define ESP_PANEL_LCD_HEIGHT 480
#endif

// Dummy definitions for missing types
//#define ESP_PANEL_BUS_TYPE_RGB 1
class ESP_PanelTouch {};

#endif