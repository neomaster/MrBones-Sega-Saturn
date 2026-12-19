/* /17VORTEX, USA. Included after load_stage_layout for layout_word and the
 * shared pad definitions. Angles wrap once per 0x40000 units. */
#include <math.h>

#define VORTEX_TURN 0x40000

static int vortex_wrap(int angle) {
    return (int)((unsigned)angle & (VORTEX_TURN - 1u));
}

/* Loader 0x21461c and 0x214a1c are truncated 8.8 sine and cosine. */
static void vortex_xy(int angle, int radius, int *x, int *y) {
    double rad = (vortex_wrap(angle) >> 8) * (6.2831853071795864769 / 1024.0);
    *x = -(int)(cos(rad) * 256) * radius / 256;
    *y = (int)(sin(rad) * 256) * radius / 256;
}

static void vortex_project(int angle, int radius, int *x, int *y) {
    vortex_xy(angle, radius, x, y);
    *x = 160 - *x * 25 / 65536;
    *y = 112 - *y * 25 / 65536;
}

static unsigned vortex_config(const vortex_state *v, uint32_t address) {
    for (unsigned i = 0; i < 16; ++i)
        if (v->order[i].config == address) return i;
    return 16;
}

static int vortex_load(sidescrl_phase *phase, const uint8_t *code, size_t size) {
    vortex_state *v = &phase->vortex;
    const unsigned base = 0x232000u;
    if (!code || size < 0x2903e0u - base || v->ring_count != 17) return -1;
    const uint8_t *types = code + (0x28ebf4u - base);
    const uint8_t *order = code + (0x28fbf0u - base);
    /* BonesFindConfigInfo (0x269ad0) walks 40-byte rows. CanIConnect
     * (0x2738cc) checks both 12-byte attachment alternatives. */
    for (unsigned i = 0; i < 16; ++i) {
        uint32_t address = layout_word(order + 40*i);
        if (address < base || address - base > size - 248) return -1;
        v->order[i].config = address;
    }
    if (v->order[0].config != 0x28942c || v->order[0].config != phase->initial.config) return -1;
    for (unsigned i = 0; i < 16; ++i) {
        vortex_order *o = &v->order[i];
        const uint8_t *row = order + 40*i;
        o->previous = vortex_config(v, layout_word(row + 4));
        o->drop = layout_word(row + 12);
        if (o->previous >= 16 || (i != 15 && (o->previous <= i || !o->drop))) return -1;
        for (unsigned k = 0; k < 2; ++k) {
            uint32_t piece = layout_word(row + 16 + 12*k);
            if (!piece) continue;
            for (unsigned j = 0; j < 6; ++j)
                if (layout_word(types + 8*j) == piece)
                    o->kind[k] = layout_word(types + 8*j + 4);
            o->next[k] = vortex_config(v, layout_word(row + 24 + 12*k));
            if (!o->kind[k] || o->next[k] >= i) return -1;
        }
    }
    unsigned last = 0;
    for (unsigned i = 0; i < 6; ++i) last = v->order[last].previous;
    if (last != 15 || v->order[last].drop) return -1;
    /* The 17 CGlass records are 16 waves and a restart timer, not goals. */
    for (unsigned i = 0; i < v->ring_count; ++i) {
        vortex_ring *r = &v->rings[i];
        const uint8_t *row = code + (0x290060u - base) + i*52;
        if (layout_word(row + 4) != 0x283314 || layout_word(row + 28) != (i == 16 ? 2u : 0u))
            return -1;
        r->spawn_frame = layout_word(row + 36);
        /* CreateWave (0x2838f8) crosses a retrace in the second half
         * of the wave list. Measured at the producer, not at Connect:
         * 1920, 2161, 2401, 2641. The restart timer stays independent. */
        r->yield_delay = i > 8 && i < 16;
        r->speed = layout_word(row + 40);
        r->sectors = layout_word(row + 44) & 0x7fffu;
        if (r->speed > 3 || r->spawn_frame > 65535 ||
            (i && r->spawn_frame <= v->rings[i-1].spawn_frame)) return -1;
    }
    v->period = v->rings[16].spawn_frame;
    v->angle = (int)layout_word(code + (0x28ed68u - base));
    v->radius = (int)layout_word(code + (0x28ed64u - base));
    v->scale = (int)layout_word(code + (0x28ed6cu - base));
    v->blue_z = (int)layout_word(code + (0x29003cu - base));
    if (v->blue_z != 0x60000) return -1;
    v->trigger = layout_word(code + (0x2903d8u - base));
    if (v->angle != 0x20000 || v->radius != 0x40000 || v->scale != 450) return -1;
    v->velocity = -102; /* first neutral InputTranslate, at the sound-load anchor */
    v->left_limit = 2048;
    v->wave_number = 1; /* the zero-delay row has no occupied sectors */
    return 0;
}

/* _CreateInputTranslate / 0x27433c. C launches a radial crossing and
 * temporarily disables steering. Release approaches the default rotation. */
static void vortex_control(vortex_state *v, uint16_t held, uint16_t pressed) {
    if (v->radial_speed) {
        v->radius += v->radial_speed;
        v->radial_speed += 124;
        if (v->radial_speed < 0) v->velocity = v->velocity * 60 / 61;
        if (v->radius < VORTEX_TURN) return;
        v->radius = VORTEX_TURN;
        v->radial_speed = 0;
        held = 0;
    }
    if (held & PAD_LEFT) {
        if (v->direction != -1) {
            v->direction = -1;
            v->left_limit = 2048;
        } else if (v->velocity < v->left_limit) {
            v->velocity += 102;
            if (v->velocity >= v->left_limit) v->left_limit = -VORTEX_TURN;
        } else if (v->velocity > -2048) {
            v->velocity -= 2048 / 60;
        }
    } else if (held & PAD_RIGHT) {
        if (v->velocity > -3072) v->velocity -= 153;
        v->direction = 1;
    } else {
        if (v->velocity < -2048) v->velocity += 51;
        if (v->velocity > -2048) v->velocity -= 102;
        v->direction = 0;
    }
    if (pressed & PAD_C) v->radial_speed = -8065;
}

/* _BreakMrBonesInVortex (0x274adc) walks the removal chain. Damage at
 * 0x27497e traverses one edge of the same table and reuses a released slot. */
static void vortex_detach(vortex_state *v, unsigned index) {
    const vortex_order *row = &v->order[v->config];
    if (!row->drop) return;
    unsigned i = 0;
    while (i < v->parts_count && (v->pieces[i].state != VORTEX_ATTACHED ||
                                  v->pieces[i].kind != row->drop)) ++i;
    if (i == 6) return;
    if (i == v->parts_count) ++v->parts_count;
    else --v->restored;
    vortex_piece *p = &v->pieces[i];
    p->kind = row->drop;
    p->state = VORTEX_HANG;
    p->angle = v->angle;
    p->radius = VORTEX_TURN;
    p->scale = 450;
    p->index = index;
    p->spin[0] = p->spin[1] = p->spin[2] = 0;
    p->depth = 0;
    /* Hit_GenericVortex creates a new CVBone after the actor pass.
     * Its Hanging task starts two yields after creation (0x27499a,
     * 0x28435c). The CBreaker batch already skips the split pass. */
    p->start_delay = v->broken ? 2u : 0u;
    p->timer = 0;
    v->config = row->previous;
}

static int vortex_next(const vortex_state *v, unsigned kind) {
    const vortex_order *row = &v->order[v->config];
    for (unsigned k = 0; k < 2; ++k)
        if (row->kind[k] == kind) return (int)row->next[k];
    return -1;
}

/* BonesObjHitChk (0x26895c) rejects by root distance before testing the
 * head, mid spine, lower legs, feet and forearms. All distances use 8.8
 * coordinates; the body pose at the time of contact leads VDP1 display. */
static int vortex_distance(const int32_t *joint, int x, int y, int z) {
    int dx = (joint[0] - x) >> 8, dy = (joint[1] - y) >> 8, dz = (joint[2] - z) >> 8;
    return dx*dx + dy*dy + dz*dz;
}

static int vortex_contact(sidescrl_phase *phase, int angle, int radius, int z, int tolerance) {
    const vortex_state *v = &phase->vortex;
    int x, y;
    vortex_xy(angle, radius, &x, &y);
    stage_body_pose pose = {0};
    /* BonesPos uses the radius submitted before InputTranslate. The
     * anchor advances in angle before CBlueHead and CVBone run. */
    vortex_xy(v->angle, v->display[(v->ticks - 1u) % 4u].radius, &pose.origin[0], &pose.origin[1]);
    int root = vortex_distance(pose.origin, x, y, z);
    if (root < 3000) return 1;
    if (root >= 0x35b60 + tolerance) return 0;
    pose.config = v->order[v->config].config;
    pose.tracks = 0x257d48u;
    pose.tick = v->ticks - 2u;
    pose.rotation[0] = 0x380;
    pose.rotation[1] = ((v->angle >> 8) + 0x300) & 1023;
    pose.scale = v->scale;
    int32_t world[FINALE_BODY_JOINTS][3];
    if (!stage_body_joints(phase->scene_body, &pose, world)) return 0;
    static const unsigned tests[] = {5, 2, 12, 19, 13, 20, 9, 16};
    for (unsigned i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
        unsigned joint = tests[i];
        if (i >= 2 && !layout_word((const uint8_t *)phase->code +
            (pose.config - 0x232000u) + 124u + joint * 4u)) continue;
        int offset = joint == 12 || joint == 19 ? 3000 : 2000;
        if (vortex_distance(world[joint], x, y, z) < tolerance + offset) return 1;
    }
    return 0;
}

static void vortex_part_step(sidescrl_phase *phase, vortex_piece *p) {
    vortex_state *v = &phase->vortex;
    if (p->start_delay) {
        --p->start_delay;
        return;
    }
    switch (p->state) {
    case VORTEX_HANG: /* 0x28435c */
    case VORTEX_CENTER: /* 0x283f6c */
        if (p->timer && p->timer % 3 == 0) --p->scale;
        if (p->radius <= 0x10000) {
            p->state = VORTEX_DOWN;
            p->timer = 0;
            break;
        }
        p->angle = vortex_wrap(p->angle - (p->state == VORTEX_HANG ? 682*(int)p->index : 256));
        p->radius -= 2184;
        if (p->state == VORTEX_HANG) {
            ++p->spin[0];
            p->spin[1] += 6;
            p->spin[2] += 4;
        } else p->spin[2] += 16;
        ++p->timer;
        break;
    case VORTEX_DOWN: /* 0x284090 */
        if (!p->timer++) runway_sfx_emit(47);
        else p->scale -= 8;
        if (p->scale <= 0) {
            p->state = VORTEX_WAIT;
            p->timer = 16;
            p->radius = 0;
            break;
        }
        p->spin[2] += 16;
        p->angle = vortex_wrap(p->angle - 512);
        p->radius = p->scale * 65536 / 450;
        break;
    case VORTEX_WAIT: /* 0x2841bc, shared latch consumed by one waiting bone */
        if (!v->trigger) break;
        if (p->timer) --p->timer;
        else {
            v->trigger = 0;
            p->state = VORTEX_UP;
            p->timer = 0;
        }
        break;
    case VORTEX_UP: /* 0x28421c */
        if (!p->timer++) break;
        if (p->timer > 2) ++p->scale;
        if (p->scale > 489) {
            p->state = VORTEX_CENTER;
            p->timer = 0;
            p->radius = VORTEX_TURN;
            break;
        }
        p->spin[0] = p->spin[2] = 0;
        p->spin[1] += 32;
        p->angle = vortex_wrap(p->angle - 682);
        p->radius = p->scale * VORTEX_TURN / 450;
        if (p->scale >= 401 && vortex_contact(phase, p->angle, p->radius, p->depth, 0x14ccc)) {
            p->state = VORTEX_ATTRACT;
            p->timer = 0;
        }
        break;
    case VORTEX_ATTRACT: { /* 0x283dd0 */
        int next = vortex_next(v, p->kind);
        /* AttractVortexBrain (0x283edc) moves the detached joint in Z. */
        int step = -p->depth / 8;
        p->depth += step > 0x1999 ? 0x1999 : step < -0x1999 ? -0x1999 : step;
        p->spin[1] += 16;
        p->spin[2] += 32;
        if (next >= 0) {
            /* CAnyBone::Connect queues pSetConfigAfterYeild, then yields. */
            p->state = VORTEX_CONNECT;
            runway_sfx_emit(36);
            v->attach_sound = (v->attach_sound + 1) % 3;
            runway_sfx_emit(36 + v->attach_sound);
        } else if (++p->timer > 10) {
            p->state = VORTEX_CENTER;
            p->radius = VORTEX_TURN;
            p->timer = 0;
        }
        break;
    }
    case VORTEX_CONNECT: {
        int next = vortex_next(v, p->kind);
        if (next < 0) {
            p->state = VORTEX_CENTER;
            p->radius = VORTEX_TURN;
            p->timer = 0;
        } else {
            v->config = (unsigned)next;
            ++v->restored;
            p->state = VORTEX_ATTACHED;
        }
        break;
    }
    }
}

/* CGlass::CreateWave, MoveUp and CheckForBonesHit. The generating objects
 * wind up before release. The shatter window is determined by cubic scale. */
static void vortex_glass_step(sidescrl_phase *phase) {
    static const int offset[] = {0, 32, 64, 16, 128, 32, 256};
    vortex_state *v = &phase->vortex;
    unsigned time = v->ticks % v->period;
    if (!time) v->rings_done = 0;

    for (unsigned i = 0; i + 1 < v->ring_count; ++i) {
        vortex_ring *r = &v->rings[i];
        if (r->spawn_frame + r->yield_delay == time) v->trigger = 1;
        if (r->spawn_frame == time) {
            r->cleared = 0;
            r->mask = r->sectors;
            r->angle = vortex_wrap(offset[v->wave_number % 7] * 256 -
                                   (int)(r->speed * r->spawn_frame * 512));
            ++v->wave_number;
            r->scale = 0;
            r->radius = 0;
        }
        if (!r->mask) continue;
        unsigned age = (time + v->period - r->spawn_frame) % v->period;
        if (age < 2) continue;
        if (age >= 542) {
            for (unsigned j = 0; j < 15; ++j)
                if ((r->mask >> j) & 1u) runway_sfx_emit(45);
            r->cleared = 1;
            r->mask = 0;
            ++v->rings_done;
            continue;
        }
        int size = 60 + ((int)age - 2) / 2;
        r->angle = vortex_wrap(r->angle - (int)r->speed * 512);
        r->radius = r->scale * VORTEX_TURN / 460;
        r->scale = size * size * size / 65536;
        if (r->scale < 409 || r->scale > 511) continue;
        unsigned hits = 0;
        for (unsigned j = 0; j < 15; ++j) {
            if (!((r->mask >> j) & 1u)) continue;
            if (age == 482) runway_sfx_emit(46);
            if (!vortex_contact(phase, r->angle + (int)j*0x4000, r->radius, 0, 0x16666)) continue;
            r->mask &= ~(1u << j);
            ++hits;
        }
        /* CheckForBonesHit posts the wave first (0x283506). The new
         * CRedPoof tasks then run (0x283234), followed by one reaction
         * at Hit_GenericVortex (0x274968), even for simultaneous hits. */
        if (hits) {
            for (unsigned j = 0; j < hits; ++j) runway_sfx_emit(26);
            if (v->hit_timeout) continue;
            v->hit_timeout = 60;
            ++phase->hazard_hits;
            runway_sfx_emit(44);
            runway_skel_loose(&phase->skel, 0x6400);
            vortex_detach(v, 1);
        }
    }
}

static void vortex_controller_step(sidescrl_phase *phase, const saturn_pad *pad) {
    vortex_state *v = &phase->vortex;
    if (!v->enabled || v->exit_unlocked) return;
    /* Save the submitted pose before the next controller update.
     * The VDP1 view and collision queries have different clocks. */
    unsigned slot = v->ticks % 4u;
    memcpy(v->display[slot].pieces, v->pieces, sizeof v->pieces);
    v->display[slot].config = v->order[v->config].config;
    v->display[slot].ending = v->ending;
    v->display[slot].angle = v->angle;
    v->display[slot].radius = v->radius;
    v->display[slot].scale = v->scale;
    ++v->ticks;
    int turn = v->velocity;
    vortex_control(v, v->ticks >= 4 ? v->delayed_held : 0, v->delayed_pressed);
    /* Joypad tasks consume alternating controller reports in the NTSC
     * run. Latch the edge once, keep the direction for both updates. */
    v->delayed_pressed = 0;
    if (v->ticks & 1u) {
        v->delayed_pressed = (uint16_t)(pad->held & ~v->delayed_held);
        v->delayed_held = pad->held;
    }
    vortex_glass_step(phase);
    /* CBreaker::Brain yields 60 times from t=0 before splitting the body. */
    if (v->ticks == 59) {
        runway_sfx_emit(44);
        for (unsigned i = 1; i <= 6; ++i) vortex_detach(v, i);
        v->broken = 1;
    } else if (v->ticks >= 4 && !v->ending && v->hit_timeout <= 49) {
        /* Hit_GenericVortex visibly spins in place for ceil(1024/96) yields. */
        v->angle = vortex_wrap(v->angle + (v->broken ? turn : v->velocity));
    }
    if (v->ticks >= 4 && v->blue_z > 0 && !v->ending && v->hit_timeout <= 49 && v->ticks != 59)
        v->blue_z -= 1966;
    /* CBlueHead::Brain (0x282c94), centre pickup descends along Z. */
    if (!phase->skel.died && !v->blue_collected && v->ticks > 4 &&
        vortex_contact(phase, 0, 0, v->blue_z, 4000)) {
        v->blue_collected = 1;
        v->blue_tick = v->ticks;
        runway_sfx_emit(23);
    }
    /* BuzzTheHealthBar yields during the flight. BonesAddSkeletism
     * (0x282ce2) follows it, while the pickup sound precedes it. */
    if (v->blue_collected && v->ticks - v->blue_tick == 120 && !phase->skel.died)
        runway_skel_add(&phase->skel, RUNWAY_SKEL_MAX);
    vortex_project(v->angle, v->radius, &phase->actor.x, &phase->actor.y);
    if (v->hit_timeout) --v->hit_timeout;
    if (v->ticks <= 59 || phase->skel.died) return;
    for (unsigned i = 0; i < v->parts_count; ++i) vortex_part_step(phase, &v->pieces[i]);
    /* LevelSpecificState_Brain / TryEndingVortexLevel (0x27487a, 0x27457c).
     * Recheck the full configuration after the 70 yields. */
    if (!v->broken || v->config || v->restored != 6) {
        v->ending = 0;
        v->scale = 450;
        return;
    }
    if (!v->ending) {
        v->ending = 70;
        if (!v->radial_speed) v->radial_speed = -8065;
    } else if (!--v->ending) {
        v->exit_unlocked = 1;
        runway_sfx_emit(47);
    }
    if (v->scale >= 3) v->scale -= 3;
}

static unsigned vortex_autoplay(const sidescrl_phase *phase) {
    const vortex_state *v = &phase->vortex;
    if (!v->broken || v->radial_speed || v->ending || v->exit_unlocked) return 0;
    /* Leap through the centre as the shard wave crosses the outer orbit. */
    for (unsigned i = 0; i + 1 < v->ring_count; ++i) {
        const vortex_ring *r = &v->rings[i];
        unsigned age = (v->ticks + v->period - r->spawn_frame) % v->period;
        if (r->mask && age >= 430 && age <= 431) return MB_PAD_C;
    }
    /* Intercept the next compatible rising part, allowing for inertia. */
    const vortex_piece *target = NULL;
    for (unsigned i = 0; i < v->parts_count; ++i) {
        const vortex_piece *p = &v->pieces[i];
        if (p->state != VORTEX_UP || vortex_next(v, p->kind) < 0) continue;
        if (!target || target->scale < p->scale) target = p;
    }
    if (!target) return 0;
    int speed = v->velocity + 682;
    int delta = vortex_wrap(target->angle - v->angle + VORTEX_TURN/2) - VORTEX_TURN/2;
    int brake = speed * abs(speed) / (speed < 0 ? 204 : 306);
    if (delta > brake + 2 * speed) return MB_PAD_LEFT;
    return MB_PAD_RIGHT;
}
