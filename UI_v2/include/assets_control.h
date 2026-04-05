#pragma once
#include "map_canvas.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "helper_functions.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define wheelR 0.5f //Wheel raidus in meters constant
#define rpm_to_kmh_k  0.377f // * wheelR
#define rpm_to_mph_k  0.234f // * wheelR
#define ATTEMPT_TIME_TICKS pdMS_TO_TICKS(35 * 60 * 1000) //35 minutes

//-----TASKS------ 
void lvgl_task(void *arg);
void assets_25ms_task(void *arg);
void assets_100ms_task(void *arg);
void map_render_cb(lv_timer_t *t);
void map_render_task(void *arg);
void dynamic_brightness_task(void *arg);

#define CUSTOM_MSG_MAX_LEN 100
#define CUSTOM_CHUNK_SIZE 6
#define CUSTOM_MAX_FRAMES ((CUSTOM_MSG_MAX_LEN + CUSTOM_CHUNK_SIZE - 1) / CUSTOM_CHUNK_SIZE) // =7

extern bool allow_widget_updates;
extern float rpm_to_vel_factor;

typedef enum{
    KMH = 1,
    MPH,
    RPMS,
}VelocityUnits;

typedef enum{
    FORTALEZA = 0,
    SPEEDWAY,
}setTrack;


typedef enum{
    CLEAR_DAY,
    CLEAR_NIGHT,
    PARTLY_CLOUDY_DAY,
    PARTLY_CLOUDY_NIGHT,
    FOG_HAZE_DAY,
    FOG_HAZE_NIGHT,
    OVERCAST,
    DRIZZLE,
    RAIN_SHOWER_DAY,
    RAIN_SHOWER_NIGHT,
    RAIN,
    SNOW,
    THUNDERSTORM,
}WeatherType;


// DATA FROM TELEMETRY MAIN STRUCT
typedef struct {
    uint32_t timestamp;
    double latitude;
    double longitude;
    float orient_z;
    uint16_t rpms;
    float velocity;
    uint8_t laps;
    VelocityUnits units;
    uint16_t throttle_raw;
    uint16_t base_throttle;
    uint16_t max_throttle;
    uint32_t lap_set_time;
    uint8_t max_brightness;
    uint8_t now_brightness;
    float ambient_temp;
    int32_t visibility;
    uint8_t precipitation;
    uint8_t humidity;
    uint8_t hour;
    WeatherType curr_weather;
    char msg[CUSTOM_MSG_MAX_LEN+1];
} DisplayData;
extern DisplayData telemetry_data;

typedef struct {
    uint8_t dot_id;
    double latitude;
    double longitude;
    uint8_t size;
    uint8_t color;
    setTrack track;
} pointOfInterest;

#ifdef __cplusplus
}
#endif