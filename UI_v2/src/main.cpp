// main.cpp
#include <Arduino.h>
#include "init_helper_ELYOS.h"

#include "CAN_TWAI.h"
#include "map_canvas.h"
#include "assets_control.h"

void check_serial_commands()
{
    if (!Serial) return;
    if (!Serial.available()) return;

    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;

    line.toLowerCase();

    /* ================= MAP_SET_TRACK ================= */
    if (line.equals("fortaleza") || line.equals("track fortaleza")) {
        set_active_track(&TRACK_FORTALEZA);
        Serial.println("Active track: FORTALEZA");
        return;
    }

    if (line.equals("speedway") || line.equals("track speedway")) {
        set_active_track(&TRACK_SPEEDWAY);
        Serial.println("Active track: SPEEDWAY");
        return;
    }

    /* ================= MAP_SET_VIEW ================= */
    if (line.startsWith("view ")) {
        // syntax:
        // view <zoom> <perspective> <arrowpx>
        // example:
        // view 120 35 25

        String args = line.substring(5);
        int firstSpace = args.indexOf(' ');
        int secondSpace = args.indexOf(' ', firstSpace + 1);

        if (firstSpace > 0 && secondSpace > firstSpace) {
            int zoom = args.substring(0, firstSpace).toInt();
            int perspective = args.substring(firstSpace + 1, secondSpace).toInt();
            int arrowpx = args.substring(secondSpace + 1).toInt();

            if (zoom < 0) zoom = 0;
            if (zoom > 255) zoom = 255;

            if (perspective < 0) perspective = 0;
            if (perspective > (int)MAX_PERSPECTIVE_DEG)
                perspective = (int)MAX_PERSPECTIVE_DEG;

            if (arrowpx < 5) arrowpx = 5;
            if (arrowpx > 50) arrowpx = 50;

            set_zoom((uint8_t)zoom);
            //set_perspective_angle((uint8_t)perspective);
            set_arrow_pixels(arrowpx);

            Serial.printf("View set → zoom:%d perspective:%d arrow:%d\n",
                          zoom, perspective, arrowpx);
        }
        else {
            Serial.println("View syntax: view <zoom> <perspective> <arrowpx>");
        }
        return;
    }

    /* ================= MAP_SET_COORDS ================= */
    if (line.startsWith("coords ")) {
        // coords <lat>,<lon>
        String arg = line.substring(7);
        int comma = arg.indexOf(',');

        if (comma > 0) {
            double lat = arg.substring(0, comma).toDouble();
            double lon = arg.substring(comma + 1).toDouble();

            set_coords_from_latlon(lat, lon);

            Serial.printf("Coords set → %.7f , %.7f\n", lat, lon);
        } else {
            Serial.println("Coords syntax: coords <lat>,<lon>");
        }
        return;
    }

    /* ================= MAP_SET_HEADING ================= */
    if (line.startsWith("heading ")) {
        int deg = line.substring(8).toInt();
        deg = ((deg % 360) + 360) % 360;

        set_heading(deg);
        Serial.printf("Heading set → %d°\n", deg);
        return;
    }

    /* ================= Individual controls (optional convenience) ================= */

    if (line.startsWith("zoom ")) {
        int v = line.substring(5).toInt();
        if (v < 0) v = 0;
        if (v > 255) v = 255;

        set_zoom((uint8_t)v);
        Serial.printf("Zoom %d\n", v);
        return;
    }

    if (line.startsWith("perspective ")) {
        int v = line.substring(12).toInt();
        if (v < 0) v = 0;
        if (v > (int)MAX_PERSPECTIVE_DEG)
            v = (int)MAX_PERSPECTIVE_DEG;

        //set_perspective_angle(v);
        Serial.printf("Perspective %d\n", v);
        return;
    }

    if (line.startsWith("arrowpx ")) {
        int v = line.substring(8).toInt();
        if (v < 5) v = 5;
        if (v > 50) v = 50;

        set_arrow_pixels(v);
        Serial.printf("Arrow px %d\n", v);
        return;
    }

    Serial.printf("Unknown command: %s\n", line.c_str());
}


/* -------------- Setup & Loop -------------- */
void setup()
{
    Serial.begin(115200);
    delay(200);

    elyos_display_init();
    elyos_lvgl_init();
    //elyos_touch_init();
    elyos_backlight_init(250);

    ui_init();

    //CAN_init();

    map_canvas_init();
    map_default_init();

    xTaskCreatePinnedToCore(lvgl_task, "lvgl", 8192, NULL, 6, NULL, 1);
    //xTaskCreatePinnedToCore(can_rx_task, "can", 4096, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(assets_25ms_task, "assets_25", 4096, NULL,4, NULL, 1);
    xTaskCreatePinnedToCore(assets_100ms_task, "assets_100", 4096, NULL, 3, NULL, 1);

    lv_timer_create(map_render_cb, MAP_REFRESH_MS, NULL);

    //xTaskCreatePinnedToCore(map_render_task, "canvas", 4096, NULL, 2, NULL, 1);
}

void loop()
{
    check_serial_commands();
    // //check_serial_commands();
    // uint32_t now = millis();

    //  //LVGL Graphics Handling
    // static uint32_t last_lvgl_ms = 0;
    // if (now - last_lvgl_ms >= 5) {
    //     last_lvgl_ms = now;
    //     lv_timer_handler();
    // } 

    // static bool can_ui_updated = false;

    // if (can_ready && !can_ui_updated) {
    //     lv_label_set_text(ui_msgLabel, "CAN ready");
    //     can_ui_updated = true;
    // }

    // // ---------- CAN RX ----------
    // static uint32_t last_can_poll = 0;
    // if (now - last_can_poll >= 1) {   // poll every 10 ms
    //     last_can_poll = now;
    //     receive_TWAI_msg(&rx_msg);
    // }

    // //////////////// MAP RENDER REFRESH //////////////
    // if ((now - last_render_ms) >= MAP_REFRESH_MS) {
    //     last_render_ms = now;
        
    //     if (refresh_req && map_state == MAP_REFRESH_IDLE) {
    //         map_state = MAP_REFRESH_INIT;
    //         state_timer = now;
    //     }
    // }
    // // Handle the state machine
    // switch (map_state) {
    //     case MAP_REFRESH_INIT:
    //         init_map_transform_from_border_and_zoom();
    //         map_state = MAP_REFRESH_RENDER;
    //         break;
    //     case MAP_REFRESH_RENDER:
    //         if ((now - state_timer) >= 100) {
    //             render_map_frame();
    //             refresh_req = false;
    //             map_state = MAP_REFRESH_IDLE;            
    //         }
    //         break;
    //     case MAP_REFRESH_IDLE:
    //         // Do nothing
    //         break;
    // }

    // //////////////////////////////////////////////////
    // //////////////////////////////////////////////////
}
