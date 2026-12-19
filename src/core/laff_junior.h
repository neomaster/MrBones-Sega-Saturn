#ifndef MB_LAFF_JUNIOR_H
#define MB_LAFF_JUNIOR_H

#include <stdint.h>

/* CLaffSkel state. Animation data and the stage layout stay in the overlay. */
typedef struct {
    uint32_t animation;
    unsigned age, period, variant, delay;
    int active, flip;
} laff_spectator;

enum { LAFF_FRAGMENTS = 6 };

typedef struct {
    uint32_t model, kind;
    unsigned attract;
    int x, y, vx, vy;
    int live, settled, arrived;
} laff_fragment;

typedef struct {
    uint8_t random_table[256];
    uint32_t rng;
    uint32_t macro, frame, first_cringe, pending_laugh;
    int world_x, y;
    int needle;
    int16_t sine[1024];
    unsigned meter_parts;
    unsigned distance, duration, breath, ticks;
    unsigned reaction, reaction_time, reaction_pending;
    unsigned scatter, attached;
    int lift;
    laff_fragment fragments[LAFF_FRAGMENTS];
    laff_spectator spectators[80];
} laff_junior;

#endif
