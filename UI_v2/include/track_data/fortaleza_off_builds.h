#pragma once

#include "track_data/track_struct.h"

/* EntityHandle: 247 */
static const point_t off_builds_0[] = {
    {348.043f, 99.112f},
    {341.760f, 16.806f},
    {349.301f, 16.226f},
    {353.591f, 15.909f},
    {386.936f, 13.358f},
    {393.245f, 95.654f},
    {348.043f, 99.112f},
};

#define OFF_BUILDS_0_COUNT (sizeof(off_builds_0)/sizeof(off_builds_0[0]))

/* EntityHandle: 31B */
static const point_t off_builds_1[] = {
    {165.730f, 153.827f},
    {175.385f, 264.678f},
    {225.088f, 260.342f},
    {215.415f, 149.491f},
    {165.730f, 153.827f},
};

#define OFF_BUILDS_1_COUNT (sizeof(off_builds_1)/sizeof(off_builds_1[0]))

/* EntityHandle: 36C */
static const point_t off_builds_2[] = {
    {175.385f, 264.678f},
    {165.730f, 153.827f},
    {215.415f, 149.491f},
    {225.088f, 260.342f},
    {175.385f, 264.678f},
};

#define OFF_BUILDS_2_COUNT (sizeof(off_builds_2)/sizeof(off_builds_2[0]))

/* EntityHandle: 771 */
static const point_t off_builds_3[] = {
    {292.095f, 24.138f},
    {290.917f, 11.141f},
    {310.964f, 9.313f},
    {319.815f, 8.499f},
    {320.993f, 21.497f},
    {292.095f, 24.138f},
};

#define OFF_BUILDS_3_COUNT (sizeof(off_builds_3)/sizeof(off_builds_3[0]))

/* EntityHandle: 778 */
static const point_t off_builds_4[] = {
    {297.704f, 86.306f},
    {292.095f, 24.138f},
    {320.993f, 21.497f},
    {326.936f, 83.486f},
    {297.704f, 86.306f},
};

#define OFF_BUILDS_4_COUNT (sizeof(off_builds_4)/sizeof(off_builds_4[0]))

/* EntityHandle: 77F */
static const point_t off_builds_5[] = {
    {298.809f, 97.787f},
    {297.704f, 86.306f},
    {326.936f, 83.486f},
    {328.051f, 94.967f},
    {298.809f, 97.787f},
};

#define OFF_BUILDS_5_COUNT (sizeof(off_builds_5)/sizeof(off_builds_5[0]))

/* EntityHandle: 786 */
static const point_t off_builds_6[] = {
    {118.946f, 140.994f},
    {118.039f, 126.213f},
    {133.447f, 125.265f},
    {134.333f, 140.046f},
    {118.946f, 140.994f},
};

#define OFF_BUILDS_6_COUNT (sizeof(off_builds_6)/sizeof(off_builds_6[0]))

/* EntityHandle: 79D */
static const point_t off_builds_7[] = {
    {367.260f, 260.046f},
    {366.499f, 251.607f},
    {390.101f, 249.010f},
    {390.747f, 257.560f},
    {367.260f, 260.046f},
};

#define OFF_BUILDS_7_COUNT (sizeof(off_builds_7)/sizeof(off_builds_7[0]))

/* EntityHandle: 7A5 */
static const point_t off_builds_8[] = {
    {348.244f, 270.145f},
    {346.774f, 257.917f},
    {353.780f, 257.081f},
    {358.388f, 256.523f},
    {359.858f, 268.741f},
    {348.244f, 270.145f},
};

#define OFF_BUILDS_8_COUNT (sizeof(off_builds_8)/sizeof(off_builds_8[0]))

/* EntityHandle: 7AC */
static const point_t off_builds_9[] = {
    {131.373f, 259.043f},
    {123.168f, 166.298f},
    {141.026f, 164.726f},
    {149.220f, 257.471f},
    {131.373f, 259.043f},
};

#define OFF_BUILDS_9_COUNT (sizeof(off_builds_9)/sizeof(off_builds_9[0]))

// --- building groups ---
static const point_t *OFF_BUILD_GROUPS_ARR[] = {
    off_builds_0,
    off_builds_1,
    off_builds_2,
    off_builds_3,
    off_builds_4,
    off_builds_5,
    off_builds_6,
    off_builds_7,
    off_builds_8,
    off_builds_9,
};

static const uint16_t OFF_BUILD_GROUPS_COUNT[] = {
    OFF_BUILDS_0_COUNT,
    OFF_BUILDS_1_COUNT,
    OFF_BUILDS_2_COUNT,
    OFF_BUILDS_3_COUNT,
    OFF_BUILDS_4_COUNT,
    OFF_BUILDS_5_COUNT,
    OFF_BUILDS_6_COUNT,
    OFF_BUILDS_7_COUNT,
    OFF_BUILDS_8_COUNT,
    OFF_BUILDS_9_COUNT,
};

#define OFF_BUILD_GROUPS (sizeof(OFF_BUILD_GROUPS_ARR)/sizeof(OFF_BUILD_GROUPS_ARR[0]))
