/*****************************************************************************
  | File        :   LVGL_Driver.c
  
  | help        : 
    The provided LVGL library file must be installed first
******************************************************************************/
/*****************************************************************************
  | File        :   LVGL_Driver.cpp
******************************************************************************/
#include <Arduino.h>
#include "LVGL_Driver.h"
#include "Display_ST7701.h"

// Buffer for LVGL
#define LVGL_BUFFER_SIZE (ESP_PANEL_LCD_WIDTH * ESP_PANEL_LCD_HEIGHT)
//static lv_color_t buf1[LVGL_BUFFER_SIZE];
//static lv_color_t buf2[LVGL_BUFFER_SIZE];
static lv_color_t *buf1;
static lv_color_t *buf2;

// LVGL flush callback - sends rendered area to display
void lvgl_flush_callback(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p) {
static int flush_count = 0;
    flush_count++;
    
    // Print first few flushes
    if (flush_count <= 5) {
        Serial.print("FLUSH #");
        Serial.print(flush_count);
        Serial.print(" area: ");
        Serial.print(area->x1); Serial.print(",");
        Serial.print(area->y1); Serial.print(" to ");
        Serial.print(area->x2); Serial.print(",");
        Serial.println(area->y2);
    }

    lcd_add_window(
        area->x1,  // Xstart
        area->x2,  // Xend
        area->y1,  // Ystart
        area->y2,  // Yend
        (uint8_t*)color_p
    );
    // Tell LVGL we're done
    lv_disp_flush_ready(disp_drv);
     // ========================================
    Serial.println("Allocating LVGL buffers...");
    
    // Calculate buffer size (full screen)
    int buffer_size = ESP_PANEL_LCD_WIDTH * ESP_PANEL_LCD_HEIGHT;
    
    // Try PSRAM first
    buf1 = (lv_color_t*)ps_malloc(buffer_size * sizeof(lv_color_t));
    buf2 = (lv_color_t*)ps_malloc(buffer_size * sizeof(lv_color_t));
    
    // If PSRAM fails, fall back to normal RAM
    if (buf1 == NULL || buf2 == NULL) {
        Serial.println("PSRAM allocation failed, using internal RAM");
        buf1 = (lv_color_t*)malloc(buffer_size * sizeof(lv_color_t));
        buf2 = (lv_color_t*)malloc(buffer_size * sizeof(lv_color_t));
    }
    
    if (buf1 == NULL || buf2 == NULL) {
        Serial.println("FATAL: Could not allocate LVGL buffers!");
        return;
    }
    Serial.println("Buffers allocated successfully");
    // ========================================
    
    // Initialize display buffer
    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, buffer_size);
}

// Initialize LVGL
void lvgl_init(void) {
    Serial.println("LVGL init: starting");
    lv_init();
    Serial.println("LVGL core initialized");

 // Calculate buffer size
    int buffer_size = ESP_PANEL_LCD_WIDTH * ESP_PANEL_LCD_HEIGHT;
    Serial.print("Buffer size: ");
    Serial.println(buffer_size);
    
    Serial.println("Allocating buf1...");
    buf1 = (lv_color_t*)ps_malloc(buffer_size * sizeof(lv_color_t));
    Serial.print("buf1 = ");
    Serial.println((uint32_t)buf1, HEX);
    
    Serial.println("Allocating buf2...");
    buf2 = (lv_color_t*)ps_malloc(buffer_size * sizeof(lv_color_t));
    Serial.print("buf2 = ");
    Serial.println((uint32_t)buf2, HEX);
    
    if (buf1 == NULL || buf2 == NULL) {
        Serial.println("PSRAM failed, trying internal RAM...");
        buf1 = (lv_color_t*)malloc(buffer_size * sizeof(lv_color_t));
        buf2 = (lv_color_t*)malloc(buffer_size * sizeof(lv_color_t));
        Serial.print("buf1 (internal) = ");
        Serial.println((uint32_t)buf1, HEX);
        Serial.print("buf2 (internal) = ");
        Serial.println((uint32_t)buf2, HEX);
    }
    
    if (buf1 == NULL || buf2 == NULL) {
        Serial.println("FATAL: Could not allocate LVGL buffers!");
        return;
    }
    Serial.println("Buffers allocated successfully");

    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, LVGL_BUFFER_SIZE);
    
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    
    disp_drv.hor_res = ESP_PANEL_LCD_WIDTH;
    disp_drv.ver_res = ESP_PANEL_LCD_HEIGHT;
    disp_drv.draw_buf = &draw_buf;
    disp_drv.flush_cb = lvgl_flush_callback;
    
    lv_disp_drv_register(&disp_drv);
    Serial.println("LVGL display driver registered");
}