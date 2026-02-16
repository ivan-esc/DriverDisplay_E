// fortaleza_track.c
#include "track_data/track_struct.h"
#include "track_data/fortaleza_track_vertices.h"
#include "track_data/fortaleza_border.h"
#include "track_data/fortaleza_off_builds.h"
#include "track_data/fortaleza_off_roads.h"

const track_t TRACK_FORTALEZA = {
    .name = "fortaleza",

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

    .gps_bl_lat = 20.735379, // bottom-left latitude  
    .gps_bl_lon = -103.458700, // bottom-left longitude
    .gps_tl_lat= 20.738973, // top-left latitude 
    .gps_br_lon = -103.454845, // bottom-right longitude 

    .thickness = 3,
};