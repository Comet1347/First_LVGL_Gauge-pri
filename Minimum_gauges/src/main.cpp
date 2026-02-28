#include <Arduino.h>
#include <GaugeMinimal.h>
#include "LVGL_Driver.h"
#include "display_ST7701.h"
#include "fonts/ubuntu_24.h"
#include "fonts/ubuntu_60.h"
#include "fonts/ubuntu_100.h"
#include "fonts/font_awesome_icons_small.h"
#include "splash_0.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>
#include <Wire.h>

// ============================================
// GAUGE SELECTION - UNCOMMENT ONLY ONE
// ============================================
   #define GAUGE_OIL_PRESSURE
// #define GAUGE_WATER_TEMP
// #define GAUGE_BATTERY_VOLTAGE
// #define GAUGE_FUEL_LEVEL
//   #define GAUGE_CLOCK

// ============================================
// COMMON DATA STRUCTURES
// ============================================
Preferences prefs;

typedef struct struct_time_date {
  uint8_t flag;
  uint8_t time_hour;
  uint8_t time_minute;
  uint8_t date_day;
  uint8_t date_month;
  uint16_t date_year;
} struct_time_date;

typedef struct struct_levels {
  uint8_t flag;
  float battery_volts;
  int8_t water_temp;
} struct_levels;

typedef struct struct_oil_press {
   uint8_t flag;
   int8_t oil_press;
} struct_oil_press;

struct_time_date TimeDateData;
struct_levels LevelsData;
struct_buttons ButtonData;
struct_oil_press OilPressData;

// Global flags
volatile bool data_ready = false;
volatile bool time_ready = false;
volatile bool oil_ready = false;
volatile bool button_pressed = false;

// ============================================
// SCREENS (common)
// ============================================
lv_obj_t *startup_scr;
lv_obj_t *daily_scr;
lv_obj_t *dimmer;

// ============================================
// GAUGE-SPECIFIC GLOBALS
// ============================================

   // ----------OIL PRESSURE GAUGE ----------
#if defined(GAUGE_OIL_PRESSURE)
    #define OIL_SYMBOL "\xEF\x98\x93"
    #define GAUGE_MIN 0
    #define GAUGE_MAX 120
    #define GAUGE_UNIT "psi"
    
    lv_obj_t *oil_meter;
    lv_meter_indicator_t *oil_indic;
    lv_obj_t *oil_icon;
    lv_obj_t *oil_label;
    // ---------- WATER TEMP GAUGE ----------
#elif defined(GAUGE_WATER_TEMP)
    #define WATER_SYMBOL "\xEF\x98\x94"
    #define GAUGE_MIN 0
    #define GAUGE_MAX 160
    #define GAUGE_UNIT "°C"
    
    lv_obj_t *water_meter;
    lv_meter_indicator_t *water_indic;
    lv_obj_t *water_icon;
    lv_obj_t *water_label;

// ---------- BATTERY VOLTAGE GAUGE ----------
#elif defined(GAUGE_BATTERY_VOLTAGE)
    #define BATTERY_SYMBOL "\xEF\x97\x9F"
    #define GAUGE_MIN 10.0
    #define GAUGE_MAX 16.0
    #define GAUGE_UNIT "V"
    
    lv_obj_t *battery_arc;
    lv_obj_t *battery_icon;
    lv_obj_t *battery_label;

// ---------- FUEL LEVEL GAUGE ----------
#elif defined(GAUGE_FUEL_LEVEL)
    #define FUEL_SYMBOL "\xEF\x81\xBA"
    #define GAUGE_MIN 0
    #define GAUGE_MAX 100
    #define GAUGE_UNIT "%"
    
    lv_obj_t *fuel_meter;
    lv_meter_indicator_t *fuel_indic;
    lv_obj_t *fuel_icon;
    lv_obj_t *fuel_label;

// ---------- CLOCK GAUGE ----------
#elif defined(GAUGE_CLOCK)
    lv_obj_t *time_label;
    lv_obj_t *date_label;
#endif

// ============================================
// COMMON FUNCTIONS
// ============================================
void scr_init() {
    Serial.println("Starting lcd_init()");
    lcd_init();
    Serial.println("LCD init done");
    
    Serial.println("Starting lvgl_init()");
    lvgl_init();
    Serial.println("LVGL init done");
    
    startup_scr = lv_scr_act();
    lv_obj_set_style_bg_color(startup_scr, lv_color_make(0,0,0), 0);
    lv_obj_set_style_bg_opa(startup_scr, LV_OPA_COVER, 0);
    
    daily_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(daily_scr, lv_color_make(0,0,0), 0);
    Serial.println("Screen objects created");
}

void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
    switch (incomingData[0]) {
        case 0x01:
            memcpy(&LevelsData, incomingData, sizeof(LevelsData));
            data_ready = true;
            break;
        case 0x02:
            memcpy(&OilPressData, incomingData, sizeof(OilPressData));
            oil_ready = true;
            break;
        case 0x03:
            memcpy(&TimeDateData, incomingData, sizeof(TimeDateData));
            time_ready = true;
            break;
        case 0x04:
            memcpy(&ButtonData, incomingData, sizeof(ButtonData));
            button_pressed = true;
            break;
    }
}

void wifi_init() {
    WiFi.mode(WIFI_STA);
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return;
    }
    esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
}

// ============================================
// GAUGE-SPECIFIC UI CREATION
// ============================================
#if defined(GAUGE_OIL_PRESSURE)
void create_gauge_ui() {
    Serial.println("Creating oil meter...");
    delay(2000);
    lv_task_handler();
    lv_refr_now(NULL);
    
    oil_meter = lv_meter_create(daily_scr);
    if (oil_meter == NULL) {
        Serial.println("ERROR: Failed to create oil meter!");
        delay(2000);
        return;
    }
    Serial.println("Oil meter created");
    delay(2000);
    
    lv_obj_set_size(oil_meter, 440, 440);
    lv_obj_center(oil_meter);
    
    lv_meter_scale_t *scale = lv_meter_add_scale(oil_meter);
    if (scale == NULL) {
        Serial.println("ERROR: Failed to add scale!");
        delay(2000);
        return;
    }
    
    lv_meter_set_scale_ticks(oil_meter, scale, 41, 2, 10, lv_palette_main(LV_PALETTE_GREY));
    lv_meter_set_scale_major_ticks(oil_meter, scale, 8, 4, 15, lv_color_make(255,255,255), 10);
    lv_meter_set_scale_range(oil_meter, scale, GAUGE_MIN, GAUGE_MAX, 270, 135);
    
    oil_indic = lv_meter_add_needle_line(oil_meter, scale, 4, lv_palette_main(LV_PALETTE_RED), -10);
    if (oil_indic == NULL) {
        Serial.println("ERROR: Failed to add needle!");
        delay(2000);
        return;
    }
    
    oil_icon = lv_label_create(daily_scr);
    if (oil_icon == NULL) {
        Serial.println("ERROR: Failed to create icon!");
        delay(2000);
        return;
    }
    lv_label_set_text(oil_icon, OIL_SYMBOL);
    lv_obj_set_style_text_font(oil_icon, &font_awesome_icons_small, 0);
    lv_obj_align(oil_icon, LV_ALIGN_CENTER, -150, 100);
    
    oil_label = lv_label_create(daily_scr);
    if (oil_label == NULL) {
        Serial.println("ERROR: Failed to create label!");
        delay(2000);
        return;
    }
    lv_label_set_text(oil_label, "--- psi");
    lv_obj_align(oil_label, LV_ALIGN_CENTER, -150, 150);
    
    Serial.println("Oil gauge UI complete"); 
    delay(2000);

// } else {
//     Serial.println("ERROR: Wrong screen active!");
//     delay(2000);
    // Force a bright white rectangle
    // lv_obj_t *test = lv_label_create(daily_scr);
    // lv_label_set_text(test, "TEST");
    // lv_obj_set_style_text_color(test, lv_color_make(255,255,255), 0);
    // lv_obj_set_style_text_font(test, &ubuntu_60, 0);
    // lv_obj_center(test);
    }


void update_gauge_value() {
    if (OilPressData.oil_press >= 0) {
        lv_meter_set_indicator_value(oil_meter, oil_indic, OilPressData.oil_press);
        
        char buf[16];
        snprintf(buf, sizeof(buf), "%d %s", OilPressData.oil_press, GAUGE_UNIT);
        lv_label_set_text(oil_label, buf);
    }
    
}


// ---------- WATER TEMP GAUGE ----------
#elif defined(GAUGE_WATER_TEMP)
void create_gauge_ui() {
    water_meter = lv_meter_create(daily_scr);
    lv_obj_set_size(water_meter, 440, 440);
    lv_obj_center(water_meter);
    
    lv_meter_scale_t *scale = lv_meter_add_scale(water_meter);
    lv_meter_set_scale_ticks(water_meter, scale, 41, 2, 10, lv_palette_main(LV_PALETTE_GREY));
    lv_meter_set_scale_major_ticks(water_meter, scale, 8, 4, 15, lv_color_make(255,255,255), 10);
    lv_meter_set_scale_range(water_meter, scale, GAUGE_MIN, GAUGE_MAX, 270, 135);
    
    water_indic = lv_meter_add_needle_line(water_meter, scale, 4, lv_palette_main(LV_PALETTE_BLUE), -10);
    
    water_icon = lv_label_create(daily_scr);
    lv_label_set_text(water_icon, WATER_SYMBOL);
    lv_obj_set_style_text_font(water_icon, &font_awesome_icons_small, 0);
    lv_obj_align(water_icon, LV_ALIGN_CENTER, 150, 100);
    
    water_label = lv_label_create(daily_scr);
    lv_label_set_text(water_label, "--- °C");
    lv_obj_align(water_label, LV_ALIGN_CENTER, 150, 150);
}

void update_gauge_value() {
    if (LevelsData.water_temp >= 0) {
        lv_meter_set_indicator_value(water_meter, water_indic, LevelsData.water_temp);
        
        char buf[16];
        snprintf(buf, sizeof(buf), "%d %s", LevelsData.water_temp, GAUGE_UNIT);
        lv_label_set_text(water_label, buf);
    }
}


// ---------- BATTERY VOLTAGE GAUGE ----------
#elif defined(GAUGE_BATTERY_VOLTAGE)
void create_gauge_ui() {
    battery_arc = lv_arc_create(daily_scr);
    lv_obj_set_size(battery_arc, 400, 400);
    lv_arc_set_rotation(battery_arc, 135);
    lv_arc_set_bg_angles(battery_arc, 0, 270);
    lv_arc_set_range(battery_arc, (int)(GAUGE_MIN*10), (int)(GAUGE_MAX*10));
    lv_obj_center(battery_arc);
    
    lv_obj_set_style_arc_color(battery_arc, lv_palette_main(LV_PALETTE_GREEN), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(battery_arc, 10, LV_PART_MAIN);
    lv_obj_set_style_arc_width(battery_arc, 10, LV_PART_INDICATOR);
    lv_obj_remove_style(battery_arc, NULL, LV_PART_KNOB);
    
    battery_icon = lv_label_create(daily_scr);
    lv_label_set_text(battery_icon, BATTERY_SYMBOL);
    lv_obj_set_style_text_font(battery_icon, &font_awesome_icons_small, 0);
    lv_obj_align(battery_icon, LV_ALIGN_CENTER, 0, -50);
    
    battery_label = lv_label_create(daily_scr);
    lv_label_set_text(battery_label, "--.- V");
    lv_obj_align(battery_label, LV_ALIGN_CENTER, 0, 50);
}

void update_gauge_value() {
    if (LevelsData.battery_volts > 0) {
        lv_arc_set_value(battery_arc, (int)(LevelsData.battery_volts * 10));
        
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f %s", LevelsData.battery_volts, GAUGE_UNIT);
        lv_label_set_text(battery_label, buf);
    }
}


// ---------- FUEL LEVEL GAUGE ----------
#elif defined(GAUGE_FUEL_LEVEL)
void create_gauge_ui() {
    fuel_meter = lv_meter_create(daily_scr);
    lv_obj_set_size(fuel_meter, 440, 440);
    lv_obj_center(fuel_meter);
    
    lv_meter_scale_t *scale = lv_meter_add_scale(fuel_meter);
    lv_meter_set_scale_ticks(fuel_meter, scale, 41, 2, 10, lv_palette_main(LV_PALETTE_GREY));
    lv_meter_set_scale_major_ticks(fuel_meter, scale, 5, 4, 15, lv_color_make(255,255,255), 10);
    lv_meter_set_scale_range(fuel_meter, scale, GAUGE_MIN, GAUGE_MAX, 270, 135);
    
    fuel_indic = lv_meter_add_needle_line(fuel_meter, scale, 4, lv_palette_main(LV_PALETTE_ORANGE), -10);
    
    fuel_icon = lv_label_create(daily_scr);
    lv_label_set_text(fuel_icon, FUEL_SYMBOL);
    lv_obj_set_style_text_font(fuel_icon, &font_awesome_icons_small, 0);
    lv_obj_align(fuel_icon, LV_ALIGN_CENTER, 0, -50);
    
    fuel_label = lv_label_create(daily_scr);
    lv_label_set_text(fuel_label, "--- %");
    lv_obj_align(fuel_label, LV_ALIGN_CENTER, 0, 50);
}

void update_gauge_value() {
    // This would need actual fuel level data structure
    // For now, placeholder
    static int test_value = 0;
    test_value = (test_value + 1) % 100;
    lv_meter_set_indicator_value(fuel_meter, fuel_indic, test_value);
    
    char buf[16];
    snprintf(buf, sizeof(buf), "%d %s", test_value, GAUGE_UNIT);
    lv_label_set_text(fuel_label, buf);
}

// ---------- CLOCK GAUGE ----------
#elif defined(GAUGE_CLOCK)
void create_gauge_ui() {
    static lv_style_t style_time;
    lv_style_init(&style_time);
    lv_style_set_text_font(&style_time, &ubuntu_60);
    lv_style_set_text_color(&style_time, lv_color_make(255,255,255));
    
    time_label = lv_label_create(daily_scr);
    lv_label_set_text(time_label, "--:--");
    lv_obj_add_style(time_label, &style_time, 0);
    lv_obj_center(time_label);
    
    date_label = lv_label_create(daily_scr);
    lv_label_set_text(date_label, "--- -- ----");
    lv_obj_set_style_text_font(date_label, &ubuntu_24, 0);
    lv_obj_align(date_label, LV_ALIGN_CENTER, 0, 70);
}

void update_gauge_value() {
    char time_buf[8];
    char date_buf[20];
    
    snprintf(time_buf, sizeof(time_buf), "%02d:%02d", 
             TimeDateData.time_hour, TimeDateData.time_minute);
    snprintf(date_buf, sizeof(date_buf), "%04d-%02d-%02d",
             TimeDateData.date_year, TimeDateData.date_month, TimeDateData.date_day);
    
    lv_label_set_text(time_label, time_buf);
    lv_label_set_text(date_label, date_buf);
}

#endif

// ============================================
// SETUP - ONLY ONE SETUP FUNCTION!
// ============================================
// ============================================
// SETUP FUNCTION - ALL CODE MUST BE INSIDE HERE
// ============================================
void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n\n=== GAUGE STARTING ===");
    
    scr_init();
    Serial.println("scr_init complete");
    delay(2000);
    
    // FORCE BACKLIGHT ON
    pinMode(LCD_BACKLIGHT_PIN, OUTPUT);
    digitalWrite(LCD_BACKLIGHT_PIN, HIGH);
    set_backlight(255);
    delay(5000);  // Wait 5 seconds
    // Then try PWM at different levels
for (int i = 0; i <= 255; i += 50) {
    ledcWrite(LCD_BACKLIGHT_PIN, i);
    Serial.print("PWM level: ");
    Serial.println(i);
    delay(2000);
    }
    wifi_init();
    create_gauge_ui();
    
    // LVGL TEST
    Serial.println("LVGL test...");
    lv_obj_t *test_label = lv_label_create(daily_scr);
    lv_label_set_text(test_label, "LVGL");
    lv_obj_set_style_text_color(test_label, lv_color_make(0,255,0), 0);
    lv_obj_set_style_text_font(test_label, &ubuntu_60, 0);
    lv_obj_align(test_label, LV_ALIGN_CENTER, 0, -100);
    lv_refr_now(NULL);
    Serial.println("LVGL test complete");

    // Load the screen
    lv_scr_load(daily_scr);
    
    // Check which screen is active - THIS MUST BE INSIDE setup!
    lv_obj_t *current = lv_scr_act();
    if (current == daily_scr) {
        Serial.println("Daily screen is active");
    } else {
        Serial.println("ERROR: Wrong screen active");
    }
    
    Serial.println("Setup complete");
   
}  // ← THIS BRACE CLOSES setup() - NOTHING AFTER IT!

void loop() {
    static int loop_count = 0;
    loop_count++;
    
    if (loop_count % 100 == 0) {
        Serial.print("Loop #");
        Serial.println(loop_count);
    }
    
    lv_timer_handler();
    
    if (data_ready || oil_ready) {
        update_gauge_value();
        data_ready = false;
        oil_ready = false;
    }
    
    delay(5);
    
}  // ← THIS BRACE CLOSES loop()