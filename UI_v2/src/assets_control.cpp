#include "assets_control.h"

bool allow_widget_updates = false;
float rpm_to_vel_factor = rpm_to_kmh_k*wheelR;

DisplayData telemetry_data = {
    .current_amps    = 0.0,
    .latitude        = 0.0,
    .longitude       = 0.0,
    .orient_z        = 0.0f,
    .rpms            = 0,
    .velocity        = 0.0f,
    .laps            = 0,
    .units           = KMH,
};

// ================= TIME BASE =================
static uint32_t attempt_start_ms = 0;
static uint32_t lap_start_ms     = 0;
static uint8_t  last_laps        = 0;

void lvgl_task(void *arg){
    TickType_t last = xTaskGetTickCount();
    for (;;){
        lv_timer_handler();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(5));
    }
}

void assets_25ms_task(void *arg){
    TickType_t last = xTaskGetTickCount();
    for (;;){
        // ---------- Arc (velocity 0–100 → arc 0–99) ----------
        uint16_t v_rx = (uint16_t)(telemetry_data.velocity);
        uint16_t v = 2 * v_rx; //Scale x2, expected max velocity = 50km/h; Gauge Range 0-100 
        if (v > 100) v = 100;

        //Low pass for smoother animation
        static float arc_display = 0.0f;   // persistent displayed value
        arc_display += (v - arc_display) * 0.14f;
        lv_arc_set_value(ui_Arc1, (uint16_t)arc_display);

        lv_color_t c;
        if (v <= 50.0f) {
            c = lv_palette_main(LV_PALETTE_BLUE);
        } else if (v <= 80.0f) {
            uint8_t t = (uint8_t)((v - 50.0f) * 255.0f / 30.0f);
            c = lv_color_mix(lv_color_hex(0x952DF0),
                            lv_color_hex(0x1B75F8), t);
        } else {
            uint8_t t = (uint8_t)((v - 80.0f) * 255.0f / 20.0f);
            c = lv_color_mix(lv_color_hex(0xF81B95),
                            lv_color_hex(0x952DF0), t);
        }
        lv_obj_set_style_arc_color(ui_Arc1, c, LV_PART_INDICATOR);

        vTaskDelayUntil(&last, pdMS_TO_TICKS(25));
    }
}

void assets_100ms_task(void *arg){
    TickType_t last = xTaskGetTickCount();
    for (;;){
        // ---------- RPM ----------
        static uint16_t last_rpm = 0;
        if (telemetry_data.rpms != last_rpm) {
            last_rpm = telemetry_data.rpms;
            char buf[8];
            snprintf(buf, sizeof(buf), "%3u rpm", last_rpm);
            lv_label_set_text(ui_rpmLabel, buf);
        }
        // ---------- Velocity (1 decimal) ----------
        static float last_velocity = -1.0f;
        if (telemetry_data.velocity != last_velocity) {
            last_velocity = telemetry_data.velocity;
            char buf[8];
            snprintf(buf, sizeof(buf), "%.1f", last_velocity);
            lv_label_set_text(ui_velLabel, buf);
        }

        TickType_t now = xTaskGetTickCount();
        // ---------- Lap change detection ----------
        if (telemetry_data.laps != last_laps) {
            last_laps = telemetry_data.laps;
            lap_start_ms = now;

            // First lap → reset full attempt timer
            if (telemetry_data.laps == 1) {
                attempt_start_ms = now;
            }
            // Reset button pressed
            else if(telemetry_data.laps == 0){
                lv_label_set_text(ui_timerAtt, "00:00.0");
                lv_label_set_text(ui_timerLap, "00:00.0");
                attempt_start_ms = 0;
                lap_start_ms = 0;
            }

            char buf[4];
            snprintf(buf, sizeof(buf), "%u", telemetry_data.laps);
            lv_label_set_text(ui_lapCount, buf);
        }

        // ---------- Full attempt timer ----------
        if (attempt_start_ms != 0) {
            char buf[8];
            format_time_mmsshh(now - attempt_start_ms, buf, sizeof(buf));
            lv_label_set_text(ui_timerAtt, buf);
        }

        // ---------- Lap timer ----------
        if (lap_start_ms != 0) {
            char buf[8];
            format_time_mmsshh(now - lap_start_ms, buf, sizeof(buf));
            lv_label_set_text(ui_timerLap, buf);
        }
        vTaskDelayUntil(&last, pdMS_TO_TICKS(100));
    }
}

void map_render_cb(lv_timer_t *t)
{
    if (!refresh_req) return;

    init_map_transform_from_border_and_zoom();
    render_map_frame();

    refresh_req = false;
}

// void map_render_task(void *arg)
// {
//     const TickType_t cycle = pdMS_TO_TICKS(MAP_REFRESH_MS);
//     TickType_t lastWake = xTaskGetTickCount();

//     for (;;)
//     {
//         // Wait until next 500 ms cycle
//         vTaskDelayUntil(&lastWake, cycle);

//         if (refresh_req)
//         {
//             // Phase 1 — preparation
//             init_map_transform_from_border_and_zoom();
//             // Phase 2 — delay 100 ms
//             vTaskDelay(pdMS_TO_TICKS(MAP_LOGIC_RENDER_DELAY));
//             // Render
//             render_map_frame();

//             refresh_req = false;
//         }
//     }
// }
