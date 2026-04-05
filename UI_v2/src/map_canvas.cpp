#include "map_canvas.h"

// MapRefreshState map_state = MAP_REFRESH_IDLE;
uint32_t state_timer = 0;

/* -------------- Globals -------------- */
static lv_obj_t *map_canvas = nullptr;
static bool front_dma_capable = false;

// double-buffer pointers:
static lv_color_t *map_buf_front = nullptr; // pointer currently shown by LVGL
static lv_color_t *map_buf_back  = nullptr; // pointer we draw into
static bool double_buffering_enabled = false;

// Helper to compute one buffer byte size
static inline size_t canvas_buffer_byte_size(void) {
    return (size_t)CANVAS_WIDTH * (size_t)CANVAS_HEIGHT * sizeof(lv_color_t);
}

static float map_scale = 1.309f;   // pixels/meter baseline
static uint8_t zoom_value = 100;

static bool car_has_position = false;
static float car_world_x = 0.0f;
static float car_world_y = 0.0f;
static bool camera_follow = true;

static int ref_heading = 0;
static int heading_deg = 0;     // compass degrees, clockwise
static float heading_rad = 0.0f;
static float heading_cos = 1.0f;
static float heading_sin = 0.0f;

static float cam_world_x = 0.0f;
static float cam_world_y = 0.0f;
static float cam_screen_x = 0.0f;
static float cam_screen_y = 0.0f;

#define PERSPECTIVE_STEEPNESS 0.7f  // 0.2..1.5 ; larger = sharper falloff for forward depth
#define BACK_SCALE_BOOST      1.8f  // 0..1 ; how much extra "soft expansion" behind the camera (keeps it subtle)

uint32_t last_render_ms = 0;
volatile bool refresh_req = false;

static float border_min_x_m = 0.0f, border_max_x_m = 0.0f, border_min_y_m = 0.0f, border_max_y_m = 0.0f;

/* runtime-configurable variables */
static float perspective_angle_deg = DEFAULT_PERSPECTIVE_DEG;
static int arrow_pixels = DEFAULT_ARROW_PIX;

/* computed helpers */
static bool perspective_enabled = false;
static float perspective_angle_rad = 0.0f;
static float perspective_focal_px = 1.0f; // focal (px) for pinhole-like projection

/* Active track pointer */
static const track_t *active_track = &TRACK_SPEEDWAY;

/* Small helper */
static inline bool points_equal(const point_t &a, const point_t &b) {
    return (fabs(a.x - b.x) < 1e-6f) && (fabs(a.y - b.y) < 1e-6f);
}

// static inline void put_pixel(int x, int y, lv_color_t c)
// {
//     if (x < 0 || y < 0 || x >= CANVAS_WIDTH || y >= CANVAS_HEIGHT) return;
//     lv_color_t *target = double_buffering_enabled ? map_buf_back : map_buf_front;
//     if (!target) return;
//     target[y * CANVAS_WIDTH + x] = c;
// }

static inline void put_pixel(int x, int y, lv_color_t c)
{
    if (x < 0 || y < 0 || x >= CANVAS_WIDTH || y >= CANVAS_HEIGHT) return;

    lv_color_t *target = double_buffering_enabled ? map_buf_back : map_buf_front;
    if (!target) return;

    target[y * CANVAS_WIDTH + x] = c;
}

void draw_line(int x0, int y0, int x1, int y1, lv_color_t color)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        put_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void draw_thick_line(int x0, int y0, int x1, int y1, lv_color_t color, int thickness)
{
    if (thickness <= 1) { draw_line(x0, y0, x1, y1, color); return; }

    float dx = (float)(x1 - x0), dy = (float)(y1 - y0);
    float len = sqrtf(dx*dx + dy*dy);
    if (len < 1e-6f) {
        for (int yy = -thickness/2; yy <= thickness/2; yy++)
            for (int xx = -thickness/2; xx <= thickness/2; xx++)
                put_pixel(x0 + xx, y0 + yy, color);
        return;
    }
    float ux = dx / len, uy = dy / len;
    float px = -uy, py = ux;
    int half = thickness / 2;
    for (int t = -half; t <= half; t++) {
        int ox = (int)(px * (float)t + 0.5f);
        int oy = (int)(py * (float)t + 0.5f);
        draw_line(x0 + ox, y0 + oy, x1 + ox, y1 + oy, color);
    }
}

/* -------------- Scanline fill utilities -------------- */
int find_intersections_int(const int *pts_x, const int *pts_y, int count, int scan_y, float *x_out, int max_hits)
{
    int hits = 0;
    for (int i = 0; i < count; i++) {
        int j = (i + 1) % count;
        int y0 = pts_y[i], y1 = pts_y[j];
        if ((y0 <= scan_y && y1 > scan_y) || (y1 <= scan_y && y0 > scan_y)) {
            float t = (float)(scan_y - y0) / (float)(y1 - y0);
            x_out[hits++] = pts_x[i] + t * (pts_x[j] - pts_x[i]);
            if (hits >= max_hits) break;
        } else if (y0 == scan_y && y1 != scan_y) {
            int next = (i + 2) % count;
            if (!((y1 > scan_y && pts_y[next] > scan_y) || (y1 < scan_y && pts_y[next] < scan_y))) {
                x_out[hits++] = pts_x[i];
                if (hits >= max_hits) break;
            }
        }
    }
    return hits;
}

static inline void sort_floats(float *a, int n) {
    for (int i = 0; i < n-1; i++) for (int j = i+1; j < n; j++) if (a[j] < a[i]) { float t=a[i]; a[i]=a[j]; a[j]=t; }
}

void fill_polygon_scanline_int(const int *pts_x, const int *pts_y, int count, lv_color_t color)
{
    if (count <= 2) return;
    float *intersections = (float *) malloc(sizeof(float) * count);
    if (!intersections) {
        // Serial.println("fill: intersections malloc failed, skipping");
        return;
    }
    int min_y = CANVAS_HEIGHT, max_y = 0;
    for (int i = 0; i < count; i++) { if (pts_y[i] < min_y) min_y = pts_y[i]; if (pts_y[i] > max_y) max_y = pts_y[i]; }
    if (min_y < 0) min_y = 0; if (max_y >= CANVAS_HEIGHT) max_y = CANVAS_HEIGHT - 1;
    for (int y = min_y; y <= max_y; y++) {
        int n = find_intersections_int(pts_x, pts_y, count, y, intersections, count);
        if (n < 2) continue;
        sort_floats(intersections, n);
        for (int i = 0; i < n; i += 2) {
            if (i + 1 >= n) break;
            int sx = (int)(intersections[i] + 0.5f);
            int ex = (int)(intersections[i+1] + 0.5f);
            if (ex < 0 || sx >= CANVAS_WIDTH) continue;
            if (sx < 0) sx = 0; if (ex >= CANVAS_WIDTH) ex = CANVAS_WIDTH - 1;
            for (int x = sx; x <= ex; x++) put_pixel(x, y, color);
        }
    }
    free(intersections);
}

/* ---------- Helpers that now use active_track (and are defensive) ---------- */

/* Compute border bounds from an arbitrary border pointer */
void compute_border_bounds_from_border(const point_t *border_pts, uint32_t border_count,
                                       float &min_x, float &max_x, float &min_y, float &max_y)
{
    min_x = min_y = 1e9f; max_x = max_y = -1e9f;
    if (!border_pts || border_count == 0) return;
    uint32_t eff = border_count;
    if (eff > 1 && points_equal(border_pts[0], border_pts[eff-1])) eff--;
    for (uint32_t i = 0; i < eff; i++) {
        float x = border_pts[i].x, y = border_pts[i].y;
        if (x < min_x) min_x = x; if (x > max_x) max_x = x;
        if (y < min_y) min_y = y; if (y > max_y) max_y = y;
    }
}

/* Initialize transforms and camera using the active track's border */
void init_map_transform_from_border_and_zoom(void)
{
    // Use active_track safely
    const point_t *border_pts = nullptr;
    uint32_t border_count = 0;

    if (active_track && active_track->border && active_track->border_count > 0) {
        border_pts = active_track->border;
        border_count = active_track->border_count;
    } else {
        // fallback: nothing to base transform on
        border_min_x_m = -100.0f; border_max_x_m = 100.0f;
        border_min_y_m = -100.0f; border_max_y_m = 100.0f;
        map_scale = 1.0f;
        cam_world_x = 0.0f; cam_world_y = 0.0f;
        cam_screen_x = (float)CANVAS_WIDTH * 0.5f;
        cam_screen_y = (float)CANVAS_HEIGHT * 0.5f;
        perspective_enabled = false;
        return;
    }

    float bmin_x, bmax_x, bmin_y, bmax_y;
    compute_border_bounds_from_border(border_pts, border_count, bmin_x, bmax_x, bmin_y, bmax_y);
    border_min_x_m = bmin_x; border_max_x_m = bmax_x; border_min_y_m = bmin_y; border_max_y_m = bmax_y;
    float bwidth = bmax_x - bmin_x, bheight = bmax_y - bmin_y;
    float diag = sqrtf(bwidth*bwidth + bheight*bheight);

    // determine base map_scale
    if (zoom_value == 0) {
        float avail = CANVAS_HEIGHT * 0.9f;
        float sx = avail / bwidth, sy = avail / bheight;
        map_scale = (sx < sy) ? sx : sy;
    } else {
        float area_m = 265.0f - (float)zoom_value; if (area_m < 1.0f) area_m = 1.0f;
        float avail = (float)min(CANVAS_WIDTH, CANVAS_HEIGHT) * 0.9f;
        map_scale = avail / area_m;
    }

    // camera center & screen position
    if (camera_follow && car_has_position) {
        cam_world_x = car_world_x;
        cam_world_y = car_world_y;
        cam_screen_x = (float)CANVAS_WIDTH * 0.5f;
        cam_screen_y = (float)CANVAS_HEIGHT * CAR_SCREEN_Y_PERCENT;
    } else {
        float center_x = (bmin_x + bmax_x) * 0.5f, center_y = (bmin_y + bmax_y) * 0.5f;
        cam_world_x = center_x;
        cam_world_y = center_y;
        cam_screen_x = (float)CANVAS_WIDTH * 0.5f;
        cam_screen_y = (float)CANVAS_HEIGHT * 0.5f;
    }

    // heading: convert so positive clockwise rotates scene clockwise (camera rotation = -heading)
    heading_rad = -((float)heading_deg) * (M_PI / 180.0f);
    heading_cos = cosf(heading_rad);
    heading_sin = sinf(heading_rad);

    // clamp and compute perspective params
    float angle = perspective_angle_deg;
    if (angle < 0.0f) angle = 0.0f;
    if (angle > MAX_PERSPECTIVE_DEG) angle = MAX_PERSPECTIVE_DEG;
    perspective_angle_deg = angle;

    if (angle <= 0.0001f) {
        perspective_enabled = false;
        perspective_angle_rad = 0.0f;
        perspective_focal_px = 1e9f;
    } else {
        perspective_enabled = true;
        perspective_angle_rad = angle * (M_PI / 180.0f);

        // Compute a focal length (pixels) expressive across zooms.
        // Choose focal proportional to map_scale * canvas-height; keeps stable with zoom.
        perspective_focal_px = map_scale * ((float)CANVAS_HEIGHT * 0.6f);
        if (perspective_focal_px < 8.0f) perspective_focal_px = 8.0f;
        if (!isfinite(perspective_focal_px)) perspective_focal_px = 1e9f;
    }

    // Safety fallback
    if (!isfinite(perspective_focal_px)) {
        perspective_enabled = false;
        perspective_focal_px = 1e9f;
    }

    // Serial.printf("init: map_scale=%.3f cam=(%.2f,%.2f) screen=(%.1f,%.1f) heading=%d persp=%.2f enabled=%d fpx=%.1f\n",
                //   map_scale, cam_world_x, cam_world_y, cam_screen_x, cam_screen_y, heading_deg, perspective_angle_deg, (int)perspective_enabled, perspective_focal_px);
}

/* -------------- World -> Screen: blended orthographic <-> pinhole projection -------------- */
/* New behaviour:
   - rotate world to camera frame producing rx (right), ry (forward)
   - compute flat pixel coords: flat = cam_screen + (rx, -ry) * map_scale
   - depth_px = ry * map_scale (signed)
   - logistic-like mapping -> scale_pinhole
   - final_scale = lerp(1.0, scale_pinhole, angle_norm)
   - apply final_scale anchored at camera screen position so camera center maps to cam_screen exactly
*/
// Put near your constants:
// Robust projection: smooth, bounded mapping for depth -> scale
static inline void map_to_canvas_f(float mx, float my, float &sx, float &sy)
{
    // world relative to camera center (meters)
    float tx = mx - cam_world_x;
    float ty = my - cam_world_y;

    // rotate by -heading so heading points up
    float rx = heading_cos * tx + heading_sin * ty;
    float ry = -heading_sin * tx + heading_cos * ty;

    // flat screen coords
    float flat_x = cam_screen_x + rx * map_scale;
    float flat_y = cam_screen_y - ry * map_scale;

    // no perspective -> orthographic
    if (!perspective_enabled) {
        sx = flat_x;
        sy = flat_y;
        return;
    }

    // depth in pixels (signed)
    float depth_px = ry * map_scale;  // correct: DO NOT take abs()

    // dimensionless depth ratio relative to focal
    float x = depth_px / perspective_focal_px; // can be negative (behind)

    // logistic-like, smooth mapping:
    float S = PERSPECTIVE_STEEPNESS;
    float expv = expf(x * S);
    float scale_pinhole = 1.0f / (1.0f + expv); // in (0,1)

    // optionally give a small boost behind the camera so things behind can expand a bit
    if (x < 0.0f && BACK_SCALE_BOOST > 0.0f) {
        float behind_norm = 1.0f - (1.0f / (1.0f + 0.2f * fabsf(x))); // ~0..1 as |x| grows
        float boost = 1.0f + behind_norm * BACK_SCALE_BOOST;
        scale_pinhole *= boost;
    }

    // blend orthographic and pinhole by normalized tilt (angle_norm = 0..1)
    float angle_norm = perspective_angle_deg / (float)MAX_PERSPECTIVE_DEG;
    if (angle_norm < 0.0f) angle_norm = 0.0f; if (angle_norm > 1.0f) angle_norm = 1.0f;

    float final_scale = (1.0f - angle_norm) * 1.0f + angle_norm * scale_pinhole;

    // clamp to sane bounds
    if (final_scale < PERSPECTIVE_SCALE_MIN) final_scale = PERSPECTIVE_SCALE_MIN;
    if (final_scale > PERSPECTIVE_SCALE_MAX) final_scale = PERSPECTIVE_SCALE_MAX;

    // anchor at camera screen (so cam_world maps to cam_screen)
    sx = cam_screen_x + (flat_x - cam_screen_x) * final_scale;
    sy = cam_screen_y + (flat_y - cam_screen_y) * final_scale;
}

// integer wrapper
static inline void map_to_canvas_i(float mx, float my, int &sx, int &sy)
{
    float xf, yf;
    map_to_canvas_f(mx, my, xf, yf);
    sx = (int)(xf + 0.5f);
    sy = (int)(yf + 0.5f);
}

static inline bool poly_culled_world_bbox(
    const point_t *poly,
    uint32_t count,
    float margin_px = 32.0f
) {
    if (!poly || count == 0) return true;

    // compute world AABB
    float minx = 1e9f, maxx = -1e9f;
    float miny = 1e9f, maxy = -1e9f;

    for (uint32_t i = 0; i < count; i++) {
        if (poly[i].x < minx) minx = poly[i].x;
        if (poly[i].x > maxx) maxx = poly[i].x;
        if (poly[i].y < miny) miny = poly[i].y;
        if (poly[i].y > maxy) maxy = poly[i].y;
    }

    // test the 4 corners
    int outside = 0;
    const float xs[4] = {minx, maxx, maxx, minx};
    const float ys[4] = {miny, miny, maxy, maxy};

    for (int i = 0; i < 4; i++) {
        float sx, sy;
        map_to_canvas_f(xs[i], ys[i], sx, sy);

        if (sx < -margin_px || sx > CANVAS_WIDTH  + margin_px ||
            sy < -margin_px || sy > CANVAS_HEIGHT + margin_px) {
            outside++;
        }
    }

    // all corners outside → culled
    return (outside == 4);
}


/* -------------- Transform & draw helpers -------------- */
/* Note: these helpers are identical to previous, but now called with active_track pointers */
void transform_and_fill_polygon(const point_t *poly, uint32_t count, lv_color_t fill_col)
{
    if (!poly || count <= 2) return;
    uint32_t eff = count;
    if (eff > 1 && points_equal(poly[0], poly[eff - 1])) eff--;

    int *tx = (int *) malloc(sizeof(int) * eff);
    int *ty = (int *) malloc(sizeof(int) * eff);
    if (!tx || !ty) {
        // Serial.println("transform_and_fill_polygon: malloc failed, skipping");
        if (tx) free(tx);
        if (ty) free(ty);
        return;
    }
    for (uint32_t i = 0; i < eff; i++) map_to_canvas_i(poly[i].x, poly[i].y, tx[i], ty[i]);
    fill_polygon_scanline_int(tx, ty, eff, fill_col);
    free(tx); free(ty);
}


void transform_and_stroke_polyline(const point_t *poly, uint32_t count, lv_color_t stroke_col, int thickness)
{
    if (!poly || count <= 1) return;
    if (poly_culled_world_bbox(poly, count, 96.0f)) return;
    uint32_t eff = count;
    if (eff > 1 && points_equal(poly[0], poly[eff - 1])) eff--;
    if (eff > 4096) { // safety
        // Serial.printf("Polyline too large (%u), skipping stroke\n", eff);
        return;
    }
    int px, py, nx, ny;
    map_to_canvas_i(poly[0].x, poly[0].y, px, py);
    for (uint32_t i = 1; i < eff; i++) {
        map_to_canvas_i(poly[i].x, poly[i].y, nx, ny);
        draw_thick_line(px, py, nx, ny, stroke_col, thickness);
        px = nx; py = ny;
    }
}

void transform_and_draw_outline(const point_t *poly, uint32_t count, lv_color_t stroke_col, int thickness)
{
    if (!poly || count <= 1) return;
    uint32_t eff = count;
    if (eff > 1 && points_equal(poly[0], poly[eff - 1])) eff--;
    if (eff > 4096) {
        // Serial.printf("Outline too large (%u), skipping\n", eff);
        return;
    }
    int *tx = (int *)alloca(sizeof(int) * eff);
    int *ty = (int *)alloca(sizeof(int) * eff);
    for (uint32_t i = 0; i < eff; i++) map_to_canvas_i(poly[i].x, poly[i].y, tx[i], ty[i]);
    for (uint32_t i = 0; i < eff; i++) {
        uint32_t j = (i + 1) % eff;
        draw_thick_line(tx[i], ty[i], tx[j], ty[j], stroke_col, thickness);
    }
}

/* -------------- Offbuilds & roads (now read from active_track) -------------- */
void render_off_buildings(void)
{
    if (!active_track) return;
    const point_t * const *groups = active_track->off_build_groups;
    const uint16_t *counts = active_track->off_build_groups_count;
    uint32_t n = active_track->off_build_groups_len;
    if (!groups || !counts || n == 0) return;
    for (uint32_t g = 0; g < n; g++) {
        const point_t *poly = groups[g];
        uint32_t count = (uint32_t)counts[g];
        if (!poly || count <= 2) continue;
        transform_and_fill_polygon(poly, count, COLOR_BUILDING);
    }
}

void render_off_roads(void)
{
    if (!active_track) return;
    const point_t * const *groups = active_track->off_road_groups;
    const uint16_t *counts = active_track->off_road_groups_count;
    uint32_t n = active_track->off_road_groups_len;
    if (!groups || !counts || n == 0) return;
    for (uint32_t g = 0; g < n; g++) {
        const point_t *poly = groups[g];
        uint32_t count = (uint32_t)counts[g];
        if (!poly || count <= 1) continue;
        transform_and_stroke_polyline(poly, count, COLOR_ROAD, OFFROAD_THICKNESS);
    }
}

/* -------------- Track rendering & border -------------- */
void render_track_polygons(void)
{
    if (!active_track) return;
    transform_and_fill_polygon(active_track->loop0, active_track->loop0_count, COLOR_TRACK);
    transform_and_fill_polygon(active_track->loop1, active_track->loop1_count, COLOR_CANVAS_BG);
    transform_and_draw_outline(active_track->loop0, active_track->loop0_count, COLOR_TRACK_EDGE, active_track->thickness);
    transform_and_draw_outline(active_track->loop1, active_track->loop1_count, COLOR_TRACK_EDGE, active_track->thickness);
}

void render_border_fill(void)
{
    if (!active_track || !active_track->border || active_track->border_count == 0) return;
    if (camera_follow && zoom_value > 0) {
        if (poly_culled_world_bbox(active_track->border,active_track->border_count,128.0f)) return;
    }
    uint32_t bcount = active_track->border_count;
    if (bcount > 8192) {/*Serial.println("Border too large, skipping");*/ return; }
    int *bx = (int *)alloca(sizeof(int) * bcount);
    int *by = (int *)alloca(sizeof(int) * bcount);
    for (uint32_t i = 0; i < bcount; i++) map_to_canvas_i(active_track->border[i].x, active_track->border[i].y, bx[i], by[i]);
    fill_polygon_scanline_int(bx, by, bcount, COLOR_MAP_BG);
}

/* -------------- Car arrow: PIXEL-BASED size, flattened by perspective -------------- */
void draw_car_arrow_screen(int cx, int cy, int px_size, float vertical_compression)
{
    float half_w = (float)px_size * 0.45f;
    float tip_y = - (float)px_size * 0.6f * vertical_compression;
    float base_y = (float)px_size * 0.4f * vertical_compression;

    int tx[3];
    int ty[3];

    // arrow always points screen-up (camera forward)
    tx[0] = cx;           ty[0] = (int)(cy + tip_y + 0.5f);
    tx[1] = (int)(cx - half_w + 0.5f); ty[1] = (int)(cy + base_y + 0.5f);
    tx[2] = (int)(cx + half_w + 0.5f); ty[2] = (int)(cy + base_y + 0.5f);

    fill_polygon_scanline_int(tx, ty, 3, COLOR_CAR);
    draw_thick_line(tx[0], ty[0], tx[1], ty[1], COLOR_CAR_EDGE, 1);
    draw_thick_line(tx[1], ty[1], tx[2], ty[2], COLOR_CAR_EDGE, 1);
    draw_thick_line(tx[2], ty[2], tx[0], ty[0], COLOR_CAR_EDGE, 1);
}

/* -------------- Main render -------------- */

// static inline void clear_render_buffer(lv_color_t color)
// {
//     lv_color_t *buf = double_buffering_enabled ? map_buf_back : map_buf_front;
//     if (!buf) return;

//     uint32_t total = CANVAS_WIDTH * CANVAS_HEIGHT;
//     for (uint32_t i = 0; i < total; i++) {
//         buf[i] = color;
//     }
// }

static inline void clear_render_buffer(lv_color_t color)
{
    lv_color_t *buf = double_buffering_enabled ? map_buf_back : map_buf_front;
    if (!buf) return;

    uint32_t total = CANVAS_WIDTH * CANVAS_HEIGHT;
    for (uint32_t i = 0; i < total; i++) {
        buf[i] = color;
    }
}

// void swap_buffers_and_present(void)
// {
//     if (!double_buffering_enabled) {
//         lv_obj_invalidate(map_canvas);
//         return;
//     }

//     // Copy back buffer into the LVGL-owned canvas buffer
//     memcpy(map_buf_front, map_buf_back,canvas_buffer_byte_size());
//     lv_obj_invalidate(map_canvas);
// }


// void swap_buffers_and_present(void)
// {
//     if (!map_buf_front) return;

//     if (!double_buffering_enabled) {
//         // Single buffer fallback
//         if (!lcd.dmaBusy()) {
//             lcd.pushImageDMA(map_screen_x, map_screen_y,
//                              CANVAS_WIDTH, CANVAS_HEIGHT,
//                              (lgfx::rgb565_t *)map_buf_front);
//         }
//         return;
//     }

//     lv_color_t *tmp = map_buf_front;
//     map_buf_front = map_buf_back;
//     map_buf_back  = tmp;

//     if (!lcd.dmaBusy()) {
//         lcd.pushImageDMA(map_screen_x, map_screen_y,
//                          CANVAS_WIDTH, CANVAS_HEIGHT,
//                          (lgfx::rgb565_t *)map_buf_front);
//     }
// }

void swap_buffers_and_present(void)
{
    if (!map_buf_front) return;

    if (!double_buffering_enabled) {
        if (!lcd.dmaBusy()) {
            lcd.pushImageDMA(map_screen_x, map_screen_y,
                             CANVAS_WIDTH, CANVAS_HEIGHT,
                             (lgfx::rgb565_t *)map_buf_front);
        }
        return;
    }

    // Swap buffers (render just finished into back)
    lv_color_t *tmp = map_buf_front;
    map_buf_front = map_buf_back;
    map_buf_back  = tmp;

    while (lcd.dmaBusy()) {
        taskYIELD();   // or vTaskDelay(1);
    }

    // Now safe to send
    lcd.pushImageDMA(map_screen_x, map_screen_y,
                     CANVAS_WIDTH, CANVAS_HEIGHT,
                     (lgfx::rgb565_t *)map_buf_front);
}


void render_map_frame(void)
{
    if (!map_buf_front) return;

    // Always render into BACK buffer
    clear_render_buffer(COLOR_CANVAS_BG);

    render_border_fill();
    render_track_polygons();
    render_off_roads();
    render_off_buildings();

    transform_and_draw_outline(active_track ? active_track->loop0 : nullptr,
                               active_track ? active_track->loop0_count : 0,
                               COLOR_TRACK_EDGE,
                               active_track->thickness);

    transform_and_draw_outline(active_track ? active_track->loop1 : nullptr,
                               active_track ? active_track->loop1_count : 0,
                               COLOR_TRACK_EDGE,
                               active_track->thickness);

    if (car_has_position) {
        float car_sx_f, car_sy_f;
        map_to_canvas_f(car_world_x, car_world_y, car_sx_f, car_sy_f);

        int cx = (int)(car_sx_f + 0.5f);
        int cy = (int)(car_sy_f + 0.5f);

        float small_depth_m = 2.0f;
        float small_depth_px = small_depth_m * map_scale;
        float vcomp = perspective_focal_px / (perspective_focal_px + small_depth_px);

        if (vcomp < 0.35f) vcomp = 0.35f;
        if (vcomp > 1.0f) vcomp = 1.0f;

        cy = (int)(cam_screen_y + 0.5f);

        draw_car_arrow_screen(cx, cy, arrow_pixels, vcomp);
    }

    swap_buffers_and_present();
}

/* -------------- Lat/Lon convert (uses active_track georef if present) -------------- */
void latlon_to_map_meters(double lat, double lon, float &mx, float &my)
{
    // guard
    if (!active_track) { mx = my = 0.0f; return; }

    float bw = border_max_x_m - border_min_x_m;
    float bh = border_max_y_m - border_min_y_m;

    double lon_bl = active_track->gps_bl_lon;
    double lon_br = active_track->gps_br_lon;
    double lat_bl = active_track->gps_bl_lat;
    double lat_tl = active_track->gps_tl_lat;

    // If any georef value is NaN, fall back to border-relative linear (assume border coordinates are in meters)
    if (!isfinite(lon_bl) || !isfinite(lon_br) || !isfinite(lat_bl) || !isfinite(lat_tl)) {
        mx = (float)((lon - 0.0) * bw); // essentially nonsense but preserve API
        my = (float)((lat - 0.0) * bh);
        return;
    }

    double dlon = lon_br - lon_bl;
    double dlat = lat_tl - lat_bl;
    if (fabs(dlon) < 1e-9 || fabs(dlat) < 1e-9) {
        mx = (float)((lon - lon_bl) * bw);
        my = (float)((lat - lat_bl) * bh);
        return;
    }

    double scale_x_m_per_deg = (double)bw / dlon;
    double scale_y_m_per_deg = (double)bh / dlat;

    mx = (float)((lon - lon_bl) * scale_x_m_per_deg);
    my = (float)((lat - lat_bl) * scale_y_m_per_deg);
}

/* -------------- API: zoom / coords / heading / runtime perspective/arrow -------------- */
void set_zoom(uint8_t z)
{
    zoom_value = z;
    refresh_req = true;
}

/* Safe coordinate setter:
   converts lat/lon to map meters for the active track and checks that the point lies inside the border AABB.
   If invalid, it refuses to set car_has_position and prints a warning.
*/

static const track_t* detect_track_from_latlon(double lat, double lon)
{
    // List ALL your tracks here
    const track_t* tracks[] = {
        &TRACK_SPEEDWAY,
        &TRACK_FORTALEZA
        // 👉 add more tracks here if needed
    };

    const int num_tracks = sizeof(tracks) / sizeof(tracks[0]);

    for (int i = 0; i < num_tracks; i++) {
        const track_t* t = tracks[i];
        if (!t) continue;

        // Bounding box check using provided GPS corners
        double min_lat = t->gps_bl_lat;
        double max_lat = t->gps_tl_lat;
        double min_lon = t->gps_bl_lon;
        double max_lon = t->gps_br_lon;

        // Handle inverted coords just in case
        if (min_lat > max_lat) { double tmp = min_lat; min_lat = max_lat; max_lat = tmp; }
        if (min_lon > max_lon) { double tmp = min_lon; min_lon = max_lon; max_lon = tmp; }

        if (lat >= min_lat && lat <= max_lat &&
            lon >= min_lon && lon <= max_lon) {
            return t;
        }
    }

    return nullptr; // no match
}

// void set_coords_from_latlon(double lat, double lon)
// {
//     if (!active_track) {
//         // Serial.println("No active track");
//         return;
//     }

//     float mx, my;
//     latlon_to_map_meters(lat, lon, mx, my);

//     // Check against border bounding box (safe net). Allow a small epsilon margin.
//     float eps = 1e-3f;
//     if (!(mx >= border_min_x_m - eps && mx <= border_max_x_m + eps &&
//           my >= border_min_y_m - eps && my <= border_max_y_m + eps)) {
//         // Serial.printf("coords out of bounds: (%.3f, %.3f) not in [%.3f..%.3f]x[%.3f..%.3f]\n",
//         //               mx, my, border_min_x_m, border_max_x_m, border_min_y_m, border_max_y_m);
//         // Do NOT set car_has_position (prevents arrow rendering and re-centering)
//         return;
//     }

//     car_world_x = mx;
//     car_world_y = my;
//     car_has_position = true;
//     refresh_req = true;
// }

void set_coords_from_latlon(double lat, double lon)
{
    const track_t* detected = detect_track_from_latlon(lat, lon);

    if (detected && detected != active_track) {
        set_active_track(detected);

        // IMPORTANT: recompute transform immediately after switching
        init_map_transform_from_border_and_zoom();
    }

    if (!active_track) {
        return;
    }

    float mx, my;
    latlon_to_map_meters(lat, lon, mx, my);

    float eps = 1e-3f;
    if (!(mx >= border_min_x_m - eps && mx <= border_max_x_m + eps &&
          my >= border_min_y_m - eps && my <= border_max_y_m + eps)) {
        return;
    }

    car_world_x = mx;
    car_world_y = my;
    car_has_position = true;
    refresh_req = true;
}

void set_heading(int32_t deg)
{
    deg = deg % 360;
    if (deg < 0) deg += 360;
    heading_deg = deg;
    refresh_req = true;
}

void set_arrow_pixels(uint8_t px)
{
    if (px < 5) px = 5;
    if (px > 50) px = 50;
    arrow_pixels = px;
    // Serial.printf("arrowpx set %d\n", arrow_pixels);
    refresh_req = true;
}

void set_perspective_angle(uint8_t ang)
{
    if (ang < 0) ang = 0;
    if (ang > (uint8_t)MAX_PERSPECTIVE_DEG) ang = (uint8_t)MAX_PERSPECTIVE_DEG;
    perspective_angle_deg = (float)ang;
    refresh_req = true;
}

/* -------------- Track selection -------------- */
void set_active_track(const track_t *t)
{
    if (!t) return;
    active_track = t;
    // reset some state when switching tracks
    car_has_position = false; // require coords to be set per-track
    camera_follow = true;
    refresh_req = true;
}

/* -------------- Canvas init -------------- */
void map_canvas_init(void)
{
    size_t buf_size = canvas_buffer_byte_size();

    // Try to allocate front buffer in DMA-capable memory first (fast/guaranteed for lcd.pushImageDMA)
    map_buf_front = (lv_color_t *) heap_caps_malloc(buf_size, MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    if (map_buf_front) {
        front_dma_capable = true;
        // Serial.println("Canvas init: front buffer allocated in DMA-capable memory.");
    } else {
        // fallback to PSRAM
        // Serial.println("Canvas init: DMA allocation failed for front buffer, trying PSRAM...");
        map_buf_front = (lv_color_t *) heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!map_buf_front) {
            // Serial.println("PSRAM allocation failed for front buffer! Trying heap malloc...");
            map_buf_front = (lv_color_t *) malloc(buf_size);
        }
        front_dma_capable = false;
    }

    map_buf_back = nullptr;
    double_buffering_enabled = false;

    if (map_buf_front) {
        // try to allocate second buffer in PSRAM (we prefer PSRAM for back buffer)
        map_buf_back = (lv_color_t *) heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!map_buf_back) {
            // Serial.println("PSRAM allocation failed for back buffer (double buffering disabled).");
            // last resort try regular heap for back buffer
            map_buf_back = (lv_color_t *) malloc(buf_size);
        }
        if (map_buf_back) {
            double_buffering_enabled = true;
            // Serial.println("Canvas init: double buffering enabled (back buffer allocated).");
        } else {
            double_buffering_enabled = false;
            // Serial.println("Canvas init: single buffer mode (no back buffer).");
        }
    }

    if (!map_buf_front) {
        // Serial.println("Unable to allocate any canvas buffer. Aborting canvas init.");
        return;
    }

    // Initialize canvas with the front buffer
    map_canvas = lv_canvas_create(lv_scr_act());
    lv_obj_set_size(map_canvas, CANVAS_WIDTH, CANVAS_HEIGHT);
    lv_obj_set_x(map_canvas,MAP_SCREEN_X);
    lv_obj_set_y(map_canvas,MAP_SCREEN_Y);
    lv_obj_set_align(map_canvas, LV_ALIGN_CENTER);

    // Tell lvgl about the buffer currently used for display (front)
    // If double-buffered, we'll update lvgl when we swap; but set front now.
    lv_canvas_set_buffer(map_canvas, map_buf_front, CANVAS_WIDTH, CANVAS_HEIGHT, LV_IMG_CF_TRUE_COLOR);
    //lv_obj_center(map_canvas);

    // clear memory
    memset(map_buf_front, 0, buf_size);
    if (map_buf_back) memset(map_buf_back, 0, buf_size);

    lv_canvas_fill_bg(map_canvas, COLOR_CANVAS_BG, LV_OPA_COVER);

    // Serial.printf("Canvas init: buf_size=%u bytes front=%p back=%p double=%d dma_front=%d sizeof(lv_color_t)=%u\n",
     //             (unsigned)buf_size, map_buf_front, map_buf_back, (int)double_buffering_enabled, (int)front_dma_capable, (unsigned)sizeof(lv_color_t));
     // After lv_obj_set_align and position calls...
    lv_obj_update_layout(lv_scr_act()); // force LVGL to compute positions

    // Read the actual screen coordinates LVGL calculated
    map_screen_x = lv_obj_get_x(map_canvas); // store in static ints
    map_screen_y = lv_obj_get_y(map_canvas);

    // Now destroy the canvas — we render directly, LVGL is not involved
    lv_obj_del(map_canvas);
    map_canvas = nullptr;
}

void map_default_init(void){
    zoom_value = DEFAULT_START_ZOOM;
    camera_follow = true;
    heading_deg = 0;
    arrow_pixels = DEFAULT_ARROW_PIX;
    perspective_angle_deg = DEFAULT_PERSPECTIVE_DEG;

    // initialize transform from the initial active_track
    init_map_transform_from_border_and_zoom();
    render_map_frame();

    refresh_req = true;
}
