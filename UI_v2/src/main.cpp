// main.cpp
#include <Arduino.h>
#include "init_helper_ELYOS.h"

#include "CAN_TWAI.h"
#include "map_canvas.h"
#include "assets_control.h"

/* -------------- Setup & Loop -------------- */
void setup()
{
    lcd_mutex = xSemaphoreCreateMutex();
    configASSERT(lcd_mutex);

    //Serial.begin(115200);
    delay(200);

    elyos_display_init();
    elyos_lvgl_init();
    //elyos_touch_init();
    elyos_backlight_init(40);

    ui_init();

    CAN_init();

    map_canvas_init();
    map_default_init();

    xTaskCreatePinnedToCore(lvgl_task, "lvgl", 8192, NULL, 6, NULL, 1);
    xTaskCreatePinnedToCore(can_rx_task, "can", 4096, NULL, 5, NULL, 1);

    xTaskCreatePinnedToCore(assets_25ms_task, "assets_25", 4096, NULL,4, NULL, 1);
    xTaskCreatePinnedToCore(assets_100ms_task, "assets_100", 4096, NULL, 3, NULL, 1);
    xTaskCreatePinnedToCore(dynamic_brightness_task, "dynamic_brightness_task", 4096, NULL, 3, NULL, 1);
    
    lv_timer_create(map_render_cb, MAP_REFRESH_MS, NULL);
} 

void loop()
{
    //hi
}
