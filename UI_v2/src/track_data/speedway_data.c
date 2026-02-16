// fortaleza_track.c
#include "track_data/track_struct.h"
#include "track_data/speedway_track_vertices.h"
#include "track_data/speedway_border.h"
#include "track_data/speedway_off_builds.h"
#include "track_data/speedway_off_roads.h"

const track_t TRACK_SPEEDWAY = {
    .name = "speedway",

    .loop0 = track_loop_0,
    .loop0_count = TRACK_LOOP_0_COUNT,

    .loop1 = track_loop_1,
    .loop1_count = TRACK_LOOP_1_COUNT,

    .border = border_0,
    .border_count = BORDER_0_COUNT,

    .off_build_groups = OFF_BUILD_GROUPS_ARR,
    .off_build_groups_count = OFF_BUILD_GROUPS_COUNT,
    .off_build_groups_len = OFF_BUILD_GROUPS,

    .off_road_groups = OFF_ROAD_GROUPS_ARR,
    .off_road_groups_count = OFF_ROAD_GROUPS_COUNT,
    .off_road_groups_len = OFF_ROAD_GROUPS,

    .gps_bl_lat = 39.787065, /* bottom-left latitude  */
    .gps_bl_lon = -86.240403, /* bottom-left longitude */
    .gps_tl_lat= 39.802981, /* top-left latitude     */
    .gps_br_lon = -86.229167, /* bottom-right longitude (same lat as bottom-left in your original dataset) */

    .thickness = 5,
};