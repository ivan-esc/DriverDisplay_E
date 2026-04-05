#include "assets_control.h"
#include "init_helper_ELYOS.h"

bool allow_widget_updates = false;
float rpm_to_vel_factor = rpm_to_kmh_k*wheelR;

DisplayData telemetry_data = {
    .timestamp       = 0,
    .latitude        = 39.79314,
    .longitude       = -86.23878,
    .orient_z        = 0.0f,
    .rpms            = 0,
    .velocity        = 0.0f,
    .laps            = 0,
    .units           = KMH,
    .throttle_raw    = 0,
    .base_throttle   = 470,
    .max_throttle    = 2900,
    .max_brightness  = 255,
    .now_brightness  = 255,

    .ambient_temp    = 0.0f,
    .visibility      = 0,
    .precipitation   = 0,
    .humidity        = 0,
    .curr_weather    = CLEAR_DAY,
};

// ================= TIME BASE =================
static uint32_t attempt_start_ms = 0;
static uint32_t lap_start_ms     = 0;
static uint8_t  last_laps        = 0;

void lvgl_task(void *arg){
    TickType_t last = xTaskGetTickCount();
    for (;;){
        lv_timer_handler();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(10));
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
        if (v <= 35.0f) {
            c = lv_color_hex(0x1B75F8);
        } else if (v <= 65.0f) {
            uint8_t t = (uint8_t)((v - 35.0f) * 255.0f / 30.0f);
            c = lv_color_mix(lv_color_hex(0x952DF0),
                            lv_color_hex(0x1B75F8), t);
        } else {
            uint8_t t = (uint8_t)((v - 65.0f) * 255.0f / 35.0f);
            c = lv_color_mix(lv_color_hex(0xF81B95),
                            lv_color_hex(0x952DF0), t);
        }
        lv_obj_set_style_arc_color(ui_Arc1, c, LV_PART_INDICATOR);


        // ---------- POWER SLIDER (watts default bottom–top → slider 0–99) ----------
        float p_rx = (uint16_t)(telemetry_data.throttle_raw);
        float p_bott = (uint16_t)(telemetry_data.base_throttle);
        float p_top = (uint16_t)(telemetry_data.max_throttle);

        float range = p_top - p_bott;
        if (range <= 0.0f) range = 1.0f;
        float norm = (p_rx - p_bott) / range;
        if (norm < 0.0f) norm = 0.0f;
        if (norm > 1.0f) norm = 1.0f;
        float p = norm * 100.0f;

        //Low pass for smoother animation
        static float slider_display = 0.0f;   // persistent displayed value
        slider_display += (p - slider_display) * 0.14f;
        lv_slider_set_value(ui_Slider1,(uint16_t)slider_display,LV_ANIM_OFF);

        lv_color_t base_col;
        lv_color_t warmer_col;
        if (p <= 35.0f) {
            base_col = lv_color_hex(0x3AFF88);
            warmer_col = lv_color_hex(0xE2FF23);
        } else if (p <= 65.0f) {
            uint8_t t = (uint8_t)((p - 35.0f) * 255.0f / 30.0f);
            base_col = lv_color_mix(lv_color_hex(0xE2FF23),
                            lv_color_hex(0x3AFF88), t);
            warmer_col = lv_color_mix(lv_color_hex(0xFF7423),
                            lv_color_hex(0xE2FF23), t);
        } else {
            uint8_t t = (uint8_t)((p - 65.0f) * 255.0f / 35.0f);
            base_col = lv_color_mix(lv_color_hex(0xFF7423),
                            lv_color_hex(0xE2FF23), t);
            warmer_col = lv_color_mix(lv_color_hex(0xE01F43),
                            lv_color_hex(0xFF7423), t);
        }
        lv_obj_set_style_bg_color(ui_Slider1, warmer_col, LV_PART_INDICATOR | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_grad_color(ui_Slider1, base_col, LV_PART_INDICATOR | LV_STATE_DEFAULT);

        vTaskDelayUntil(&last, pdMS_TO_TICKS(25));
    }
}

void assets_100ms_task(void *arg){
    TickType_t last = xTaskGetTickCount();
    for (;;){

        // ---------- Velocity (1 decimal) ----------
        static float last_velocity = -1.0f;
        if (telemetry_data.velocity != last_velocity) {
            last_velocity = telemetry_data.velocity;
            char buf[8];
            snprintf(buf, sizeof(buf), "%.1f", last_velocity);
            lv_label_set_text(ui_velLabel, buf);
        }
        // ---------- THROTTLE (1 decimal) ----------
        static float last_watts = -1.0f;
        if (telemetry_data.throttle_raw != last_watts) {

            float p_rx      = telemetry_data.throttle_raw;
            float p_bott    = telemetry_data.base_throttle;
            float p_top     = telemetry_data.max_throttle;

            float range = p_top - p_bott;
            if (range <= 0.0f) range = 1.0f;
            float norm = (p_rx - p_bott) / range;
            if (norm < 0.0f) norm = 0.0f;
            if (norm > 1.0f) norm = 1.0f;
            float p = norm * 100.0f;

            last_watts = telemetry_data.throttle_raw;
            char buf[8];
            snprintf(buf, sizeof(buf), "%.1f%%", p);
            lv_label_set_text(ui_wattsLabel, buf);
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
                lv_label_set_text(ui_timerAtt, "35:00.0");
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

            TickType_t elapsed = now - attempt_start_ms;
            TickType_t remaining = (elapsed >= ATTEMPT_TIME_TICKS) ? 0 : (ATTEMPT_TIME_TICKS - elapsed);

            char buf[8];
            format_time_mmsshh(remaining, buf, sizeof(buf));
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


//BRIGHTNESS TASKS

void dynamic_brightness_task(void *arg){
    TickType_t last = xTaskGetTickCount();
    for (;;){
        telemetry_data.now_brightness -= 1;
        if(telemetry_data.now_brightness <= 15){
             telemetry_data.now_brightness = 15;
        }
        ledcWrite(1,telemetry_data.now_brightness);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(500));
    }
}

class MessageTerminal{
    public:
        bool allowCustomMessage;
        void fetchWeather();
        void showWeather();
        void hideWeather();
        void lapReport();
        void targetReport();
};