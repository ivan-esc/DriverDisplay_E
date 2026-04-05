// main.cpp
#include <Arduino.h>
#include "init_helper_ELYOS.h"

#include "CAN_TWAI.h"
#include "map_canvas.h"
#include "assets_control.h"

// SemaphoreHandle_t lcd_mutex;

/* -------------- Serial parsing (adds arrowpx and perspective and track switching) -------------- */
void check_serial_commands()
{
    if (!Serial) return;
    if (!Serial.available()) return;
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;

    // direct track name / track <name>
    if (line.equals("fortaleza") || line.equals("track fortaleza")) {
        set_active_track(&TRACK_FORTALEZA);
        Serial.println("active track: fortaleza");
        return;
    }
    if (line.equals("speedway") || line.equals("track speedway")) {
        set_active_track(&TRACK_SPEEDWAY);
        Serial.println("active track: speedway");
        return;
    }

    if (line.startsWith("zoom ")) {
        int v = line.substring(5).toInt();
        if (v < 0) v = 0; if (v > 255) v = 255;
        set_zoom((uint8_t)v);
        Serial.printf("zoom %d\n", v);
        return;
    }

    if (line.startsWith("coords ")) {
        String arg = line.substring(7);
        int comma = arg.indexOf(',');
        if (comma > 0) {
            double lat = arg.substring(0, comma).toFloat();
            double lon = arg.substring(comma + 1).toFloat();
            set_coords_from_latlon(lat, lon);
            Serial.printf("coords command: %f,%f\n", lat, lon);
        } else Serial.println("coords syntax error");
        return;
    }

    if (line.startsWith("heading ")) {
        int deg = line.substring(8).toInt();
        deg = ((deg % 360) + 360) % 360;
        set_heading(deg);
        Serial.printf("heading set %d\n", deg);
        return;
    }

    if (line.startsWith("arrowpx ")) {
        int v = line.substring(8).toInt();
        if (v < 5) v = 5; if (v > 50) v = 50;
        set_arrow_pixels(v);
        return;
    }

    if (line.startsWith("perspective ")) {
        int v = line.substring(12).toInt();
        if (v < 0) v = 0; if (v > (int)MAX_PERSPECTIVE_DEG) v = (int)MAX_PERSPECTIVE_DEG;
        set_perspective_angle(v);
        Serial.printf("perspective set %d\n", v);
        return;
    }

    Serial.printf("Unknown: %s\n", line.c_str());
}


/* -------------- Setup & Loop -------------- */
void setup()
{
    // lcd_mutex = xSemaphoreCreateMutex();
    // configASSERT(lcd_mutex);

    Serial.begin(115200);
    delay(200);

    elyos_display_init();
    elyos_lvgl_init();
    //elyos_touch_init();
    elyos_backlight_init(255);

    ui_init();

    //CAN_init();

    map_canvas_init();
    map_default_init();

    xTaskCreatePinnedToCore(lvgl_task, "lvgl", 8192, NULL, 6, NULL, 1);
    //xTaskCreatePinnedToCore(can_rx_task, "can", 4096, NULL, 5, NULL, 1);

    //xTaskCreatePinnedToCore(assets_25ms_task, "assets_25", 4096, NULL,4, NULL, 1);
    //xTaskCreatePinnedToCore(assets_100ms_task, "assets_100", 4096, NULL, 3, NULL, 1);
    xTaskCreatePinnedToCore(dynamic_brightness_task, "dynamic_brightness_task", 4096, NULL, 3, NULL, 1);
    
    lv_timer_create(map_render_cb, MAP_REFRESH_MS, NULL);
} 

void loop()
{
    //hi
    check_serial_commands();
}
