#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    float x;
    float y;
} point_t;

/* generic track descriptor
 * - loop0: outer polygon (track outer boundary)
 * - loop1: inner polygon (cutout/hole) or NULL with 0 count
 * - border: map border polygon that forms the colored background
 * - off_build_groups: array-of-pointers to building polygons
 * - off_build_groups_count: parallel array with each polygon's point count
 * - off_road_groups_count: parallel counts
 * - gps_*: optional georeference corners (can be NAN if unused)
 */
typedef struct {
    const char *name; /* human readable name (optional) */

    /* main track loops */
    const point_t *loop0;
    uint32_t loop0_count;

    const point_t *loop1;
    uint32_t loop1_count;

    /* border polygon */
    const point_t *border;
    uint32_t border_count;

    /* off-buildings: groups of polygons */
    const point_t * const *off_build_groups; /* pointer to array of point_t* */
    const uint16_t *off_build_groups_count;  /* parallel array of counts */
    uint32_t off_build_groups_len;           /* number of groups */

    /* off-roads: groups of polylines */
    const point_t * const *off_road_groups;
    const uint16_t *off_road_groups_count;
    uint32_t off_road_groups_len;

    /* Optional georeference corners (degrees). Set to NAN if unknown */
    double gps_bl_lat; /* bottom-left latitude  */
    double gps_bl_lon; /* bottom-left longitude */
    double gps_tl_lat; /* top-left latitude     */
    double gps_br_lon; /* bottom-right longitude (same lat as bottom-left in your original dataset) */

    const uint8_t thickness; //define road specific thickness

} track_t;

//TRACKS USED
extern const track_t TRACK_FORTALEZA;
extern const track_t TRACK_SPEEDWAY;