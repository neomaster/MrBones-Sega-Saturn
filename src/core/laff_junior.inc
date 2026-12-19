/* /26LAFF, USA. Included after the bounds-checked overlay readers.
 * CJunior::PlayMacro (2945b8) uses 16-byte rows. Each row starts a list of
 * 12-byte CRender commands {object, SoundEvent:ticks, callback}. */
enum {
    JR_APPROACH = 0x2b8720, JR_BACKUP = 0x2b8860,
    JR_CRINGE = 0x2b88a0, JR_LAUGH = 0x2b8910,
    JR_NEXT = 0x206eb4, JR_HIT = 0x2071f0, JR_END = 0x207214,
    JR_LOOP = 0x206f5c, JR_ANCHOR_X = 288
};

/* Loader RandomRange (20488c), shared by the stage manager and the actors. */
static unsigned laff_random(sidescrl_phase *phase, unsigned n) {
    laff_junior *j = &phase->laff.junior;
    j->rng += UINT32_C(0x07050301);
    unsigned value = (unsigned)j->random_table[(j->rng >> 16) & 255u] << 8 |
                     j->random_table[j->rng >> 24];
    return n * value >> 16;
}

static void laff_spectator_pose(sidescrl_phase *phase, laff_spectator *s, unsigned status) {
    if (status == 2) s->animation = 0x289048;       /* SkelBoo */
    else if (status == 3) s->animation = 0x28b93c;  /* SkelCheer */
    else {
        const uint8_t *anim = overlay_at(phase, (status ? 0x2b89b8u : 0x2b89a8u) +
                                       4u * s->variant, 4);
        s->animation = anim ? layout_word(anim) : 0;
        s->variant = (s->variant + 1u) & 3u;
    }
    s->age = 0;
}

/* The object list follows construction order. New arrivals from the two
 * seating rows are interleaved, even though the layout lists each row in
 * full. Give each delay to the actor that actually calls RandomRange. */
static void laff_audience_react(sidescrl_phase *phase) {
    laff_junior *j = &phase->laff.junior;
    unsigned order[sizeof j->spectators / sizeof j->spectators[0]];
    unsigned count = 0;
    for (unsigned i = 0; i < phase->laff.skel_count; ++i) {
        const laff_spectator *s = &j->spectators[i];
        if (!s->active) continue;
        unsigned k = count++;
        while (k && j->spectators[order[k - 1]].born > s->born) {
            order[k] = order[k - 1];
            --k;
        }
        order[k] = i;
    }
    unsigned first = 31;
    for (unsigned k = 0; k < count; ++k) {
        laff_spectator *s = &j->spectators[order[k]];
        s->delay = 1u + laff_random(phase, 30);
        if (s->delay < first) {
            first = s->delay;
            j->first_reaction = order[k];
        }
    }
    /* The first spectator to finish 200 reaction ticks calls ChangeBrains.
     * The other actors see the switch at their next ObjYield. */
    if (count && j->reaction != 3) j->reaction_time += first + 1u;
    j->reaction_pending = 0;
}

/* The 80 layout entries are not all live at once. Camera-relative activation
 * and retention ranges are calibrated from constructor calls and reaction
 * counts in the US replay. This matters for the next PickJoke random draw. */
static void laff_audience_step(sidescrl_phase *phase, int camera) {
    laff_junior *j = &phase->laff.junior;
    /* 294a7c, 294b1c, 294b9c each select a delay only on brain entry. */
    if (j->reaction_pending) laff_audience_react(phase);
    for (unsigned i = 0; i < phase->laff.skel_count; ++i) {
        laff_spectator *s = &j->spectators[i];
        int dx = phase->laff.skel_x[i] - camera;
        if (dx < -512 || dx > 700) {
            s->active = 0;
            continue;
        }
        if (!s->active) {
            /* Constructor bursts at 29484c recur on an eight-yield scan.
             * Approximate the scan phase by accounting for the first
             * stalled yield of each walk (see laff_junior_step). */
            if ((phase->frames - phase->laff.good_jokes) % 8u) continue;
            /* CLaffSkel constructor 294898..2948d0. */
            s->active = 1;
            s->born = phase->frames;
            s->flip = (int)(laff_random(phase, 65536u) & 1u);
            s->variant = laff_random(phase, 3);
            s->period = 120u + laff_random(phase, 120);
            laff_spectator_pose(phase, s, 0);
            /* At InitJoke the loader has already advanced the idle clocks.
             * Ten layout entries per tick, with Junior in the first slot. */
            if (!phase->frames) s->age = 81u - (i + 1u) / 10u;
            s->delay = j->reaction_time ? 1u + laff_random(phase, 30) : 0;
        } else if (s->delay && !--s->delay) {
            laff_spectator_pose(phase, s, j->reaction);
        } else if (++s->age >= s->period && !j->reaction_time) {
            laff_spectator_pose(phase, s, 0);
        }
    }
    if (j->reaction != 3 && j->reaction_time && !--j->reaction_time) {
        const laff_spectator *first = &j->spectators[j->first_reaction];
        j->reaction = 0;
        for (unsigned i = 0; i < phase->laff.skel_count; ++i) {
            laff_spectator *s = &j->spectators[i];
            if (!s->active) continue;
            if (s->born < first->born || (s->born == first->born && i < j->first_reaction))
                s->delay = 1;
            else laff_spectator_pose(phase, s, 0);
        }
    }
    /* CRender::Play (2a75e4) precedes the displayed VDP1 list by two
     * retraces. Idle holds its third pose. Reactions loop fifteen poses. */
    for (unsigned i = 0; i < phase->laff.skel_count; ++i) {
        laff_spectator *s = &j->spectators[i];
        if (!s->active) continue;
        unsigned pose = s->age / 6u;
        if (s->animation >= 0x29202c) pose = pose < 2 ? pose : 2;
        else pose %= 15u;
        /* A newly selected clip starts drawing on its first yield.
         * Until then retain the previous leaf (including a held idle). */
        unsigned slot = phase->frames % 3u;
        if (s->born == phase->frames) {
            s->submitted[0] = s->submitted[1] = s->submitted[2] = s->animation + 12u * pose;
        } else {
            s->submitted[slot] = s->age ? s->animation + 12u * pose
                                         : s->submitted[(slot + 2u) % 3u];
        }
    }
}

static int laff_junior_frame(sidescrl_phase *phase, uint32_t frame, int emit) {
    const uint8_t *row = overlay_at(phase, frame, 12);
    if (!row) return -1;
    unsigned cue = layout_word(row + 4);
    if (!(cue & 65535u) || !overlay_at(phase, layout_word(row), 16)) return -1;
    phase->laff.junior.frame = frame;
    phase->laff.junior.duration = cue & 65535u;
    if (emit && (cue >> 16)) runway_sfx_emit(cue >> 16);
    return 0;
}

static int laff_junior_macro(sidescrl_phase *phase, uint32_t macro, int emit) {
    laff_junior *j = &phase->laff.junior;
    const uint8_t *row = overlay_at(phase, macro, 16);
    if (!row || layout_word(row + 4) > 3 ||
        laff_junior_frame(phase, layout_word(row), emit)) return -1;
    j->macro = macro;
    j->distance = layout_word(row + 4);
    j->world_x -= (int32_t)layout_word(row + 8) / 1024;
    return 0;
}

static int laff_junior_load(sidescrl_phase *phase, cdimage *cd) {
    laff_junior *j = &phase->laff.junior;
    void *loader = NULL;
    size_t size = 0;
    if (phase->laff.skel_count != sizeof j->spectators / sizeof j->spectators[0] ||
        resource_load(cd, "/02", &loader, &size)) return -1;
    if (size < 0x1461cu + 1024u * 4u) {
        free(loader);
        return -1;
    }
    memcpy(j->random_table, (const uint8_t *)loader + 0x8528, sizeof j->random_table);
    for (unsigned i = 0; i < 1024; ++i)
        j->sine[i] = (int16_t)layout_word((const uint8_t *)loader + 0x1461c + i * 4);
    free(loader);
    /* The US trace at InitJoke (2b680c) is 80 retraces past the first
     * CJunior frame. The second pause clip has already started by then. */
    j->world_x = phase->laff.junior_x;
    j->y = phase->laff.junior_y - 1;
    if (laff_junior_macro(phase, JR_APPROACH + 16, 0)) return -1;
    unsigned age = 17;
    while (age >= j->duration) {
        age -= j->duration;
        if (laff_junior_frame(phase, j->frame + 12, 0)) return -1;
    }
    j->duration -= age;
    j->breath = 71;
    /* Two random draws per bone, three per active CLaffSkel and two for
     * the initial idle animation, immediately before the first PickJoke. */
    j->rng = 42u * UINT32_C(0x07050301);
    laff_audience_step(phase, phase->initial.start_x - JR_ANCHOR_X + (int)SCR_W / 2);
    laff_random(phase, 1);
    laff_random(phase, 1);
    return 0;
}

static void laff_junior_react(sidescrl_phase *phase, int correct) {
    laff_junior *j = &phase->laff.junior;
    /* 294b42 ignores another bad joke while the crowd is still booing.
     * The winning reaction at 294bb6 has no timeout. */
    if (!correct && j->reaction == 2 && j->reaction_time) return;
    j->reaction = correct ? (unsigned)correct : 2u;
    j->reaction_time = 200; /* CLaffSkel::GoodJokeBrain / BadJokeBrain */
    j->reaction_pending = 1;
    if (!correct) return; /* ToldBadJoke sets only the crowd status. */
    uint32_t address = correct == 3 ? JR_LAUGH : JR_CRINGE;
    for (unsigned i = 0; i < 8; ++i, address += 16) {
        const uint8_t *row = overlay_at(phase, address, 16);
        if (!row || !layout_word(row)) break;
        if (layout_word(row + 4) == j->distance) {
            /* LaffBrain (29473e) waits for the current clip to finish.
             * CringeBrain replaces it immediately. The first and second
             * clips share a yield at the handoff in the US recording. */
            if (correct == 3) j->pending_laugh = address;
            else if (!laff_junior_macro(phase, address, 1)) {
                j->first_cringe = address;
                ++j->duration;
            }
            break;
        }
    }
}

/* InitNewJoke (2b6cc4), TellingNextPart (2b6d7c) and MeterActiveBrain
 * (2b6be8). Automatic replies do not advance the needle. */
static void laff_meter_step(sidescrl_phase *phase) {
    laff_junior *j = &phase->laff.junior;
    if (!phase->laff.walk) j->meter_parts = phase->laff.parts;
    if (!j->meter_parts || phase->laff.bank >= 63 || phase->laff.current >= 6) return;
    unsigned progress = 0;
    const uint8_t *row = overlay_at(phase, 0x2c247c + phase->laff.bank * 132, 132);
    if (!row) return;
    for (unsigned i = 0; i < phase->laff.joke_part && i < 6; ++i)
        if (!(layout_word(row + 16 + i * 20) & 4u)) ++progress;
    /* The last joke releases the needle on the first exit step.
     * Earlier jokes latch it until the walk to the next microphone ends. */
    if ((phase->laff.walk && phase->laff.good_jokes < 8) ||
        (!phase->laff.walk && phase->laff.good_jokes == 8)) progress = j->meter_parts;
    if (phase->laff.elapsed > layout_word(row + 20 + phase->laff.current * 20) + 90u)
        progress = 0;
    int delta = (int)(progress * (512u / j->meter_parts)) - j->needle;
    j->needle += delta / 16 ? delta / 16 : (delta > 0) - (delta < 0);
    /* 2b6c98 updates both oscillators. The submitted angle reaches
     * the display three frames after the source tick. */
    unsigned tick = phase->frames - 1u;
    j->meter_angle[tick & 3u] = (uint16_t)(j->needle +
        j->sine[(tick * 32u) & 1023u] / 32 + j->sine[(tick * 41u) & 1023u] / 10);
}

static int laff_camera(const sidescrl_phase *phase) {
    int x = phase->laff.good_jokes == 8 && phase->laff.walk > 30 ? (1023 - phase->laff.walk_start) / 1024
                                       : (1023 - phase->laff.world_x) / 1024;
    return x > JR_ANCHOR_X ? x - JR_ANCHOR_X : 0;
}

/* GotHitByJuniorBrain, 29e090. Validate the six drops and both legal
 * attachment slots per configuration before the first frame. */
enum { LAFF_CONFIG_TABLE = 0x2c2120, LAFF_FLOOR = -194968 };

static const uint8_t *laff_config(const sidescrl_phase *p, uint32_t config) {
    const uint8_t *table = overlay_at(p, LAFF_CONFIG_TABLE, 16 * 40);
    if (table && config)
        for (unsigned i = 0; i < 16; ++i)
            if (layout_word(table + i*40) == config) return table + i*40;
    return NULL;
}

static int laff_fragments_load(sidescrl_phase *p) {
    const uint8_t *pieces = overlay_at(p, 0x2c0f8c, 6 * 8);
    const uint8_t *table = overlay_at(p, LAFF_CONFIG_TABLE, 16 * 40);
    if (!pieces || !table) return -1;
    for (unsigned i = 0; i < 16; ++i) {
        const uint8_t *row = table + 40*i;
        const uint8_t *cfg = overlay_at(p, layout_word(row), 72);
        if (!cfg || (int32_t)layout_word(cfg + 68) < -0x20000 ||
            (int32_t)layout_word(cfg + 68) > 0x20000) return -1;
        for (unsigned slot = 16; slot <= 28; slot += 12)
            if (layout_word(row + slot) && !laff_config(p, layout_word(row + slot + 8))) return -1;
    }
    uint32_t config = p->initial.config;
    for (unsigned i = 0; i < LAFF_FRAGMENTS; ++i) {
        const uint8_t *row = laff_config(p, config);
        if (!row) return -1;
        uint32_t node = layout_word(row + 8);
        if (node < 0x2c12b0u || (node - 0x2c12b0u) % 168u ||
            (node - 0x2c12b0u) / 168u >= 21u) return -1;
        laff_fragment *f = &p->laff.junior.fragments[i];
        f->kind = layout_word(row + 12);
        for (unsigned k = 0; k < 6; ++k)
            if (layout_word(pieces + k*8 + 4) == f->kind) f->model = layout_word(pieces + k*8);
        if (!overlay_at(p, f->model, 8)) return -1;
        config = layout_word(row + 4);
    }
    return laff_config(p, config) ? 0 : -1;
}

static void laff_sample_motion(const sidescrl_phase *p, stage_body_pose *pose, unsigned delay);

/* The node in BoneOrder (+8) identifies the moving joint before the
 * configuration changes. Read the submitted pose, not a fixed launch
 * point from the first idle. The reference frame is the grounded torso. */
static void laff_launch(sidescrl_phase *p, const uint8_t *row, laff_fragment *f) {
    const uint8_t *cfg = overlay_at(p, layout_word(row), 72);
    uint32_t node = layout_word(row + 8);
    stage_body_pose pose = {0};
    pose.config = layout_word(row);
    pose.rotation[1] = 256;
    pose.scale = 256;
    pose.origin[1] = -(int32_t)layout_word(cfg + 68);
    laff_sample_motion(p, &pose, 3);
    int32_t pts[FINALE_BODY_JOINTS][3];
    unsigned joint = (node - 0x2c12b0u) / 168u;
    int count = stage_body_joints(p->scene_body, &pose, pts);
    if (count > 0 && joint < (unsigned)count) {
        f->x = pts[joint][0];
        f->y = pts[joint][1];
    }
}

/* Settle into the floor pivot with the short damping step observed
 * on the rear arm. This is a fit to the landing, not the flight speed. */
static void laff_slide(laff_fragment *f) {
    f->vx = -f->x / 16 - 144;
    f->vy = 788 - f->y / 16;
    f->x += f->vx;
    f->y += f->vy;
}

static void laff_fall(const sidescrl_phase *p, laff_fragment *f, unsigned index, unsigned age) {
    static const int rest[][2] = {
        {80996,3449}, {-8472,288}, {99799,8293}, {-9866,7122}, {129333,6235}, {-34250,8632}
    };
    if (!f->live) {
        f->vx = (13107 + 1966 * (int)index) * (index & 1 ? -1 : 1);
        f->vy = 14417;
        f->live = 1;
        f->settled = f->arrived = f->sliding = 0;
        return;
    }
    if (f->settled) {
        /* The spine and pelvis tip after 17 idle yields. Cooldown stops
         * on the tip and the second landing, unless attraction has already
         * taken control. A short cooldown can interrupt this second fall. */
        int rest_age = f->settled++;
        if (f->sliding && rest_age == 1) f->y += 8192;
        if (f->kind != 4 && f->kind != 8) return;
        if (rest_age == 18 || rest_age == 24) {
            if (age + 1 < f->attract) ++f->attract;
        } else if (rest_age >= 20 && rest_age < 24) {
            f->y -= (rest_age - 19) * 1101;
        } else if (rest_age == 25) f->y += 8192;
        return;
    }
    /* A rear arm inside the boundary rebounds, but after walking it
     * slides directly onto the floor. The last short step is a yield
     * before OnFloorBrain moves the pivot up by half a unit (0x2000). */
    int rear_wall = p->laff.world_x + f->x < -(int)p->initial.start_x * 1024;
    if (f->sliding) {
        if (f->y < -0x2200) {
            laff_slide(f);
            return;
        }
        f->vx = f->vy = 0;
        f->settled = 1;
        ++f->attract;
        return;
    }
    f->vx = f->vx * 220 >> 8;
    f->x += f->vx < -13107 ? -13107 : f->vx;
    /* The left limit is aligned to the whole camera pixel. Test the
     * candidate X before applying the 0x1999 inward push. */
    if (f->x + p->laff.world_x % 1024 < -13 * 1024) f->x += 6553;
    if (f->y >= 165000) f->vy = -f->vy;
    if (f->y <= 1456) {
        if (index == 1 && rear_wall && f->vy < 0 && f->vy > -25000) {
            f->vy = -f->vy;
        } else if (index == 1 && f->vy < 0) {
            f->sliding = 1;
            laff_slide(f);
            return;
        } else if (index == 1 || (f->vy <= 6553 && f->vy >= -6553)) {
            f->x = rest[index][0];
            f->y = rest[index][1];
            f->settled = 1;
            ++f->attract;
            return;
        } else {
            f->rate_y = -f->rate_y;
            f->rate_z = -f->rate_z;
            f->vy = (-f->vy * 100) >> 8;
            f->y += 13107;
            runway_sfx_emit(0x13);
        }
    }
    f->vy -= 1101;
    f->y += f->vy < -13107 ? -13107 : f->vy;
}

/* CAnyBone::AttractBrain (2a4db8). The initial arc uses a 1/32
 * correction, then the piece homes on the currently available joint.
 * A piece inside the radius can still be waiting for its parent. */
static int laff_limit(int delta, int bound) {
    return delta < -bound ? -bound : delta > bound ? bound : delta;
}

static void laff_attract(laff_fragment *f, unsigned ticks, int lift) {
    int upper = f->kind == 2 || f->kind == 8;
    int dx = (upper ? 0 : -1024) - f->x;
    int dy = lift + (upper ? 30720 : -512) - f->y;
    if (!ticks) runway_sfx_emit(0x20);
    if (ticks < 13) {
        f->x += laff_limit(dx / 32, 13107);
        f->y += 13107 - 1101 * (int)(ticks + 1);
    } else if ((dx >> 8)*(dx >> 8) + (dy >> 8)*(dy >> 8) <= 0x28a4) {
        f->arrived = 1;
    } else {
        f->x += laff_limit(dx / 8, 6553);
        f->y += laff_limit(dy / 8, 6553);
    }
}

/* CLaffriotAnyBone::LaffriotInAirBrain (2a683c) uses a 10.8 angular
 * accumulator. A bounce reverses both rates, not the facing of the model.
 * All links share one matrix until CanIConnect has accepted the piece. */
static void laff_fragment_rotate(const laff_junior *j, laff_fragment *f,
                                 unsigned age, unsigned drop, int rest_age) {
    if (age < f->attract) {
        int axial = f->kind == 4 || f->kind == 8;
        int airborne = !f->settled || (axial && rest_age >= 19 && rest_age <= 23);
        if (airborne) {
            if (rest_age && age + 1 == f->attract) return;
            f->angle_y = (f->angle_y + f->rate_y) & 0x3ffff;
            f->angle_z = (f->angle_z + f->rate_z) & 0x3ffff;
            f->yaw = f->angle_y >> 8;
            f->roll = f->angle_z >> 8;
            /* The first yield still presents the identity matrix. */
            if (age != drop && rest_age != 19 && age + 1 < f->attract) {
                f->rotation[1] = f->yaw;
                f->rotation[2] = f->roll;
            }
        } else if (rest_age && age + 1 < f->attract) {
            /* OnFloorBrain (2a5576..2a566a). The wobble restarts on landing. */
            if (axial && (rest_age == 18 || rest_age == 24)) return;
            unsigned step = (unsigned)(rest_age - 1);
            f->yaw += 12;
            f->roll = j->sine[(step * 128) & 1023u] >> 2;
            f->rotation[1] = f->yaw;
            f->rotation[2] = f->roll + 256;
        }
        return;
    }
    /* AttractBrain composes before increment on the rise (2a4f00),
     * after increment during homing (2a514a). Waiting for a parent
     * transfers half the signed roll rate to X (2a5234..2a52c8). */
    if (f->arrived) {
        f->rotation[0] += f->attract_spin / 2;
        f->yaw += 20;
    } else {
        if (age - f->attract < 13) {
            f->rotation[1] = f->yaw;
            f->rotation[2] = f->roll;
        }
        f->yaw += 20;
        f->roll += f->attract_spin;
        if (age - f->attract < 13) return;
    }
    f->rotation[1] = f->yaw;
    f->rotation[2] = f->roll;
}

static void laff_submit_fragments(sidescrl_phase *p) {
    laff_junior *j = &p->laff.junior;
    unsigned slot = p->frames % 4;
    j->submitted[slot].config = p->body_config;
    for (unsigned i = 0; i < LAFF_FRAGMENTS; ++i) {
        const laff_fragment *f = &j->fragments[i];
        j->submitted[slot].part[i].live = f->live;
        if (!f->live) continue;
        j->submitted[slot].part[i].x = f->x;
        j->submitted[slot].part[i].y = f->y;
        memcpy(j->submitted[slot].part[i].rotation, f->rotation, sizeof f->rotation);
    }
}

static void laff_scatter_step(sidescrl_phase *p) {
    laff_junior *j = &p->laff.junior;
    if (!j->scatter) return;
    unsigned age = j->scatter++;
    if (age == 1) {
        laff_random(p, 1);
        laff_random(p, 1);
        j->attached = 0;
        j->lift = 0;
    }
    if (age <= 12) {
        /* The opening pose dispatches on the odd yield, except for the
         * second arm. Once Bones has walked, launch and impulse share a yield. */
        int opening = p->laff.world_x == -(int)p->initial.start_x * 1024;
        laff_fragment *f = &j->fragments[(age - 1) / 2];
        if (!!(age & 1u) == opening) {
            unsigned seed = laff_random(p, 65536u); /* 2a46b8, field +70 */
            f->attract_spin = 16 + (int)(seed & 15u);
            if (seed & 0x1000) f->attract_spin = -f->attract_spin;
        }
        if (!(age & 1u)) {
            /* 2a67a4 and 2a68aa. Count active physics ticks only. */
            unsigned cooldown = 60 + (laff_random(p, 65536u) & 15u);
            f->attract = age + cooldown + 2;
            f->angle_y = 0;
            f->angle_z = 0x8000;
            f->rate_y = 0x1000;
            f->rate_z = 0x1000 + (int)laff_random(p, 0x2000);
            memset(f->rotation, 0, sizeof f->rotation);
        }
        if (opening ? age == 4 || ((age & 1u) && age != 3) : !(age & 1u)) runway_sfx_emit(0x0d);
    }
    const uint8_t *row = laff_config(p, p->body_config);
    if (!row) return;
    uint32_t next = 0;
    for (unsigned i = 0; i < LAFF_FRAGMENTS; ++i) {
        laff_fragment *f = &j->fragments[i];
        unsigned drop = 3 + i*2;
        if (age < drop || (age > drop && !f->live)) continue;
        if (age == drop) {
            laff_launch(p, row, f);
            p->body_config = layout_word(row + 4);
        }
        int rest_age = age == drop ? 0 : f->settled;
        if (age < f->attract) {
            if (!rest_age || age + 1 < f->attract) laff_fall(p, f, i, age);
        } else if (!f->arrived) laff_attract(f, age - f->attract, j->lift);
        if (f->arrived) {
            int upper = f->kind == 2 || f->kind == 8;
            f->x = upper ? 0 : -1024;
            f->y = j->lift + (upper ? 30720 : -512);
        }
        laff_fragment_rotate(j, f, age, drop, rest_age);
        if (next || !f->arrived) continue;
        for (unsigned slot = 16; slot <= 28; slot += 12) {
            if (layout_word(row + slot) != f->model) continue;
            next = layout_word(row + slot + 8);
            f->live = 0;
            break;
        }
    }
    if (!next) return;
    /* 2a5830..2a5860. Only one joint binds per yield. The new height
     * changes the target for the remaining pieces on the following tick. */
    const uint8_t *old_cfg = overlay_at(p, p->body_config, 72);
    const uint8_t *new_cfg = overlay_at(p, next, 72);
    j->lift += (int32_t)layout_word(old_cfg + 68) - (int32_t)layout_word(new_cfg + 68);
    p->body_config = next;
    runway_sfx_emit(0x24 + (++j->attached % 3));
    if (next == p->initial.config) {
        j->scatter = 0;
        p->laff.ready = p->frames + 3;
    }
}

/* A pose callback reaches SoundEvent before the breathing task on the
 * same field. Select the breath on its own clock, then submit it last. */
static int laff_junior_advance(sidescrl_phase *phase) {
    laff_junior *j = &phase->laff.junior;
    /* ChangeBrains (29478e) preempts the previous pose's callback, even
     * if the pose would have ended or hit Bones on this very field. */
    if (phase->laff.reaction == 1 || !j->duration || --j->duration) return 0;
    const uint8_t *row = overlay_at(phase, j->frame, 24);
    const uint8_t *macro = overlay_at(phase, j->macro, 32);
    if (!row || !macro) return 0;
    unsigned callback = layout_word(row + 8);
    if (callback == JR_NEXT || callback == JR_HIT) {
        (void)laff_junior_frame(phase, j->frame + 12, 1);
        if (j->macro >= JR_CRINGE && j->macro < JR_LAUGH &&
            !layout_word(macro + 16) && layout_word(row + 20) == JR_END)
            ++j->duration;
        if (callback == JR_HIT) {
            return 1;
        }
    } else if (callback == JR_END) {
        if (layout_word(row + 4) >> 16) runway_sfx_emit(layout_word(row + 4) >> 16);
        uint32_t next = j->macro + 16;
        if (j->pending_laugh) {
            next = j->pending_laugh;
            j->pending_laugh = 0;
        } else {
            j->world_x -= (int32_t)layout_word(macro + 12) / 1024;
            if (!layout_word(macro + 16)) {
                next = j->macro < JR_BACKUP ? JR_BACKUP : JR_APPROACH;
                /* The yield at 2946da belongs to ChangeBrains, not
                 * CJunior::ObjYield, so it does not age the breath. */
                if (j->macro >= JR_CRINGE && j->macro < JR_LAUGH) ++j->breath;
            }
        }
        if (!laff_junior_macro(phase, next, 1)) {
            if (next == j->first_cringe + 16 && j->duration > 1) --j->duration;
        }
    } else if (callback == JR_LOOP) {
        (void)laff_junior_frame(phase, layout_word(macro), 1);
    }
    return 0;
}

static int laff_junior_step(sidescrl_phase *phase) {
    laff_junior *j = &phase->laff.junior;
    /* Keep the submitted world position paired with its texture even
     * when PlayMacro changes both the clip and X on the same tick. */
    unsigned slot = j->ticks & 1u;
    j->clips[slot].frame = j->frame;
    j->clips[slot].macro = j->macro;
    j->clips[slot].world_x = j->world_x;
    int left = laff_camera(phase);
    laff_meter_step(phase);
    if (!j->ticks++) laff_random(phase, 3); /* pre-anchor ObjYield at t=-21 */
    laff_audience_step(phase, left + (int)SCR_W / 2);
    laff_scatter_step(phase);
    /* The first transfer during the walk stalls one yield. In the US
     * trace the motion clock catches up after about 10 fields plus 12
     * per 80 kB block. The final walk has no bank transfer. */
    if (phase->laff.walk && phase->laff.good_jokes < 8) {
        if (phase->laff.walk == 1) ++j->breath;
        if (phase->laff.walk == 10u + 12u * phase->laff.transfer[phase->laff.bank] &&
            j->breath > 1) --j->breath;
    }
    unsigned breath_cue = 0;
    if (!--j->breath) {
        const uint8_t *sound = overlay_at(phase, 0x29455c + 4u * laff_random(phase, 3), 4);
        if (sound) breath_cue = layout_word(sound);
        j->breath = 93;
    }
    int hit = laff_junior_advance(phase);
    if (breath_cue) runway_sfx_emit(breath_cue);
    return hit;
}

/* Junior switches between CPU-side compressed frames and textures already
 * uploaded from 04STXT. Both references carry a 16-byte texture header. */
static const uint8_t *laff_sprite_pixels(const sidescrl_phase *phase, uint32_t addr,
                                         unsigned w, unsigned h, uint8_t *scratch) {
    const uint8_t *src;
    size_t bytes;
    if (addr >= 0x25c08000u) {
        size_t offset = addr - 0x25c08000u;
        if (!phase->textures || offset > phase->textures_size) return NULL;
        src = (const uint8_t *)phase->textures + offset;
        bytes = phase->textures_size - offset;
    } else {
        src = overlay_at(phase, addr, 16);
        if (!src) return NULL;
        bytes = phase->code_size - (addr - 0x232000u);
    }
    unsigned count = w * h;
    if (bytes < 16 || layout_word(src) != ((w << 16) | h) ||
        layout_word(src + 12) != 0x56789abcu ||
        (layout_word(src + 8) >> 16) * 4u != count) return NULL;
    int uncompressed = src[10] || src[11];
    src += 16;
    bytes -= 16;
    if (uncompressed) return bytes >= count ? src : NULL;
    unsigned written = 0;
    for (size_t pos = 0; pos < bytes;) {
        unsigned op = src[pos++], n = op >> 1;
        if (!op) return written == count ? scratch : NULL;
        if (!n || n > count - written) return NULL;
        if (op & 1) {
            if (n > bytes - pos) return NULL;
            memcpy(scratch + written, src + pos, n);
            pos += n;
        } else {
            memset(scratch + written, 0, n);
        }
        written += n;
    }
    return NULL;
}

static void laff_render_sprite(sidescrl_phase *phase, uint32_t frame, int x, int y, int flip,
                               const uint8_t *palette, unsigned scaled) {
    const uint8_t *row = overlay_at(phase, frame, 12);
    const uint8_t *obj = row ? overlay_at(phase, layout_word(row), 16) : NULL;
    const uint8_t *leaf = obj ? overlay_at(phase, layout_word(obj + 12), 28) : NULL;
    if (!leaf || (layout_word(obj) != 0x2a7754 && layout_word(obj) != 0x206010) ||
        layout_word(leaf + 16) != 0x04a00000) return;
    unsigned size = layout_word(leaf + 20);
    unsigned w = (size >> 8) * 8u, h = size & 255u;
    uint8_t scratch[128 * SCR_H];
    if (!w || !h || w > 128 || h > SCR_H) return;
    int ox = (int16_t)(layout_word(leaf) >> 16);
    int oy = (int16_t)layout_word(leaf);
    int left = x - (flip ? (int)w - ox : ox);
    int top = y - oy;
    if (left >= (int)SCR_W || left + (int)(w + scaled) <= 0 ||
        top >= (int)SCR_H || top + (int)(h + scaled) <= 0)
        return;
    const uint8_t *src = laff_sprite_pixels(phase, layout_word(leaf + 8), w, h, scratch);
    if (!src) return;
    /* VDP1 CMDCTRL=1 includes both destination endpoints. At 1:1
     * the span gains one pixel on each axis, repeating the centre
     * texel. CMDCTRL=0 HUD textures keep their original dimensions. */
    for (unsigned sy = 0; sy < h + scaled; ++sy) {
        unsigned v = sy - (scaled && sy >= (h + 1u) / 2u);
        unsigned dy = (unsigned)(top + (int)sy);
        if (dy >= SCR_H) continue;
        for (unsigned sx = 0; sx < w + scaled; ++sx) {
            unsigned u = sx - (scaled && sx >= (w + 1u) / 2u);
            unsigned dx = (unsigned)(left + (int)sx);
            if (dx >= SCR_W) continue;
            unsigned color = src[v * w + (flip ? w - u - 1u : u)];
            if (!color) continue;
            uint8_t *dst = phase->frame_rgba + (dy * SCR_W + dx) * 4u;
            memcpy(dst, palette + color * 4u + 1u, 3);
            dst[3] = 255;
        }
    }
}

static void laff_sprite(sidescrl_phase *phase, uint32_t frame, int x, int y, int flip,
                        const uint8_t *palette) {
    laff_render_sprite(phase, frame, x, y, flip, palette, 0);
}

static void laff_scaled_sprite(sidescrl_phase *phase, uint32_t frame, int x, int y, int flip,
                               const uint8_t *palette) {
    laff_render_sprite(phase, frame, x, y, flip, palette, 1);
}

/* The VDP2 scroll register lags behind the world-space controller.
 * Keep the audience activation clock independent of the displayed view. */
static int laff_display_camera(const sidescrl_phase *phase) {
    unsigned delay = 4;
    if (phase->laff.walk && phase->laff.good_jokes < 8 &&
        phase->laff.walk <= 10 + 12 * phase->laff.transfer[phase->laff.bank]) delay = 3;
    int32_t world = phase->laff.positions[(phase->frames + 5 - delay) % 5];
    if (phase->laff.good_jokes == 8 && phase->laff.walk > 30) world = phase->laff.walk_start;
    int x = -world / 1024;
    return x > JR_ANCHOR_X ? x - JR_ANCHOR_X : 0;
}

/* CJunior::LaffBrain (29470c..294724) loads BluePalette1..4 before
 * waiting for the current clip to end. Each stream writes seven tones
 * into the crowd bank. Its trailing white entry is common to all four. */
static const uint8_t *laff_audience_palette(const sidescrl_phase *phase, uint8_t *blue) {
    const uint8_t *base = phase->palette + 2 * 1024;
    const laff_junior *j = &phase->laff.junior;
    if (j->reaction != 3 || j->reaction_pending) return base;
    static const uint32_t streams[] = {0x285560, 0x285588, 0x2855b4, 0x2855e0};
    memcpy(blue, base, 1024);
    for (unsigned i = 0; i < 4; ++i) {
        const uint8_t *stream = overlay_at(phase, streams[i], 32);
        if (!stream) return base;
        unsigned index = layout_word(stream);
        if (index < 0x200 || index > 0x2f9) return base;
        for (unsigned k = 0; k < 7; ++k) {
            const uint8_t *rgb = stream + 4u + k * 4u;
            uint8_t *dst = blue + (index - 0x200u + k) * 4u;
            dst[1] = rgb[3];
            dst[2] = rgb[2];
            dst[3] = rgb[1];
        }
    }
    return blue;
}

static void laff_junior_draw(sidescrl_phase *phase) {
    const laff_junior *j = &phase->laff.junior;
    int left = laff_display_camera(phase);
    uint8_t blue[1024];
    const uint8_t *audience = laff_audience_palette(phase, blue);
    for (unsigned i = 0; i < phase->laff.skel_count; ++i) {
        const laff_spectator *s = &j->spectators[i];
        /* 2948a4..2948b4 subtracts 0x800 world units for a mirrored
         * spectator. VDP1 sets the origin to (159,111). */
        int x = phase->laff.skel_x[i] - left - 1 + 2 * s->flip;
        if (!s->active || x < -40 || x >= (int)SCR_W + 40) continue;
        uint32_t frame = s->submitted[(phase->frames + 1u) % 3u];
        if (frame)
            laff_scaled_sprite(phase, frame, x, phase->laff.skel_y[i] - 1,
                               s->flip, audience);
    }
    /* Junior+0x48 reaches VDP1 two fields later. The first Cringe
     * (2946b4) and the laugh loop (2946fc) submit their next texture
     * one yield before the sound callback. Do not advance that callback. */
    unsigned slot = j->ticks & 1u, recent = slot ^ 1u;
    if (!j->clips[slot].frame || j->clips[recent].macro >= JR_LAUGH ||
        (j->clips[slot].macro == j->first_cringe &&
         j->clips[slot].macro == j->clips[recent].macro))
        slot = recent;
    uint32_t frame = j->clips[slot].frame;
    int x = frame ? j->clips[slot].world_x : j->world_x;
    laff_scaled_sprite(phase, frame ? frame : j->frame, x - left - 1, j->y, 0,
                       phase->palette + 3 * 1024);
}

/* The three HUD layers share one pivot. Keep the bulb palette changes
 * local to the HUD so composing a second frame cannot recolor the crowd. */
static void laff_meter_draw(sidescrl_phase *phase) {
    const laff_junior *j = &phase->laff.junior;
    unsigned parts = j->meter_parts ? j->meter_parts : phase->laff.parts;
    const uint8_t *meters = overlay_at(phase, 0x2c4580, 24);
    const uint8_t *bulbs = overlay_at(phase, 0x2c4598, 36);
    if (!meters || !bulbs || parts < 2 || parts > 5) return;
    uint8_t lit[1024];
    memcpy(lit, phase->palette + 2 * 1024, sizeof lit);
    /* 2b6cc4 changes the bulb palette at the next joke, or on victory. */
    unsigned score = phase->laff.good_jokes;
    if (phase->laff.walk && score && score < 8) --score;
    for (unsigned i = 1; i <= score && i <= 8; ++i) {
        const uint8_t *stream = overlay_at(phase, layout_word(bulbs + i * 4), 36);
        if (!stream) continue;
        for (unsigned k = 0; k < 4; ++k) {
            unsigned index = layout_word(stream + k * 8) & 255u;
            const uint8_t *rgb = stream + k * 8 + 4;
            lit[index * 4 + 1] = rgb[3];
            lit[index * 4 + 2] = rgb[2];
            lit[index * 4 + 3] = rgb[1];
        }
    }
    laff_sprite(phase, 0x26ea38, 44, 206, 0, lit);
    laff_sprite(phase, layout_word(meters + parts * 4), 44, 206, 0, phase->palette + 1024);
    /* Rlaffmesh (0x294c00) transforms corners about (-115,91).
     * The SH-2 shift at 0x213ec4 rounds negative coordinates down. */
    const uint8_t *rec = overlay_at(phase, 0x2804d4, 16 + 128 * 128);
    if (!rec || layout_word(rec) != 0x00800080 || layout_word(rec + 12) != 0x56789abc) return;
    unsigned angle = j->meter_angle[(phase->frames + 1u) & 3u];
    int sn = j->sine[angle & 1023u], cs = j->sine[(angle + 256u) & 1023u];
    int16_t xy[8];
    for (unsigned i = 0; i < 4; ++i) {
        int x = (i == 1 || i == 2) ? 32 : -32;
        int y = i < 2 ? -32 : 32;
        xy[2*i] = (int16_t)(-115 + ((cs*x - sn*y) >> 8));
        xy[2*i + 1] = (int16_t)(91 + ((sn*x + cs*y) >> 8));
    }
    stxtr_record texture = {128, 128, layout_word(rec + 4), rec + 16, 128 * 128};
    stage_body_draw_meter(phase->frame_rgba, xy, &texture, lit);
}
