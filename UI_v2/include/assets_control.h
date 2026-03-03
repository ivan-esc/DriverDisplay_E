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

//-----TASKS------
void lvgl_task(void *arg);
void assets_25ms_task(void *arg);
void assets_100ms_task(void *arg);
void map_render_cb(lv_timer_t *t);
void map_render_task(void *arg);

extern bool allow_widget_updates;
extern float rpm_to_vel_factor;
typedef enum{
    KMH,
    MPH,
    RPMS,
}VelocityUnits;

// DATA FROM TELEMETRY MAIN STRUCT
typedef struct {
    float current_amps;
    double latitude;
    double longitude;
    float orient_z;
    uint16_t rpms;
    float velocity;
    uint8_t laps;
    VelocityUnits units;
    float watts;
    float watts_base;
    float watts_max;
    char msg[41];
} DisplayData;
extern DisplayData telemetry_data;

typedef struct {
    uint8_t dot_id;
    double latitude;
    double longitude;
    uint8_t size;
    uint8_t color;
} pointOfInterest;

#ifdef __cplusplus
}
#endif