/* US /26LAFF/03CODE. The level manager uses its own clock and the table
 * embedded in the overlay. Speech duration is independent of PCM length. */
#include "laff_junior.inc"

enum { LAFF_START = 1, LAFF_LAST = 2, LAFF_REPLY = 4 };

static const uint8_t *laff_record(const sidescrl_phase *p, unsigned bank) {
    return bank < 63 ? overlay_at(p, 0x2c247cu + bank * 132u, 132) : NULL;
}

static const uint8_t *laff_phrase(const sidescrl_phase *p, unsigned part) {
    const uint8_t *row = laff_record(p, p->laff.bank);
    return row && part < 6 ? row + 12 + 20 * part : NULL;
}

/* PickJoke at 0x2b6698 uses the loader's RNG, skipping premarked entries
 * and jokes already told. The US table premarks 13, 35 and 44. */
static void laff_pick(sidescrl_phase *p) {
    for (unsigned tries = 0; ; ++tries) {
        unsigned index = laff_random(p, 63);
        if (tries > 630) index = 0;
        if (tries > 630 || !(p->laff.used & (UINT64_C(1) << index))) {
            p->laff.bank = index;
            p->laff.parts = layout_word(laff_record(p, index) + 4);
            return;
        }
    }
}

static int laff_load(sidescrl_phase *p, cdimage *cd) {
    /* _BonesWalk: the low ten bits of ANoff are forward displacement,
     * biased by 512, at four fields per key. The last key loops. */
    const uint8_t *tracks = overlay_at(p, 0x27be44, 4);
    const uint8_t *root = tracks ? overlay_at(p, layout_word(tracks), 36 * 12) : NULL;
    if (!root) return -1;
    for (unsigned i = 0; i < 36; ++i) {
        unsigned length = layout_word(root + 12*i) & 1023u;
        if (length <= 512 || length > 544 ||
            layout_word(root + 12*i + 8) != (i < 35 ? 0x29c464u : 0x29c488u)) return -1;
        p->laff.stride[i] = (uint16_t)((length - 512) * 128);
    }
    runway_sfx audio = {0};
    if (laff_fragments_load(p) || laff_junior_load(p, cd) || runway_sfx_load_dir(&audio, cd, p->iso_dir)) return -1;
    int result = -1;
    for (unsigned i = 0; i < 63; ++i) {
        const uint8_t *row = laff_record(p, i);
        if (!row || layout_word(row) != i) goto done;
        unsigned count = layout_word(row + 4);
        if (count < 2 || count > 5 || runway_sfx_joke_parts(&audio, i) != count) goto done;
        if (layout_word(row + 8)) p->laff.used |= UINT64_C(1) << i;
        /* LoadJoke copies up to 20,000 longwords before each yield. */
        unsigned bytes = layout_word((const uint8_t *)audio.snd3_blob + i * 8 + 4);
        p->laff.transfer[i] = (bytes + 79999u) / 80000u;
        unsigned spoken = 0, buttons = 0, finished = 0;
        for (unsigned k = 0; k < 6; ++k) {
            const uint8_t *s = row + 12 + k * 20;
            unsigned key = layout_word(s), flag = layout_word(s + 4);
            unsigned ticks = layout_word(s + 8), seq = layout_word(s + 12);
            if (!key) break;
            if (finished || ticks == 0 || ticks > 65535u) goto done;
            if (flag == LAFF_REPLY) {
                if (!k || key != 0x40000000u || (seq != 60 && seq != 61)) goto done;
            } else {
                if ((key & ~0x770u) || (key & (key - 1)) || (buttons & key) ||
                    seq != ++spoken || flag != (k == 0 ? LAFF_START : spoken == count ? LAFF_LAST : 0))
                    goto done;
                buttons |= key;
                finished = flag == LAFF_LAST;
            }
        }
        if (spoken != count || !finished) goto done;
    }
    laff_pick(p);
    p->laff.ready = 2;
    result = 0;
done:
    runway_sfx_free(&audio);
    return result;
}

static void laff_idle(sidescrl_phase *p) {
    /* 0x29c2c4 selects the next idle gesture. */
    (void)laff_random(p, 1);
    (void)laff_random(p, 1);
}

static void laff_reset_phrase(sidescrl_phase *p) {
    p->laff.joke_part = p->laff.current = p->laff.elapsed = p->laff.speech_wait = 0;
    p->laff.ready = p->frames + 2;
}

static void laff_speak(sidescrl_phase *p, unsigned index, int correct) {
    const uint8_t *s = laff_phrase(p, index);
    unsigned seq = layout_word(s + 12);
    p->laff.current = index;
    p->laff.joke_part = correct ? index + 1 : 0;
    p->laff.elapsed = 0;
    /* Animation tracks advance once per four retraces. Mwait_interpolate
     * posts 0x01000003 even when there is still speech to play. */
    p->laff.gesture_end = 0;
    const uint8_t *motion = overlay_at(p, layout_word(s + 16), 4);
    const uint8_t *tracks = motion ? overlay_at(p, layout_word(motion), 4) : NULL;
    if (tracks) {
        uint32_t track = layout_word(tracks);
        for (unsigned n = 0; n < 256; ++n) {
            const uint8_t *root = overlay_at(p, track + n * 12, 12);
            if (!root || layout_word(root + 8) != 0x29c464) {
                if (root && layout_word(root + 8) == 0x29c4c0)
                    p->laff.gesture_end = ((p->frames + (n + 1) * 4 + 2) & ~3u) - 2;
                break;
            }
        }
    }
    p->laff.speech_wait = layout_word(s + 8) + 1;
    if (layout_word(s + 4) == LAFF_REPLY) runway_sfx_emit_joke_note(p->laff.bank, seq);
    else runway_sfx_emit_joke(p->laff.bank, seq);
}

static void laff_move(sidescrl_phase *p, int32_t world_x) {
    p->laff.world_x = world_x;
    int x = world_x < 0 ? -world_x / 1024 : 0;
    p->bones_x = (uint32_t)x * UNITS_PER_PIXEL;
    p->camera_x = p->bones_x;
    p->actor.x = x - ACTOR_HALF_W;
}

/* Walk toward decreasing screen X. The blend weight advances in ninths
 * (16.16 reciprocal truncated by the motion mixer). During LoadJoke a
 * deferred update catches up with the animation clock on transfer. */
static void laff_stride(sidescrl_phase *p, unsigned step, int exit_walk) {
    if (step == 1) {
        p->laff.walk_start = p->laff.world_x;
        p->laff.stride_tick = (p->frames + 1u + (unsigned)exit_walk) & 3u;
    }
    unsigned updates = !exit_walk && step == 10 + 12 * p->laff.transfer[p->laff.bank] ? 2 : 1;
    for (unsigned i = 0; i < updates; ++i) {
        unsigned distance = p->laff.stride[(p->laff.stride_tick++ / 4) % 36];
        if (step < 9) distance = distance * step * 7308u >> 16;
        laff_move(p, p->laff.world_x + (int32_t)distance);
    }
}

static void laff_controller_step(sidescrl_phase *p, const saturn_pad *pad) {
    /* The controller report sampled on odd fields is visible to the next
     * even field of TellJokeBrain. A held button generates just one edge. */
    uint16_t pressed = 0;
    if (p->frames & 1u) p->laff.sample = pad->held;
    else {
        pressed = (uint16_t)(p->laff.sample & ~p->laff.previous & 0x770);
        p->laff.previous = p->laff.sample;
    }
    if (p->frames >= p->laff.ready && !p->laff.reaction && !p->laff.joke_timer &&
        !p->laff.walk && p->laff.good_jokes < 8)
        (void)laff_random(p, 1); /* yield at 0x2b660e */
    int struck = laff_junior_step(p);
    if (p->laff.good_jokes == 8) {
        /* WonStageBrain waits 30 yields, then walks out past x = -160. */
        unsigned age = ++p->laff.walk;
        if (age == 1) laff_junior_react(p, 3);
        if (age > 30) {
            unsigned step = age - 30;
            int reached = step > 1 && p->laff.world_x - p->laff.walk_start >= (JR_ANCHOR_X + 1) * 1024;
            if (!reached) laff_stride(p, step, 1);
            if (!--p->laff.cheer) {
                runway_sfx_emit_joke_note(p->laff.bank, 72);
                p->laff.cheer = 120 + laff_random(p, 60);
            }
            if (reached) {
                p->laff.won = 1;
                runway_sfx_emit(0x18);
            }
        }
        return;
    }
    if (p->laff.walk) {
        unsigned t = p->laff.walk++;
        if (t < 199) laff_stride(p, t, 0);
        if (t == 199) laff_idle(p);
        if (t == 199 + p->laff.transfer[p->laff.bank]) {
            p->laff.walk = 0;
            laff_reset_phrase(p);
        }
        return;
    }
    if (p->laff.joke_timer) {
        if (--p->laff.joke_timer) return;
        if (p->laff.last_joke_kind == 1) {
            runway_sfx_stop_joke();
            laff_idle(p);
            ++p->laff.good_jokes;
            p->laff.laff_meter = (int)(100 * p->laff.good_jokes / 8);
            if (p->laff.good_jokes == 8) p->laff.cheer = 60;
            else {
                laff_pick(p);
                p->laff.walk = 1;
            }
        }
        laff_reset_phrase(p);
        return;
    }
    if (p->laff.reaction) {
        int correct = p->laff.reaction == 1;
        p->laff.last_joke_kind = (int)p->laff.reaction;
        p->laff.reaction = 0;
        laff_junior_react(p, correct);
        if (correct) {
            p->laff.used |= UINT64_C(1) << p->laff.bank;
            runway_sfx_emit_joke_note(p->laff.bank, 72);
            p->laff.joke_timer = 60;
        } else {
            ++p->laff.bad_jokes;
            runway_sfx_emit_tone(1, 0, 42, 127);
            p->laff.joke_timer = 2;
        }
        return;
    }
    if (p->frames < p->laff.ready) return;
    if (struck) {
        runway_sfx_stop_joke();
        runway_skel_loose(&p->skel, 0xa666);
        ++p->hazard_hits;
        p->laff.junior.scatter = 1;
        laff_reset_phrase(p);
        /* TellJokeBrain waits for the last attachment (2b64d6). */
        p->laff.ready = UINT32_MAX;
        return;
    }
    /* PlayPhraseIfKeyDepressed checks the prior elapsed value. Wrong
     * parts play too. 2b6196 scans the whole row even for a chord. */
    const uint8_t *last = laff_phrase(p, p->laff.current);
    unsigned duration = layout_word(last + 8), elapsed = p->laff.elapsed;
    int spoke = 0;
    for (unsigned k = 0; pressed && k < 6; ++k) {
        const uint8_t *s = laff_phrase(p, k);
        if (!(pressed & layout_word(s))) continue;
        int correct = k == 0 || (p->laff.joke_part == k && elapsed > duration &&
                                 elapsed < duration + 90);
        laff_speak(p, k, correct);
        duration = layout_word(s + 8);
        spoke = 1;
    }
    if (spoke) return;
    ++p->laff.elapsed;
    if (!p->laff.speech_wait) return;
    if (p->frames == p->laff.gesture_end && p->laff.speech_wait > 1) laff_idle(p);
    if (--p->laff.speech_wait) return;
    laff_idle(p);
    if (p->laff.joke_part != p->laff.current + 1) p->laff.reaction = 2;
    else if (layout_word(last + 4) & LAFF_LAST) p->laff.reaction = 1;
    else {
        const uint8_t *next = laff_phrase(p, p->laff.joke_part);
        if (next && (layout_word(next + 4) & LAFF_REPLY))
            laff_speak(p, p->laff.joke_part, 1);
    }
}

static unsigned laff_autoplay(const sidescrl_phase *p) {
    if (p->laff.good_jokes >= 8 || p->laff.walk || p->laff.joke_timer || p->laff.reaction ||
        p->frames + 1 < p->laff.ready || p->laff.speech_wait) return 0;
    const uint8_t *s = laff_phrase(p, p->laff.joke_part);
    if (!s) return 0;
    if (p->laff.joke_part && p->laff.elapsed < layout_word(laff_phrase(p, p->laff.current) + 8) + 4)
        return 0;
    const unsigned host[] = {MB_PAD_Z, MB_PAD_Y, MB_PAD_X, 0, MB_PAD_B, MB_PAD_C, MB_PAD_A};
    for (unsigned i = 0; i < 7; ++i)
        if (layout_word(s) == (16u << i)) return host[i];
    return 0;
}
