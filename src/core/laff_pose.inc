/* /26LAFF/03CODE. Bones advances the current and retiring players together.
 * Keep submitted poses independent of the frequency of drawing or pausing. */
enum { LAFF_IDLE_TRACKS = 0x27b058, LAFF_WALK_TRACKS = 0x27be44 };

static void laff_pose_update(sidescrl_phase *p) {
    laff_junior *j = &p->laff.junior;
    const unsigned frame = p->frames;
    laff_motion previous = j->poses[(frame + 3u) & 3u];
    if (!previous.tracks) {
        /* 60 keys at four fields each. The stage's first idle has already
         * advanced 46 fields when TellJokeBrain first takes input. */
        previous.tracks = LAFF_IDLE_TRACKS;
        previous.tick = 46;
    }
    unsigned walk = p->laff.walk;
    uint32_t tracks = LAFF_IDLE_TRACKS;
    if (p->laff.good_jokes == 8 ? walk > 30 : walk >= 2 && walk <= 199) {
        tracks = LAFF_WALK_TRACKS;
    } else if (p->laff.speech_wait && frame < p->laff.gesture_end) {
        const uint8_t *line = laff_phrase(p, p->laff.current);
        const uint8_t *motion = line ? overlay_at(p, layout_word(line + 16), 4) : NULL;
        if (motion) tracks = layout_word(motion);
    }

    laff_motion next = previous;
    /* The first scatter update calls IdleMotion even if Bones was already
     * standing still. Its fresh clock keeps running through reassembly. */
    if (tracks != previous.tracks || j->scatter == 2u ||
        (tracks != LAFF_IDLE_TRACKS && tracks != LAFF_WALK_TRACKS && !p->laff.elapsed)) {
        next.tracks = tracks;
        next.tick = (frame + 2u) & 3u;
        next.outgoing = previous.tracks;
        next.outgoing_tick = previous.tick + 1;
        next.age = 1;
        next.rate = 32; /* 2b6554, PlayPhraseIfKeyDepressed */
        if (tracks == LAFF_IDLE_TRACKS) {
            /* IdleMotion (29c2c4) uses the low three bits of the first
             * draw already consumed by laff_idle. Never advance the RNG. */
            uint32_t seed = j->rng - UINT32_C(0x07050301);
            next.rate = 16u | (j->random_table[seed >> 24] & 7u);
        }
    } else {
        ++next.tick;
        if (next.outgoing) {
            ++next.outgoing_tick;
            ++next.age;
        }
    }
    if (tracks == LAFF_WALK_TRACKS && p->laff.stride_tick)
        next.tick = p->laff.stride_tick - 1;
    if (next.outgoing && next.age * next.rate >= 255u + next.rate)
        next.outgoing = 0;
    j->poses[frame & 3u] = next;
}

static void laff_apply_pose(const sidescrl_phase *p, stage_body_pose *pose) {
    /* Body submission leads the scrolling plane by one field, including
     * the one-field shift during the SND3 transfer in LoadJoke. */
    unsigned delay = 3;
    if (p->laff.walk && p->laff.good_jokes < 8 &&
        p->laff.walk <= 10 + 12 * p->laff.transfer[p->laff.bank]) delay = 2;
    pose->origin[0] = (160 + laff_display_camera(p)) * 1024 +
                      p->laff.positions[(p->frames + 5u - delay) % 5u];
    laff_sample_motion(p, pose, delay);
}

static void laff_sample_motion(const sidescrl_phase *p, stage_body_pose *pose, unsigned delay) {
    const laff_motion *m = &p->laff.junior.poses[(p->frames + 4u - delay) & 3u];
    if (!m->tracks) {
        pose->tracks = LAFF_IDLE_TRACKS;
        pose->tick = 46 + p->frames - delay;
    } else if (m->outgoing) {
        unsigned sum = 255u + m->rate;
        pose->tracks = m->outgoing;
        pose->tick = m->outgoing_tick;
        pose->blend_tracks = m->tracks;
        pose->blend_tick = m->tick;
        pose->blend_weight = (255u * m->age * m->rate + sum / 2u) / sum;
    } else {
        pose->tracks = m->tracks;
        pose->tick = m->tick;
    }
}
