#ifndef MB_VORTEX_H
#define MB_VORTEX_H

#include <stdint.h>

enum {
    VORTEX_HANG, VORTEX_DOWN, VORTEX_WAIT, VORTEX_UP,
    VORTEX_CENTER, VORTEX_ATTRACT, VORTEX_CONNECT, VORTEX_ATTACHED
};

typedef struct {
    uint32_t config;
    unsigned drop, previous; /* body piece mask and smaller configuration */
    unsigned kind[2], next[2];
} vortex_order;

typedef struct {
    unsigned state, kind, index, timer, start_delay, after_hit;
    int angle, radius, scale, spin[3], depth;
} vortex_piece;

typedef struct {
    int x, y;
    unsigned kind, spawn_frame, yield_delay;
    int cleared;
    unsigned sectors, speed, mask;
    int angle, radius, scale;
} vortex_ring;

typedef struct {
    int enabled, rot_x, rot_y;
    unsigned ring_count, rings_done;
    vortex_ring rings[20];
    unsigned ticks, period, wave_number;
    /* Angles in 10.8, radial displacement in signed 16.16. */
    int angle, radius, velocity, scale, radial_speed, direction, left_limit;
    uint16_t delayed_held, delayed_pressed;
    vortex_order order[16];
    unsigned config, parts_count, restored, broken, ending, trigger;
    unsigned attach_sound, hit_timeout;
    unsigned butterfly_start[12];
    unsigned pending_count;
    struct { uint8_t id, delay; } pending[6 + 15]; /* six CVBones and one glass wave */
    int blue_z, blue_collected;
    vortex_piece pieces[6];
    struct {
        vortex_piece pieces[6];
        uint32_t config;
        unsigned ending;
        int angle, radius, scale;
    } display[4];
    int exit_unlocked;
    unsigned blue_tick; /* first CBlueHead contact, before the VDP1 delay */
    unsigned blue_floor; /* last position message while descending */
} vortex_state;

#endif
