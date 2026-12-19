#ifndef MB_LAFF_JUNIOR_H
#define MB_LAFF_JUNIOR_H

#include <stdint.h>

/* CLaffSkel state. Animation data and the stage layout stay in the overlay. */
typedef struct {
    uint32_t animation, submitted[3];
    unsigned age, period, variant, delay, born;
    int active, flip;
} laff_spectator;

enum { LAFF_FRAGMENTS = 6 };

typedef struct {
    uint32_t model, kind;
    unsigned attract;
    int x, y, vx, vy;
    int live, settled, arrived, sliding;
    int angle_y, angle_z, rate_y, rate_z; /* 10.8, in flight */
    int yaw, roll, attract_spin;
    int rotation[3];
} laff_fragment;

typedef struct {
    uint32_t tracks, outgoing;
    unsigned tick, outgoing_tick, rate, age;
} laff_motion;

typedef struct {
    uint8_t random_table[256];
    uint32_t rng;
    uint32_t macro, frame, first_cringe, pending_laugh;
    struct {
        uint32_t frame, macro;
        int world_x;
    } clips[2];
    int world_x, y;
    int needle;
    uint16_t meter_angle[4];
    int16_t sine[1024];
    unsigned meter_parts;
    unsigned distance, duration, breath, ticks;
    unsigned reaction, reaction_time, reaction_pending;
    unsigned scatter, attached;
    int lift;
    laff_fragment fragments[LAFF_FRAGMENTS];
    struct {
        uint32_t config;
        struct {
            int x, y, rotation[3], live;
        } part[LAFF_FRAGMENTS];
    } submitted[4];
    unsigned first_reaction;
    laff_spectator spectators[80];
    laff_motion poses[4];
} laff_junior;

#endif
