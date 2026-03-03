#pragma once
#include <math.h>
#include "esp_heap_caps.h"
#include "track_data/track_struct.h" 
#include "ui_squareline/ui.h"
#include "init_helper_ELYOS.h"

#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>

// Getter para acceder al panel desde otros módulos
inline lgfx::Panel_RGB& elyos_get_panel(void) {
    return lcd._panel;
}

/* -------------- Canvas dims & colors -------------- */
#define CANVAS_WIDTH  340
#define CANVAS_HEIGHT 200

#define MAP_SCREEN_X  218
#define MAP_SCREEN_Y  126

static int32_t map_screen_x; 
static int32_t map_screen_y;

#define MAP_REFRESH_MS  1000   //500ms = 2Hz
#define MAP_LOGIC_RENDER_DELAY 100 //100ms delay between point calculation and map rendering i think this is what this does 
extern uint32_t last_render_ms;
extern volatile bool refresh_req;

/* -------------- CONFIG defaults -------------- */
#define DEFAULT_PERSPECTIVE_DEG 45.0f   // default (0..MAX_PERSPECTIVE_DEG)
#define DEFAULT_ARROW_PIX 30           // def ault arrow pixels (runtime can change)
#define DEFAULT_START_ZOOM 130
#define CAR_SCREEN_Y_PERCENT 0.75f     // where arrow is pinned (0..1)
#define OFFROAD_THICKNESS 2
#define PERSPECTIVE_SCALE_MIN 0.18f
#define PERSPECTIVE_SCALE_MAX 2.5f
#define MAX_PERSPECTIVE_DEG 55.0f      // user's requested max

static const lv_color_t COLOR_CANVAS_BG = lv_color_hex(0x202334);
static const lv_color_t COLOR_MAP_BG    = lv_color_hex(0x202334);
static const lv_color_t COLOR_TRACK     = lv_color_hex(0x308EB9);
static const lv_color_t COLOR_TRACK_EDGE= lv_color_hex(0x308EB9);
static const lv_color_t COLOR_BUILDING  = lv_color_hex(0x252B43);
static const lv_color_t COLOR_ROAD      = lv_color_hex(0x34394D);
static const lv_color_t COLOR_CAR       = lv_color_hex(0xFFFFFF);
static const lv_color_t COLOR_CAR_EDGE  = lv_color_hex(0xAAAAAA);

void set_active_track(const track_t *t);
void set_zoom(uint8_t z);
void set_coords_from_latlon(double lat, double lon);
void set_heading(int deg);
void set_arrow_pixels(int px);
void set_perspective_angle(int ang);

void map_canvas_init(void);
void init_map_transform_from_border_and_zoom(void);
void render_map_frame(void);

void map_default_init(void);
