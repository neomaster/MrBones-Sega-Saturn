#include "runway_sfx.h"
#include "resource.h"
#include "snd1.h"
#include "snd1_pcm.h"
#include "sound_event.h"
#include "sound_sequence.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Host sample map — span/index chosen from decoded PCM tables (§12n legacy unit-test probe). */
static const struct {
    unsigned span;
    unsigned index;
} k_map[RUNWAY_SFX_COUNT] = {
    {4u, 5u},  /* WALK  — span4 s05 3748 B */
    {4u, 7u},  /* TALL  — span4 s07 3748 B */
    {4u, 8u},  /* C     — span4 s08 68 B */
    {5u, 6u},  /* JUMP  — span5 s06 612 B */
    {4u, 4u},  /* LAND  — span4 s04 36 B */
};

static unsigned read_be16(const uint8_t *p) {
    return ((unsigned)p[0] << 8) | p[1];
}

static uint32_t read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void set_midi_channel(runway_sfx *sfx, const uint32_t *word) {
    unsigned block = word[2] & 7u;
    unsigned ch = word[5] & 15u;
    if (word[4] == 4u) sfx->channel_programs[block][ch] = (uint8_t)(word[6] & 127u);
    if (word[4] == 3u && word[6] == 32u)
        sfx->channel_banks[block][ch] = (uint8_t)(word[7] & 15u);
}

int runway_sfx_load_dir(runway_sfx *sfx, cdimage *cd, const char *iso_dir) {
    char path[96];
    snd1_span spans[SND1_SPAN_COUNT];
    snd1_pcm_table tables[SND1_SPAN_COUNT];
    unsigned i;
    if (!sfx || !cd || !iso_dir) return -1;
    memset(sfx, 0, sizeof *sfx);
    snprintf(path, sizeof path, "%s/05SND1", iso_dir);
    if (resource_load(cd, path, &sfx->blob, &sfx->blob_size))
        return -1;
    if (snd1_parse(sfx->blob, sfx->blob_size, spans)) {
        runway_sfx_free(sfx);
        return -1;
    }
    snprintf(path, sizeof path, "%s/17SND2", iso_dir);
    if (resource_load(cd, path, &sfx->snd2_blob, &sfx->snd2_size) == 0 &&
        sfx->snd2_size >= 0x800u) {
        snprintf(path, sizeof path, "%s/18SND3", iso_dir);
        if (resource_load(cd, path, &sfx->snd3_blob, &sfx->snd3_size) == 0 &&
            sfx->snd3_size >= 0x800u) {
            const uint8_t *s2 = (const uint8_t *)sfx->snd2_blob;
            const uint8_t *s3 = (const uint8_t *)sfx->snd3_blob;
            for (unsigned j = 0; j < 256u; ++j) {
                size_t o2 = read_be32(s2 + j * 8u), l2 = read_be32(s2 + j * 8u + 4u);
                size_t o3 = read_be32(s3 + j * 8u), l3 = read_be32(s3 + j * 8u + 4u);
                if (!o2 || !l2 || !o3 || !l3 ||
                    o2 > sfx->snd2_size || l2 > sfx->snd2_size - o2 ||
                    o3 > sfx->snd3_size || l3 > sfx->snd3_size - o3)
                    break;
                sfx->laff_joke_count = j + 1u;
            }
        }
    }
    if (!sfx->laff_joke_count) {
        free(sfx->snd2_blob);
        sfx->snd2_blob = NULL;
        sfx->snd2_size = 0;
        free(sfx->snd3_blob);
        sfx->snd3_blob = NULL;
        sfx->snd3_size = 0;
    }
    memset(tables, 0, sizeof tables);
    for (i = 0; i < SND1_SPAN_COUNT; i++)
        (void)snd1_pcm_open(&tables[i], &spans[i]);

    for (i = 0; i < RUNWAY_SFX_COUNT; i++) {
        runway_sfx_sample *sample = &sfx->samples[i];
        (void)snd1_pcm_sample(&tables[k_map[i].span], k_map[i].index,
                             &sample->pcm, &sample->length);
    }

    mb_sound_event startup;
    mb_sound_event_record record;
    if (mb_sound_event_open(&startup, spans[0].data, spans[0].size, 0u) == 1)
        while (mb_sound_event_next(&startup, &record) == 1)
            if (record.words[1] == 1u) set_midi_channel(sfx, record.words);

    /* Inspect SoundEvent(0x01) for stage BGM routing (SEQ BGM vs CD-DA track). */
    if (mb_sound_event_open(&startup, spans[0].data, spans[0].size, 1u) == 1) {
        sfx->bgm_seq_vol = 127u;
        while (mb_sound_event_next(&startup, &record) == 1) {
            if (record.words[1] == 2u && record.words[3] < 4u) {
                sfx->bgm_is_seq = 1;
                sfx->bgm_seq_bank = (uint8_t)record.words[3];
                sfx->bgm_seq_song = (uint8_t)(record.words[4] & 0xffu);
            } else if (record.words[1] == 9u && sfx->bgm_is_seq) {
                sfx->bgm_seq_vol = (uint8_t)(record.words[3] & 127u);
            } else if (record.words[1] == 0u && record.words[2] >= 2u && record.words[2] <= 20u) {
                sfx->bgm_cdda_track = (int)record.words[2];
            }
        }
    }

    /* Decode genuine SCSP .TON waveforms as fallback for banks with empty foley slots. */
    for (i = 0; i < RUNWAY_SFX_COUNT; i++) {
        size_t min_s = (i == RUNWAY_SFX_WALK || i == RUNWAY_SFX_LAND) ? 180u : 400u;
        size_t max_s = (i == RUNWAY_SFX_WALK || i == RUNWAY_SFX_LAND) ? 4000u : 12000u;
        const uint8_t *raw = NULL;
        size_t raw_bytes = 0, sample_count = 0;
        int is_pcm8b = 0;
        int picked = -1;
        if (snd1_ton_is_bank(&spans[4]))
            picked = snd1_ton_pick_sfx(&spans[4], i, min_s, max_s,
                                       &raw, &raw_bytes, &sample_count, &is_pcm8b);
        if (picked != 0 && snd1_ton_is_bank(&spans[5]))
            picked = snd1_ton_pick_sfx(&spans[5], i, min_s, max_s,
                                       &raw, &raw_bytes, &sample_count, &is_pcm8b);
        if (picked == 0 && raw && sample_count > 0u) {
            if (is_pcm8b) {
                sfx->live_samples[i].pcm = (const int8_t *)raw;
                sfx->live_samples[i].length = sample_count;
            } else {
                int8_t *conv = (int8_t *)malloc(sample_count);
                if (conv) {
                    for (size_t k = 0; k < sample_count && k * 2u < raw_bytes; k++)
                        conv[k] = (int8_t)raw[k * 2u];
                    sfx->live_scratch[i] = conv;
                    sfx->live_samples[i].pcm = conv;
                    sfx->live_samples[i].length = sample_count;
                }
            }
        } else if (!snd1_ton_is_bank(&spans[k_map[i].span]) && sfx->samples[i].pcm) {
            sfx->live_samples[i] = sfx->samples[i];
        }
    }
    if (!sfx->live_samples[RUNWAY_SFX_WALK].pcm) {
        for (i = 0; i < RUNWAY_SFX_COUNT; i++) {
            if (sfx->live_samples[i].pcm) {
                sfx->live_samples[RUNWAY_SFX_WALK] = sfx->live_samples[i];
                break;
            }
        }
    }

    sfx->seq_counters[0] = 0;
    sfx->seq_counters[1] = 3;
    return 0;
}

int runway_sfx_load(runway_sfx *sfx, cdimage *cd) {
    return runway_sfx_load_dir(sfx, cd, "/04RUNWAY");
}

void runway_sfx_free(runway_sfx *sfx) {
    if (!sfx) return;
    free(sfx->blob);
    free(sfx->snd2_blob);
    free(sfx->snd3_blob);
    free(sfx->event_pcm_scratch);
    free(sfx->event_mix);
    free(sfx->stereo_scratch);
    free(sfx->stereo_mix);
    for (unsigned i = 0; i < RUNWAY_SFX_COUNT; i++)
        free(sfx->live_scratch[i]);
    memset(sfx, 0, sizeof *sfx);
}

void runway_sfx_sound_event(runway_sfx *sfx, unsigned event_index) {
    if (!sfx || event_index >= 64u) return;
    sfx->event_hits[event_index]++;
}

#ifdef _MSC_VER
static __declspec(thread) runway_sfx_frame *active_sfx_frame;
#else
static _Thread_local runway_sfx_frame *active_sfx_frame;
#endif

void runway_sfx_begin_frame(runway_sfx_frame *frame) {
    if (frame) frame->count = 0;
    active_sfx_frame = frame;
}

void runway_sfx_end_frame(void) {
    active_sfx_frame = NULL;
}

static void emit_command(runway_sfx_command command) {
    if (active_sfx_frame && active_sfx_frame->count < RUNWAY_SFX_FRAME_LIMIT)
        active_sfx_frame->commands[active_sfx_frame->count++] = command;
}

enum { SFX_EVENT, SFX_CHANNEL_NOTE, SFX_BANK_NOTE, SFX_LAFF_JOKE,
       SFX_LAFF_NOTE, SFX_LAFF_STOP };

void runway_sfx_emit_at(unsigned id, unsigned start_sample) {
    if (id < 256u && start_sample <= UINT16_MAX)
        emit_command((runway_sfx_command){SFX_EVENT, (uint8_t)id, 0, 0, 0, (uint16_t)start_sample});
}

void runway_sfx_emit(unsigned id) {
    runway_sfx_emit_at(id, 0);
}

void runway_sfx_emit_note(unsigned channel, unsigned note, unsigned velocity) {
    if (channel < 16u && note < 128u && velocity && velocity < 128u)
        emit_command((runway_sfx_command){SFX_CHANNEL_NOTE, (uint8_t)channel, 0,
                                         (uint8_t)note, (uint8_t)velocity, 0});
}

void runway_sfx_emit_tone(unsigned bank, unsigned program, unsigned note, unsigned velocity) {
    if (bank < 4u && program < 128u && note < 128u && velocity && velocity < 128u)
        emit_command((runway_sfx_command){SFX_BANK_NOTE, (uint8_t)bank, (uint8_t)program,
                                         (uint8_t)note, (uint8_t)velocity, 0});
}

void runway_sfx_emit_joke(unsigned joke_index, unsigned part) {
    if (joke_index < 256u && part >= 1u && part <= 5u)
        emit_command((runway_sfx_command){SFX_LAFF_JOKE, (uint8_t)joke_index,
                                         (uint8_t)part, 0, 0, 0});
}

/* _SND_CtrlDirMidi, block 0, channel 1, velocity 127. These are notes of
 * the currently loaded 18SND3 bank, independent of sequence slot 0. */
void runway_sfx_emit_joke_note(unsigned joke_index, unsigned note) {
    if (joke_index < 256u && (note == 60u || note == 61u || note == 72u))
        emit_command((runway_sfx_command){SFX_LAFF_NOTE, (uint8_t)joke_index,
                                         0, (uint8_t)note, 127u, 0});
}

void runway_sfx_stop_joke(void) {
    emit_command((runway_sfx_command){SFX_LAFF_STOP, 0, 0, 0, 0, 0});
}

static size_t sfx_max_frames(const runway_sfx *sfx) {
    return RUNWAY_SFX_NATIVE_RATE * (sfx->laff_joke_count ? RUNWAY_SFX_SPEECH_SECONDS : 6u);
}

enum { EG_ATTACK = 0, EG_DECAY1 = 1, EG_DECAY2 = 2, EG_RELEASE = 3 };

static const double k_scsp_lfo_hz[32] = {
    0.17, 0.19, 0.23, 0.27, 0.34, 0.39, 0.45, 0.55,
    0.68, 0.78, 0.92, 1.10, 1.39, 1.60, 1.87, 2.27,
    2.87, 3.31, 3.92, 4.79, 6.15, 7.18, 8.60, 10.8,
    14.4, 17.2, 21.5, 28.7, 43.1, 57.4, 86.1, 172.3
};

static const double k_scsp_plfo_cents[8] = {
    0.0, 3.6, 7.2, 14.4, 28.8, 57.6, 120.0, 240.0
};

static const double k_scsp_alfo_depth[8] = {
    0.0, 0.02, 0.04, 0.08, 0.15, 0.28, 0.48, 0.75
};

static int16_t soft_clip_s16(int32_t x) {
    const int32_t knee = 24576;
    const int32_t span = 32767 - knee;
    if (x >= -knee && x <= knee) return (int16_t)x;
    if (x > knee) {
        int64_t d = (int64_t)(x - knee);
        return (int16_t)(knee + (int32_t)((d * span) / (d + span)));
    } else {
        int64_t d = (int64_t)(-knee - x);
        return (int16_t)(-knee - (int32_t)((d * span) / (d + span)));
    }
}

static int raw_sample_at(const uint8_t *data, size_t samples, unsigned pcm8,
                         unsigned loop_mode, unsigned loop_start, ptrdiff_t idx) {
    if (!samples) return 0;
    if (idx < 0) idx = 0;
    if ((size_t)idx >= samples) {
        if (loop_mode && loop_start < samples)
            idx = (ptrdiff_t)(loop_start + ((size_t)idx - loop_start) % (samples - loop_start));
        else
            idx = (ptrdiff_t)(samples - 1u);
    }
    if (pcm8) return (int8_t)data[idx] * 256;
    return (int16_t)read_be16(data + (size_t)idx * 2u);
}

/* 4-tap Catmull-Rom cubic interpolation preserves SCSP 44.1 kHz highs without linear mirror images. */
static double cubic_sample(const uint8_t *data, size_t samples, unsigned pcm8,
                           unsigned loop_mode, unsigned loop_start, double position) {
    ptrdiff_t i = (ptrdiff_t)position;
    double t = position - (double)i;
    double s0 = raw_sample_at(data, samples, pcm8, loop_mode, loop_start, i - 1);
    double s1 = raw_sample_at(data, samples, pcm8, loop_mode, loop_start, i);
    double s2 = raw_sample_at(data, samples, pcm8, loop_mode, loop_start, i + 1);
    double s3 = raw_sample_at(data, samples, pcm8, loop_mode, loop_start, i + 2);
    double c1 = 0.5 * (s2 - s0);
    double c2 = s0 - 2.5 * s1 + 2.0 * s2 - 0.5 * s3;
    double c3 = 0.5 * (s3 - s0) + 1.5 * (s1 - s2);
    return ((c3 * t + c2) * t + c1) * t + s1;
}

static double lfo_wave(unsigned ws, double phase, uint32_t lfsr) {
    switch (ws & 3u) {
    case 0u: return 2.0 * phase - 1.0;                          /* Saw */
    case 1u: return phase < 0.5 ? 1.0 : -1.0;                   /* Square */
    case 2u: return phase < 0.5 ? (4.0 * phase - 1.0) : (3.0 - 4.0 * phase); /* Triangle */
    default: return ((int32_t)(lfsr & 0xffffu) - 32768) / 32768.0; /* Noise */
    }
}

static double scsp_decay_step_44k(unsigned rate, unsigned krs, unsigned note) {
    if (!rate) return 0.0;
    int eff = (int)(rate * 2u);
    if (krs > 0u && krs < 15u)
        eff += ((int)krs + (int)(note >> 3u) - 9) * 2;
    if (eff < 1) eff = 1;
    if (eff > 60) eff = 60;
    return 8.0 * pow(2.0, -((double)(60 - eff)) / 4.0);
}

static void compute_scsp_pan(uint8_t disdl, uint8_t dipan, uint8_t cc_pan,
                             double *out_l, double *out_r) {
    double level = (disdl == 0u && dipan == 0u) ? 1.0
                 : (disdl == 0u) ? 0.0
                 : pow(2.0, -((double)(7u - disdl)));
    double pl = 1.0, pr = 1.0;
    if (dipan >= 1u && dipan <= 15u)
        pl = (dipan == 15u) ? 0.0 : pow(2.0, -(double)dipan * 0.5);
    else if (dipan >= 17u) {
        unsigned d = dipan & 15u;
        pr = (d == 15u) ? 0.0 : pow(2.0, -(double)d * 0.5);
    }
    if (cc_pan < 64u) pr *= (double)cc_pan / 64.0;
    else if (cc_pan > 64u) pl *= (double)(127u - cc_pan) / 63.0;
    *out_l = level * pl;
    *out_r = level * pr;
}

static const snd1_span *tone_bank(const snd1_span *spans, unsigned bank) {
    if (spans[4u + bank].size) return &spans[4u + bank];
    const snd1_span *map = &spans[2];
    const uint8_t *area = NULL;
    for (size_t i = 0; i + 8u <= map->size; i += 8u)
        if (map->data[i] == bank) area = map->data + i;
    if (area)
        for (size_t i = 0; i + 8u <= map->size; i += 8u) {
            unsigned alias = map->data[i];
            if (alias < 4u && spans[4u + alias].size &&
                !memcmp(area + 1u, map->data + i + 1u, 3u))
                return &spans[4u + alias];
        }
    return &spans[4u + bank];
}

typedef struct {
    size_t frame;
    int16_t bend; /* -64..+63 from SEQ 0xE0 command */
} seq_bend_point;

typedef struct {
    seq_bend_point pts[96];
    unsigned count;
} seq_bend_track;

static double bend_semitones_at(const seq_bend_track *bt, size_t abs_frame, int16_t init_bend) {
    int16_t b = init_bend;
    if (bt) {
        for (unsigned i = 0; i < bt->count; ++i) {
            if (bt->pts[i].frame > abs_frame) break;
            b = bt->pts[i].bend;
        }
    }
    return (double)b * (2.0 / 64.0);
}

static void mix_layer_44k(runway_sfx *sfx, snd1_tone tone, unsigned note,
                          unsigned velocity, uint8_t cc_vol, uint8_t cc_pan,
                          int16_t init_bend, const seq_bend_track *bends,
                          size_t start, size_t gate, size_t *used) {
    if (!tone.ar || tone.tl >= 255u) return;
    double semitones = (int)note - (int)tone.root_note + tone.fine_tune / 100.0;
    double base_step = (1.0 + tone.fine_step / 1024.0) *
                       pow(2.0, tone.octave + semitones / 12.0);
    double tl_gain = tone.tl ? pow(2.0, -(double)tone.tl / 16.0) : 1.0;
    double vel_gain = (velocity / 127.0) * (cc_vol / 127.0) * tl_gain;
    double pan_l = 1.0, pan_r = 1.0;
    compute_scsp_pan(tone.disdl, tone.dipan, cc_pan, &pan_l, &pan_r);
    if (pan_l <= 0.0 && pan_r <= 0.0) return;

    double dl_target = (tone.dl == 31u) ? 1023.0 : (double)(tone.dl * 32u);
    double d1_step = scsp_decay_step_44k(tone.d1r, tone.krs, note);
    double d2_step = scsp_decay_step_44k(tone.d2r, tone.krs, note);
    double rr_step = scsp_decay_step_44k(tone.rr ? tone.rr : 14u, tone.krs, note);
    double ar_step = (tone.ar >= 30u) ? 1024.0
                   : 24.0 * pow(2.0, -((double)(60u - tone.ar * 2u)) / 4.0);
    int eg_state = (tone.ar >= 30u) ? (dl_target > 0.0 ? EG_DECAY1 : EG_DECAY2) : EG_ATTACK;
    double atten = (eg_state == EG_ATTACK) ? 960.0 : 0.0;

    double lfo_phase = 0.0;
    double lfo_inc = k_scsp_lfo_hz[tone.lfof & 31u] / (double)RUNWAY_SFX_NATIVE_RATE;
    double plfo_cents = k_scsp_plfo_cents[tone.plfos & 7u];
    double alfo_depth = k_scsp_alfo_depth[tone.alfos & 7u];
    uint32_t lfsr = 0x1ffffu ^ ((uint32_t)note * 0x45d9f3bu);

    /* Ungated SoundEvent MIDI notes (gate == SIZE_MAX): allow looped instruments
     * to play through their envelope decay instead of cutting on cycle 1. */
    size_t effective_gate = gate;
    if (gate == SIZE_MAX && tone.loop_mode) {
        int has_decay = (tone.dl > 0u && d1_step > 0.0) || (d2_step > 0.0);
        effective_gate = has_decay ? (RUNWAY_SFX_NATIVE_RATE * 5u / 4u)
                                   : (RUNWAY_SFX_NATIVE_RATE * 7u / 20u);
    }

    size_t max_avail = sfx_max_frames(sfx) - start;
    size_t release_cap = RUNWAY_SFX_NATIVE_RATE / 2u;
    size_t limit = max_avail;
    if (effective_gate < SIZE_MAX) {
        size_t with_rel = (effective_gate > max_avail - release_cap)
                          ? max_avail : (effective_gate + release_cap);
        if (with_rel < limit) limit = with_rel;
    }

    double position = 0.0;
    size_t written = 0;
    for (; written < limit; ++written) {
        if (written >= effective_gate) eg_state = EG_RELEASE;
        if (eg_state != EG_ATTACK && atten >= 960.0) break;
        if (!tone.ssctl && position >= (double)tone.samples) {
            if (!tone.loop_mode || tone.loop_start >= tone.samples)
                break;
            position = tone.loop_start + fmod(position - tone.loop_start,
                                              (double)(tone.samples - tone.loop_start));
        }

        lfsr = (lfsr >> 1u) ^ (uint32_t)(-(int32_t)(lfsr & 1u) & 0x12000u);
        double pcm;
        if (tone.ssctl == 1u) {
            pcm = (lfsr & 1u) ? 20000.0 : -20000.0;
        } else {
            pcm = cubic_sample(tone.data, tone.samples, tone.pcm8,
                               tone.loop_mode, tone.loop_start, position);
        }

        double eg_gain = (atten <= 0.0) ? 1.0 : pow(2.0, -atten / 64.0);
        if (alfo_depth > 0.0) {
            double aw = 0.5 * (1.0 + lfo_wave(tone.alfows, lfo_phase, lfsr));
            eg_gain *= (1.0 - alfo_depth * aw);
        }
        if (effective_gate < SIZE_MAX && limit > effective_gate && written + 128u > limit)
            eg_gain *= (double)(limit - written) / 128.0;

        double amp = pcm * vel_gain * eg_gain;
        size_t idx = (start + written) * 2u;
        sfx->stereo_mix[idx]     += (int32_t)(amp * pan_l);
        sfx->stereo_mix[idx + 1] += (int32_t)(amp * pan_r);

        double step = base_step;
        if ((bends && bends->count) || init_bend != 0)
            step *= pow(2.0, bend_semitones_at(bends, start + written, init_bend) / 12.0);
        if (plfo_cents > 0.0) {
            double pw = lfo_wave(tone.plfows, lfo_phase, lfsr);
            step *= pow(2.0, (pw * plfo_cents) / 1200.0);
        }
        position += step;
        lfo_phase += lfo_inc;
        if (lfo_phase >= 1.0) lfo_phase -= 1.0;

        if (eg_state == EG_ATTACK) {
            atten -= (1024.0 - atten) * ar_step / 256.0 + ar_step * 0.5;
            if (atten <= 0.0) {
                atten = 0.0;
                eg_state = (dl_target > 0.0) ? EG_DECAY1 : EG_DECAY2;
            }
        } else if (eg_state == EG_DECAY1) {
            if (d1_step > 0.0) {
                atten += d1_step;
                if (atten >= dl_target) {
                    atten = dl_target;
                    eg_state = EG_DECAY2;
                }
            }
        } else if (eg_state == EG_DECAY2) {
            atten += d2_step;
        } else {
            atten += rr_step;
        }
    }
    if (written && start + written > *used) *used = start + written;
}

static void mix_note_44k(runway_sfx *sfx, const snd1_span *spans, unsigned bank,
                         unsigned program, unsigned note, unsigned velocity,
                         uint8_t cc_vol, uint8_t cc_pan, int16_t init_bend,
                         const seq_bend_track *bends,
                         size_t start, size_t gate, size_t *used) {
    if (bank >= 4u || note >= 128u || !velocity || start >= sfx_max_frames(sfx))
        return;
    const snd1_span *span = tone_bank(spans, bank);
    unsigned next_layer = 0;
    snd1_tone tone;
    while (!snd1_ton_layer(span, program, (uint8_t)note, &next_layer, &tone))
        mix_layer_44k(sfx, tone, note, velocity, cc_vol, cc_pan, init_bend, bends,
                      start, gate, used);
}

static size_t sequence_frame_44k(uint32_t tick, const uint8_t *tempo, unsigned count,
                                 unsigned division, size_t capacity) {
    uint64_t microseconds = 0;
    for (unsigned i = 0; i < count; ++i) {
        uint32_t segment = read_be32(tempo + 8u * i);
        uint32_t take = i + 1u == count || tick < segment ? tick : segment;
        microseconds += (uint64_t)take * read_be32(tempo + 8u * i + 4u);
        tick -= take;
        if (!tick) break;
    }
    uint64_t scaled = microseconds / division;
    if (scaled >= (uint64_t)capacity * 1000000u / RUNWAY_SFX_NATIVE_RATE)
        return capacity;
    return (size_t)(scaled * RUNWAY_SFX_NATIVE_RATE / 1000000u);
}

typedef struct {
    unsigned bank, program, note, velocity;
    uint8_t cc_vol, cc_pan, ch;
    int16_t init_bend;
    size_t start, gate;
} seq_scheduled_note;

static void render_sequence_44k(runway_sfx *sfx, const snd1_span *spans,
                                unsigned bank, unsigned ordinal, size_t offset, size_t *used) {
    if (bank >= 4u) return;
    const snd1_span *seq = &spans[8u + bank];
    if (seq->size < 6u) return;
    unsigned songs = read_be16(seq->data);
    size_t index_end = 2u + 4u * songs;
    if (ordinal >= songs || index_end > seq->size) return;
    size_t first = read_be32(seq->data + 2u + ordinal * 4u);
    size_t end = ordinal + 1u < songs
                 ? read_be32(seq->data + 6u + ordinal * 4u) : seq->size;
    if (first < index_end || end > seq->size || end < first || end - first < 16u)
        return;
    const uint8_t *song = seq->data + first;
    unsigned division = read_be16(song);
    unsigned ntempo = read_be16(song + 2u);
    size_t commands = first + read_be16(song + 4u);
    if (!division || !ntempo || ntempo > 64u || commands < first + 8u + 8u * ntempo ||
        commands >= end) return;

    uint8_t banks[16] = {0}, programs[16] = {0};
    uint8_t cc_vol[16], cc_pan[16];
    int16_t cur_bend[16] = {0};
    memset(cc_vol, 127, sizeof cc_vol);
    memset(cc_pan, 64, sizeof cc_pan);
    seq_bend_track *bends = calloc(16u, sizeof *bends);
    seq_scheduled_note *notes = malloc(512u * sizeof *notes);
    if (!bends || !notes) { free(bends); free(notes); return; }
    unsigned note_count = 0;

    uint32_t tick = 0, gate_extension = 0, step_extension = 0;
    const size_t capacity = sfx_max_frames(sfx);
    size_t cursor = commands, resume = 0;
    unsigned remaining = 0;
    static const unsigned extensions[8] = {512, 2048, 4096, 8192, 256, 512, 2048, 4096};
    for (unsigned i = 0; i < 8192u && cursor < end; ++i) {
        uint8_t status = seq->data[cursor++];
        unsigned ch = status & 15u;
        if (status == 0x83u) break;
        if (status >= 0x88u && status <= 0x8fu) {
            if (status < 0x8cu) gate_extension += extensions[status - 0x88u];
            else step_extension += extensions[status - 0x88u];
            continue;
        }
        const uint8_t *data = seq->data + cursor;
        uint32_t delay = 0;
        unsigned size = 0;
        if (status < 0x80u) {
            size = 4;
            if (end - cursor < size) break;
            uint32_t gate = data[2] + ((status & 0x40u) ? 256u : 0u) + gate_extension;
            delay = data[3] + ((status & 0x20u) ? 256u : 0u);
            /* The LAFF SEQ step precedes the note. For all 214 spoken parts,
             * max(end tick, note tick + gate) then matches the tempo header.
             * Applying it afterwards starts split recordings simultaneously. */
            uint32_t onset = tick + (sfx->laff_joke_count ? delay + step_extension : 0u);
            size_t start = sequence_frame_44k(onset, song + 8u, ntempo, division, capacity);
            if (start == capacity) break;
            size_t stop = sequence_frame_44k(onset + gate, song + 8u, ntempo, division, capacity);
            if (stop > start && note_count < 512u) {
                notes[note_count++] = (seq_scheduled_note){
                    banks[ch], programs[ch], data[0], data[1],
                    cc_vol[ch], cc_pan[ch], (uint8_t)ch, cur_bend[ch],
                    start, stop - start
                };
            }
            gate_extension = 0;
        } else if (status == 0x81u) {
            if (end - cursor < 3u || remaining) break;
            size_t target = commands + read_be16(data);
            if (target >= end || !data[2]) break;
            resume = cursor + 3u;
            cursor = target;
            remaining = data[2];
            continue;
        } else {
            unsigned high = status >> 4u;
            if (status == 0x82u) size = 1;
            else if (high == 0xau || high == 0xbu) size = 3;
            else if (high == 0xcu || high == 0xdu || high == 0xeu) size = 2;
            else break;
            if (end - cursor < size) break;
            delay = data[size - 1u];
            if (high == 0xbu) {
                if (data[0] == 32u) banks[ch] = data[1];
                else if (data[0] == 7u) cc_vol[ch] = data[1] & 127u;
                else if (data[0] == 10u) cc_pan[ch] = data[1] & 127u;
            } else if (high == 0xcu) {
                programs[ch] = data[0];
            } else if (high == 0xeu) {
                int16_t b = (int16_t)((int)(data[0] & 127u) - 64);
                cur_bend[ch] = b;
                if (bends[ch].count < 96u) {
                    size_t f = sequence_frame_44k(tick, song + 8u, ntempo, division, capacity);
                    bends[ch].pts[bends[ch].count++] = (seq_bend_point){offset + f, b};
                }
            }
        }
        tick += delay + step_extension;
        step_extension = 0;
        cursor += size;
        if (remaining && !--remaining) cursor = resume;
    }

    for (unsigned n = 0; n < note_count; ++n) {
        const seq_scheduled_note *sn = &notes[n];
        mix_note_44k(sfx, spans, sn->bank, sn->program, sn->note, sn->velocity,
                     sn->cc_vol, sn->cc_pan, sn->init_bend, &bends[sn->ch],
                     offset + sn->start, sn->gate, used);
    }
    free(notes);
    free(bends);
}

static void render_bank_event_44k(runway_sfx *sfx, const snd1_span *spans,
                                  unsigned id, size_t offset, size_t *used) {
    mb_sound_event cursor;
    mb_sound_event_record record;
    if (mb_sound_event_open(&cursor, spans[0].data, spans[0].size, id) != 1)
        return;
    while (mb_sound_event_next(&cursor, &record) == 1) {
        const uint32_t *word = record.words;
        unsigned block = word[2] & 7u;
        unsigned ch = word[5] & 15u;
        if (word[1] == 1u) {
            if (word[4] == 1u)
                mix_note_44k(sfx, spans, sfx->channel_banks[block][ch],
                             sfx->channel_programs[block][ch],
                             word[6] & 127u, word[7] & 127u,
                             127u, 64u, 0, NULL, offset, SIZE_MAX, used);
            else
                set_midi_channel(sfx, word);
        } else if (word[1] == 3u ||
                   (word[1] == 2u && id != 1u &&
                    (!sfx->bgm_is_seq || word[3] != sfx->bgm_seq_bank))) {
            render_sequence_44k(sfx, spans, word[3], word[4], offset, used);
        }
    }
}

static int laff_bank(const runway_sfx *sfx, unsigned j, snd1_span *seq, snd1_span *ton) {
    if (!sfx || j >= sfx->laff_joke_count || j >= 256u ||
        !sfx->snd2_blob || !sfx->snd3_blob ||
        sfx->snd2_size < (j + 1u) * 8u || sfx->snd3_size < (j + 1u) * 8u) return 0;
    const uint8_t *s2 = (const uint8_t *)sfx->snd2_blob;
    const uint8_t *s3 = (const uint8_t *)sfx->snd3_blob;
    size_t o2 = read_be32(s2 + j * 8u), l2 = read_be32(s2 + j * 8u + 4u);
    size_t o3 = read_be32(s3 + j * 8u), l3 = read_be32(s3 + j * 8u + 4u);
    if (!o2 || !l2 || !o3 || !l3 ||
        o2 > sfx->snd2_size || l2 > sfx->snd2_size - o2 ||
        o3 > sfx->snd3_size || l3 > sfx->snd3_size - o3)
        return 0;
    *seq = (snd1_span){s2 + o2, l2};
    *ton = (snd1_span){s3 + o3, l3};
    return 1;
}

/* The US disc's SEQ 0 begins with bank select, program change and CC75.
 * Its bit mask lists the spoken sequences. Remaining entries are silent. */
static unsigned laff_parts(snd1_span seq) {
    if (seq.size < 10u) return 0;
    unsigned songs = read_be16(seq.data);
    size_t first = read_be32(seq.data + 2u), end = read_be32(seq.data + 6u);
    if (songs < 2u || first < 2u + songs * 4u || end > seq.size ||
        end < first || end - first < 16u) return 0;
    size_t offset = read_be16(seq.data + first + 4u);
    if (offset < 16u || offset + 11u > end - first) return 0;
    const uint8_t *intro = seq.data + first + offset;
    if (intro[0] != 0xb0u || intro[1] != 32u || intro[4] != 0xc0u ||
        intro[7] != 0xb0u || intro[8] != 75u) return 0;
    for (unsigned n = 2u; n <= 5u && n < songs; ++n)
        if (intro[9] == (1u << n) - 1u) return n;
    return 0;
}

unsigned runway_sfx_joke_parts(const runway_sfx *sfx, unsigned joke_index) {
    snd1_span seq, ton;
    return laff_bank(sfx, joke_index, &seq, &ton) ? laff_parts(seq) : 0u;
}

static void render_laff_joke_44k(runway_sfx *sfx, const snd1_span *spans,
                                 const runway_sfx_command *command, size_t *used) {
    snd1_span joke_spans[SND1_SPAN_COUNT];
    memcpy(joke_spans, spans, sizeof joke_spans);
    if (!laff_bank(sfx, command->bank, &joke_spans[8], &joke_spans[4])) return;
    if (command->kind == SFX_LAFF_NOTE) {
        mix_note_44k(sfx, joke_spans, 0, 0, command->note, command->velocity,
                     127u, 64u, 0, NULL, 0, SIZE_MAX, used);
    } else if (command->program && command->program <= laff_parts(joke_spans[8])) {
        render_sequence_44k(sfx, joke_spans, 0u, command->program, 0, used);
    }
}

static int render_commands_s16(runway_sfx *sfx, const runway_sfx_frame *frame,
                               const int16_t **stereo_pcm, size_t *frames, int tally) {
    snd1_span spans[SND1_SPAN_COUNT];
    size_t used = 0;
    if (!sfx || !frame || !stereo_pcm || !frames ||
        snd1_parse(sfx->blob, sfx->blob_size, spans)) return -1;
    *stereo_pcm = NULL;
    *frames = 0;
    if (!frame->count || frame->count > RUNWAY_SFX_FRAME_LIMIT) return -1;
    size_t capacity = sfx_max_frames(sfx);
    if (!sfx->stereo_mix)
        sfx->stereo_mix = malloc(capacity * 2u * sizeof *sfx->stereo_mix);
    if (!sfx->stereo_scratch)
        sfx->stereo_scratch = malloc(capacity * 2u * sizeof *sfx->stereo_scratch);
    if (!sfx->stereo_mix || !sfx->stereo_scratch) return -1;
    memset(sfx->stereo_mix, 0, capacity * 2u * sizeof *sfx->stereo_mix);

    for (unsigned i = 0; i < frame->count; ++i) {
        const runway_sfx_command *command = &frame->commands[i];
        unsigned selector = command->bank;
        if (command->kind == SFX_EVENT) {
            if (tally) runway_sfx_sound_event(sfx, selector);
            render_bank_event_44k(sfx, spans, selector, command->start_sample, &used);
        } else if (command->kind == SFX_LAFF_JOKE || command->kind == SFX_LAFF_NOTE) {
            render_laff_joke_44k(sfx, spans, command, &used);
        } else if (command->kind == SFX_CHANNEL_NOTE || command->kind == SFX_BANK_NOTE) {
            unsigned bank = selector, program = command->program;
            if (command->kind == SFX_CHANNEL_NOTE) {
                unsigned ch = selector & 15u;
                bank = sfx->channel_banks[0][ch];
                program = sfx->channel_programs[0][ch];
            }
            mix_note_44k(sfx, spans, bank, program, command->note, command->velocity,
                         127u, 64u, 0, NULL, 0, SIZE_MAX, &used);
        }
    }
    if (!used) return -1;
    for (size_t i = 0; i < used * 2u; ++i) {
        /* 0.75x headroom + C1 rational soft-clip prevents multi-note saturation. */
        int32_t scaled = (sfx->stereo_mix[i] * 3) / 4;
        sfx->stereo_scratch[i] = soft_clip_s16(scaled);
    }
    *stereo_pcm = sfx->stereo_scratch;
    *frames = used;
    return 0;
}

static int render_commands(runway_sfx *sfx, const runway_sfx_frame *frame,
                           const int8_t **pcm, size_t *length, int tally) {
    const int16_t *stereo = NULL;
    size_t frames_44k = 0;
    if (!pcm || !length) return -1;
    *pcm = NULL;
    *length = 0;
    if (render_commands_s16(sfx, frame, &stereo, &frames_44k, tally) != 0)
        return -1;
    size_t out_len = (frames_44k + 1u) / 2u;
    if (!sfx->event_pcm_scratch) sfx->event_pcm_scratch = malloc(sfx_max_frames(sfx) / 2u);
    if (!sfx->event_pcm_scratch) return -1;
    for (size_t i = 0; i < out_len; ++i) {
        size_t f0 = i * 2u;
        size_t f1 = (f0 + 1u < frames_44k) ? (f0 + 1u) : f0;
        int32_t mono = ((int32_t)stereo[f0 * 2u] + stereo[f0 * 2u + 1u] +
                        stereo[f1 * 2u] + stereo[f1 * 2u + 1u]) / 4;
        int32_t v8 = mono / 256;
        if (v8 < -127) v8 = -127;
        if (v8 > 127) v8 = 127;
        sfx->event_pcm_scratch[i] = (int8_t)v8;
    }
    *pcm = sfx->event_pcm_scratch;
    *length = out_len;
    return 0;
}

int runway_sfx_event_pcm16(runway_sfx *sfx, unsigned event_id,
                           const int16_t **stereo_pcm, size_t *frames) {
    if (event_id >= 256u) return -1;
    const runway_sfx_frame frame = {{{SFX_EVENT, (uint8_t)event_id, 0, 0, 0, 0}}, 1};
    return render_commands_s16(sfx, &frame, stereo_pcm, frames, 0);
}

size_t runway_sfx_joke_frames(runway_sfx *sfx, unsigned joke_index, unsigned part) {
    if (!part || part > runway_sfx_joke_parts(sfx, joke_index)) return 0;
    const runway_sfx_frame frame = {{{SFX_LAFF_JOKE, (uint8_t)joke_index, (uint8_t)part, 0, 0, 0}}, 1};
    const int16_t *pcm;
    size_t frames;
    return render_commands_s16(sfx, &frame, &pcm, &frames, 0) ? 0 : frames;
}

int runway_sfx_take_speech(runway_sfx *sfx, runway_sfx_frame *frame,
                           const int16_t **pcm, size_t *frames) {
    if (!sfx || !frame || !pcm || !frames || frame->count > RUNWAY_SFX_FRAME_LIMIT) return 0;
    *pcm = NULL;
    *frames = 0;
    runway_sfx_frame speech = {0};
    unsigned keep = 0;
    for (unsigned i = 0; i < frame->count; ++i) {
        runway_sfx_command cmd = frame->commands[i];
        if (cmd.kind == SFX_LAFF_JOKE || cmd.kind == SFX_LAFF_STOP) {
            speech.commands[0] = cmd;
            speech.count = 1;
        } else {
            frame->commands[keep++] = cmd;
        }
    }
    frame->count = keep;
    if (!speech.count) return 0;
    if (speech.commands[0].kind == SFX_LAFF_STOP) return 1;
    return render_commands_s16(sfx, &speech, pcm, frames, 0) == 0;
}

int runway_sfx_event_pcm(runway_sfx *sfx, unsigned event_id,
                         const int8_t **pcm, size_t *length) {
    if (event_id >= 256u) return -1;
    const runway_sfx_frame frame = {{{SFX_EVENT, (uint8_t)event_id, 0, 0, 0, 0}}, 1};
    return render_commands(sfx, &frame, pcm, length, 0);
}

unsigned runway_sfx_dispatch_events(runway_sfx *sfx, const runway_sfx_frame *frame,
                                    runway_sfx_play_fn play, void *user) {
    const int8_t *pcm;
    size_t length;
    if (!play || render_commands(sfx, frame, &pcm, &length, 1)) return 0;
    play(user, pcm, length, RUNWAY_SFX_RATE);
    return 1;
}

static unsigned unemitted_sfx_flags(const runway_sfx_frame *frame, unsigned flags) {
    if (!frame || !flags) return flags;
    for (unsigned i = 0; i < frame->count; ++i) {
        const runway_sfx_command *cmd = &frame->commands[i];
        if (cmd->kind != SFX_EVENT) continue;
        switch (cmd->bank) {
        case 0x02u:
        case 0x03u:
        case 0x2du:
            flags &= ~RUNWAY_SFX_FLAG_WALK;
            break;
        case 0x0cu:
        case 0x2eu:
            flags &= ~RUNWAY_SFX_FLAG_TALL;
            break;
        case 0x22u:
        case 0x2au:
        case 0x30u:
            flags &= ~RUNWAY_SFX_FLAG_JUMP;
            break;
        case 0x23u:
            if (flags & RUNWAY_SFX_FLAG_JUMP) flags &= ~RUNWAY_SFX_FLAG_JUMP;
            else flags &= ~RUNWAY_SFX_FLAG_C;
            break;
        case 0x17u:
        case 0x29u:
        case 0x35u:
            flags &= ~RUNWAY_SFX_FLAG_C;
            break;
        case 0x13u:
        case 0x0du:
            flags &= ~RUNWAY_SFX_FLAG_LAND;
            break;
        default:
            break;
        }
    }
    return flags;
}

static int event_has_playable_record(const snd1_span *spans, unsigned id) {
    mb_sound_event cursor;
    mb_sound_event_record rec;
    if (mb_sound_event_open(&cursor, spans[0].data, spans[0].size, id) != 1)
        return 0;
    while (mb_sound_event_next(&cursor, &rec) == 1) {
        if ((rec.words[1] == 1u && rec.words[4] == 1u) || rec.words[1] == 3u)
            return 1;
    }
    return 0;
}

/* Map phase action flags to real Saturn 05SND1 SoundEvent IDs when present in the bank. */
static unsigned append_flag_sound_events(runway_sfx *sfx, runway_sfx_frame *merged,
                                         unsigned flags) {
    snd1_span spans[SND1_SPAN_COUNT];
    unsigned fallback_flags = 0;
    if (!flags) return 0;
    if (snd1_parse(sfx->blob, sfx->blob_size, spans) != 0)
        return flags;

    for (unsigned bit = 0; bit < RUNWAY_SFX_COUNT; ++bit) {
        if (!(flags & (1u << bit))) continue;
        unsigned cands[3] = {0, 0, 0};
        unsigned ncand = 0;
        switch (bit) {
        case RUNWAY_SFX_WALK:
            cands[0] = 0x02u + (sfx->walk_toggle & 1u);
            cands[1] = 0x2du;
            ncand = 2;
            sfx->walk_toggle ^= 1u;
            break;
        case RUNWAY_SFX_TALL:
            cands[0] = 0x0cu;
            cands[1] = 0x2eu;
            ncand = 2;
            break;
        case RUNWAY_SFX_C:
            cands[0] = 0x17u;
            cands[1] = 0x23u;
            ncand = 2;
            break;
        case RUNWAY_SFX_JUMP:
            cands[0] = 0x23u;
            cands[1] = 0x22u;
            cands[2] = 0x2au;
            ncand = 3;
            break;
        case RUNWAY_SFX_LAND:
            cands[0] = 0x13u;
            cands[1] = 0x0du;
            ncand = 2;
            break;
        default:
            break;
        }
        int mapped = 0;
        for (unsigned c = 0; c < ncand; ++c) {
            if (event_has_playable_record(spans, cands[c]) &&
                merged->count < RUNWAY_SFX_FRAME_LIMIT) {
                merged->commands[merged->count++] =
                    (runway_sfx_command){SFX_EVENT, (uint8_t)cands[c], 0, 0, 0, 0};
                mapped = 1;
                break;
            }
        }
        if (!mapped) fallback_flags |= (1u << bit);
    }
    return fallback_flags;
}

unsigned runway_sfx_dispatch_frame(runway_sfx *sfx, const runway_sfx_frame *frame,
                                   unsigned flags, runway_sfx_play_fn play, void *user) {
    unsigned sent = 0;
    if (!sfx || !play) return 0;
    runway_sfx_frame merged = {0};
    if (frame && frame->count) {
        merged = *frame;
        if (merged.count > RUNWAY_SFX_FRAME_LIMIT) merged.count = RUNWAY_SFX_FRAME_LIMIT;
    }
    unsigned unemitted = unemitted_sfx_flags(&merged, flags);
    unsigned rem = append_flag_sound_events(sfx, &merged, unemitted);
    if (merged.count)
        sent = runway_sfx_dispatch_events(sfx, &merged, play, user);
    else if (unemitted)
        rem = unemitted;
    if (rem) {
        runway_sfx_dispatch_pcm(sfx, rem, play, user);
        sent++;
    }
    return sent;
}

unsigned runway_sfx_dispatch_frame_s16(runway_sfx *sfx, const runway_sfx_frame *frame,
                                       unsigned flags, runway_sfx_play_s16_fn play,
                                       void *user) {
    unsigned sent = 0;
    if (!sfx || !play) return 0;
    runway_sfx_frame merged = {0};
    if (frame && frame->count) {
        merged = *frame;
        if (merged.count > RUNWAY_SFX_FRAME_LIMIT) merged.count = RUNWAY_SFX_FRAME_LIMIT;
    }
    unsigned unemitted = unemitted_sfx_flags(&merged, flags);
    unsigned rem = append_flag_sound_events(sfx, &merged, unemitted);
    if (merged.count) {
        const int16_t *stereo = NULL;
        size_t nframes = 0;
        if (render_commands_s16(sfx, &merged, &stereo, &nframes, 1) == 0) {
            play(user, stereo, nframes, RUNWAY_SFX_NATIVE_RATE);
            sent = 1u;
        }
    }
    if (!sent && unemitted) rem = unemitted;
    if (rem) {
        /* Fallback for banks without standard foley events (e.g. GUITAR). */
        for (unsigned id = 0; id < RUNWAY_SFX_COUNT; ++id) {
            const int8_t *pcm = NULL;
            size_t len = 0;
            if (!(rem & (1u << id))) continue;
            if (runway_sfx_select_pcm(sfx, id, &pcm, &len) == 0 && len > 0u) {
                if (!sfx->stereo_scratch)
                    sfx->stereo_scratch = malloc(sfx_max_frames(sfx) * 2u * sizeof *sfx->stereo_scratch);
                if (sfx->stereo_scratch) {
                    size_t cap = len < sfx_max_frames(sfx) ? len : sfx_max_frames(sfx);
                    for (size_t k = 0; k < cap; ++k) {
                        int16_t s = (int16_t)((int)pcm[k] * 96);
                        sfx->stereo_scratch[2u * k] = s;
                        sfx->stereo_scratch[2u * k + 1u] = s;
                    }
                    play(user, sfx->stereo_scratch, cap, RUNWAY_SFX_RATE);
                    sent++;
                }
            }
        }
    }
    return sent;
}

static uint8_t seq_cb(void *context, uint8_t slot, uint8_t a, uint8_t b, uint8_t c) {
    (void)a; (void)b; (void)c;
    if (context) *(uint8_t *)context = slot;
    return slot;
}

int runway_sfx_select(runway_sfx *sfx, unsigned id,
                      const int8_t **pcm, size_t *length) {
    uint8_t slot = 0;
    int group;
    if (!sfx || !pcm || !length || id >= RUNWAY_SFX_COUNT) return -1;
    if (!sfx->samples[id].pcm || !sfx->samples[id].length) return -1;
    group = (id == RUNWAY_SFX_WALK || id == RUNWAY_SFX_TALL) ? 0 : 1;
    (void)mb_sound_start_sequence(sfx->seq_counters, group, (uint8_t)id, 0, 0,
                                  seq_cb, &slot);
    *pcm = sfx->samples[id].pcm;
    *length = sfx->samples[id].length;
    (void)slot;
    return 0;
}

void runway_sfx_dispatch(runway_sfx *sfx, unsigned flags,
                         runway_sfx_play_fn play, void *user) {
    unsigned id;
    if (!sfx || !play || !flags) return;
    for (id = 0; id < RUNWAY_SFX_COUNT; id++) {
        const int8_t *pcm = NULL;
        size_t len = 0;
        if (!(flags & (1u << id))) continue;
        if (runway_sfx_select(sfx, id, &pcm, &len) == 0)
            play(user, pcm, len, RUNWAY_SFX_RATE);
    }
}

int runway_sfx_select_pcm(runway_sfx *sfx, unsigned id,
                          const int8_t **pcm, size_t *length) {
    uint8_t slot = 0;
    int group;
    if (!sfx || !pcm || !length || id >= RUNWAY_SFX_COUNT) return -1;
    if (!sfx->live_samples[id].pcm || !sfx->live_samples[id].length) return -1;
    group = (id == RUNWAY_SFX_WALK || id == RUNWAY_SFX_TALL) ? 0 : 1;
    (void)mb_sound_start_sequence(sfx->seq_counters, group, (uint8_t)id, 0, 0,
                                  seq_cb, &slot);
    *pcm = sfx->live_samples[id].pcm;
    *length = sfx->live_samples[id].length;
    (void)slot;
    return 0;
}

void runway_sfx_dispatch_pcm(runway_sfx *sfx, unsigned flags,
                             runway_sfx_play_fn play, void *user) {
    unsigned id;
    if (!sfx || !play || !flags) return;
    for (id = 0; id < RUNWAY_SFX_COUNT; id++) {
        const int8_t *pcm = NULL;
        size_t len = 0;
        if (!(flags & (1u << id))) continue;
        if (runway_sfx_select_pcm(sfx, id, &pcm, &len) == 0)
            play(user, pcm, len, RUNWAY_SFX_RATE);
    }
}

/* ---------------- Real-time 44.1 kHz Stereo SCSP SEQ BGM Streamer ---------------- */

int runway_sfx_bgm_init(runway_sfx_bgm *bgm, const void *snd1_blob, size_t snd1_size) {
    if (!bgm || !snd1_blob || snd1_size < 96u) return -1;
    memset(bgm, 0, sizeof *bgm);
    bgm->blob = (const uint8_t *)snd1_blob;
    bgm->blob_size = snd1_size;
    if (snd1_parse(bgm->blob, bgm->blob_size, bgm->spans) != 0) {
        memset(bgm, 0, sizeof *bgm);
        return -1;
    }
    bgm->master_vol = 127u;
    memset(bgm->ch_vol, 127, sizeof bgm->ch_vol);
    memset(bgm->ch_pan, 64, sizeof bgm->ch_pan);
    return 0;
}

static double bgm_tick_samples(const runway_sfx_bgm *bgm, uint32_t at_tick, uint32_t delta_ticks) {
    if (!delta_ticks || !bgm->division || !bgm->ntempo) return 0.0;
    const uint8_t *tempo = bgm->seq_data + bgm->song_first + 8u;
    uint32_t mpq = read_be32(tempo + 4u);
    uint32_t acc = 0;
    for (unsigned i = 0; i < bgm->ntempo; ++i) {
        uint32_t seg = read_be32(tempo + 8u * i);
        mpq = read_be32(tempo + 8u * i + 4u);
        if (i + 1u == bgm->ntempo || at_tick < acc + seg) break;
        acc += seg;
    }
    double us = (double)delta_ticks * (double)mpq / (double)bgm->division;
    return us * ((double)RUNWAY_SFX_NATIVE_RATE / 1000000.0);
}

int runway_sfx_bgm_select(runway_sfx_bgm *bgm, unsigned bank, unsigned song, unsigned vol) {
    if (!bgm || !bgm->blob || bank >= 4u) return -1;
    const snd1_span *seq = &bgm->spans[8u + bank];
    if (seq->size < 6u) return -1;
    unsigned songs = read_be16(seq->data);
    size_t index_end = 2u + 4u * songs;
    if (song >= songs || index_end > seq->size) return -1;

    size_t first = read_be32(seq->data + 2u + song * 4u);
    size_t end = (song + 1u < songs) ? read_be32(seq->data + 6u + song * 4u) : seq->size;
    /* Promote stub song 0 (e.g. 09BAT2 38B intro marker) to the main BGM song in the bank. */
    if (end > first && end - first < 64u && songs > 1u) {
        size_t best_len = end - first;
        for (unsigned s = 0; s < songs; ++s) {
            size_t sf = read_be32(seq->data + 2u + s * 4u);
            size_t se = (s + 1u < songs) ? read_be32(seq->data + 6u + s * 4u) : seq->size;
            if (sf >= index_end && se <= seq->size && se > sf && se - sf > best_len) {
                best_len = se - sf;
                song = s;
                first = sf;
                end = se;
            }
        }
    }
    if (first < index_end || end > seq->size || end < first || end - first < 16u)
        return -1;
    const uint8_t *hdr = seq->data + first;
    unsigned division = read_be16(hdr);
    unsigned ntempo = read_be16(hdr + 2u);
    size_t commands = first + read_be16(hdr + 4u);
    if (!division || !ntempo || ntempo > 64u || commands < first + 8u + 8u * ntempo ||
        commands >= end)
        return -1;

    bgm->bank = (uint8_t)bank;
    bgm->song = (uint8_t)song;
    bgm->master_vol = (uint8_t)(vol > 127u ? 127u : vol);
    bgm->seq_data = seq->data;
    bgm->seq_size = seq->size;
    bgm->song_first = first;
    bgm->song_end = end;
    bgm->commands_start = commands;
    bgm->cursor = commands;
    bgm->loop_cursor = commands;
    bgm->resume_cursor = 0;
    bgm->division = division;
    bgm->ntempo = ntempo;
    bgm->repeat_rem = 0;
    bgm->gate_ext = 0;
    bgm->step_ext = 0;
    bgm->cur_tick = 0;
    bgm->samples_until_next = 0.0;
    memset(bgm->ch_bank, 0, sizeof bgm->ch_bank);
    memset(bgm->ch_prog, 0, sizeof bgm->ch_prog);
    memset(bgm->ch_vol, 127, sizeof bgm->ch_vol);
    memset(bgm->ch_pan, 64, sizeof bgm->ch_pan);
    memset(bgm->ch_bend, 0, sizeof bgm->ch_bend);
    for (unsigned v = 0; v < RUNWAY_BGM_VOICES; ++v)
        bgm->voices[v].eg_state = EG_RELEASE;
    bgm->active = 1;
    return 0;
}

void runway_sfx_bgm_handle_event(runway_sfx_bgm *bgm, unsigned event_id) {
    if (!bgm || !bgm->blob) return;
    mb_sound_event cursor;
    mb_sound_event_record rec;
    if (mb_sound_event_open(&cursor, bgm->spans[0].data, bgm->spans[0].size, event_id) != 1)
        return;
    while (mb_sound_event_next(&cursor, &rec) == 1) {
        const uint32_t *w = rec.words;
        if (w[1] == 2u && w[3] < 4u) {
            if (!bgm->sub_active) {
                bgm->saved_bank = bgm->bank;
                bgm->saved_song = bgm->song;
                bgm->saved_vol = bgm->master_vol;
            }
            if (runway_sfx_bgm_select(bgm, w[3], w[4] & 0xffu, bgm->master_vol) == 0)
                bgm->sub_active = (w[2] != 6u);
        } else if (w[1] == 9u) {
            bgm->master_vol = (uint8_t)(w[3] & 127u);
        } else if (w[1] == 0x0bu && bgm->sub_active) {
            bgm->sub_active = 0;
            (void)runway_sfx_bgm_select(bgm, bgm->saved_bank, bgm->saved_song, bgm->saved_vol);
        }
    }
}

static void bgm_spawn_note(runway_sfx_bgm *bgm, uint8_t ch, uint8_t note,
                           uint8_t velocity, size_t gate_frames) {
    if (!velocity || !gate_frames || note >= 128u) return;
    unsigned bank = bgm->ch_bank[ch] & 3u;
    unsigned prog = bgm->ch_prog[ch];
    const snd1_span *span = tone_bank(bgm->spans, bank);
    unsigned next_layer = 0;
    snd1_tone tone;
    while (!snd1_ton_layer(span, prog, note, &next_layer, &tone)) {
        if (!tone.ar || tone.tl >= 255u) continue;
        unsigned slot = 0;
        double quietest = -1.0;
        for (unsigned v = 0; v < RUNWAY_BGM_VOICES; ++v) {
            if (!bgm->voices[v].active) { slot = v; quietest = 2000.0; break; }
            double score = bgm->voices[v].atten + (bgm->voices[v].eg_state == EG_RELEASE ? 512.0 : 0.0);
            if (score > quietest) { quietest = score; slot = v; }
        }
        double semitones = (int)note - (int)tone.root_note + tone.fine_tune / 100.0;
        double base_step = (1.0 + tone.fine_step / 1024.0) *
                           pow(2.0, tone.octave + semitones / 12.0);
        double tl_gain = tone.tl ? pow(2.0, -(double)tone.tl / 16.0) : 1.0;
        double vel_gain = (velocity / 127.0) * tl_gain;
        double pan_l = 1.0, pan_r = 1.0;
        compute_scsp_pan(tone.disdl, tone.dipan, bgm->ch_pan[ch], &pan_l, &pan_r);
        double dl_target = (tone.dl == 31u) ? 1023.0 : (double)(tone.dl * 32u);
        uint8_t init_eg = (tone.ar >= 30u) ? (dl_target > 0.0 ? EG_DECAY1 : EG_DECAY2) : EG_ATTACK;
        bgm->voices[slot] = (runway_bgm_voice){
            tone.data, tone.samples, tone.loop_start, tone.loop_mode, tone.pcm8, tone.ssctl,
            0.0, base_step, vel_gain, pan_l, pan_r,
            init_eg == EG_ATTACK ? 960.0 : 0.0,
            dl_target,
            scsp_decay_step_44k(tone.d1r, tone.krs, note),
            scsp_decay_step_44k(tone.d2r, tone.krs, note),
            scsp_decay_step_44k(tone.rr ? tone.rr : 14u, tone.krs, note),
            (tone.ar >= 30u) ? 1024.0 : 24.0 * pow(2.0, -((double)(60u - tone.ar * 2u)) / 4.0),
            0.0,
            k_scsp_lfo_hz[tone.lfof & 31u] / (double)RUNWAY_SFX_NATIVE_RATE,
            k_scsp_plfo_cents[tone.plfos & 7u],
            k_scsp_alfo_depth[tone.alfos & 7u],
            0x1ffffu ^ ((uint32_t)note * 0x45d9f3bu),
            gate_frames,
            tone.plfows, tone.alfows, ch, init_eg, 1u
        };
    }
}

static void bgm_advance_events(runway_sfx_bgm *bgm) {
    static const unsigned extensions[8] = {512, 2048, 4096, 8192, 256, 512, 2048, 4096};
    for (unsigned guard = 0; guard < 512u && bgm->active && bgm->samples_until_next <= 0.0; ++guard) {
        if (bgm->cursor >= bgm->song_end) {
            bgm->cursor = bgm->loop_cursor;
            bgm->cur_tick = 0;
            bgm->repeat_rem = 0;
        }
        uint8_t status = bgm->seq_data[bgm->cursor++];
        unsigned ch = status & 15u;
        if (status == 0x83u) {
            bgm->cursor = bgm->loop_cursor;
            bgm->cur_tick = 0;
            bgm->repeat_rem = 0;
            if (bgm->samples_until_next <= 0.0)
                bgm->samples_until_next += (double)RUNWAY_SFX_NATIVE_RATE * 0.02;
            break;
        }
        if (status >= 0x88u && status <= 0x8fu) {
            if (status < 0x8cu) bgm->gate_ext += extensions[status - 0x88u];
            else bgm->step_ext += extensions[status - 0x88u];
            continue;
        }
        const uint8_t *data = bgm->seq_data + bgm->cursor;
        uint32_t delay = 0;
        unsigned size = 0;
        if (status < 0x80u) {
            size = 4;
            if (bgm->song_end - bgm->cursor < size) { bgm->cursor = bgm->loop_cursor; break; }
            uint32_t gate = data[2] + ((status & 0x40u) ? 256u : 0u) + bgm->gate_ext;
            delay = data[3] + ((status & 0x20u) ? 256u : 0u);
            size_t gate_f = (size_t)bgm_tick_samples(bgm, bgm->cur_tick, gate);
            bgm_spawn_note(bgm, (uint8_t)ch, data[0], data[1], gate_f ? gate_f : 1u);
            bgm->gate_ext = 0;
        } else if (status == 0x81u) {
            if (bgm->song_end - bgm->cursor < 3u) { bgm->cursor = bgm->loop_cursor; break; }
            size_t target = bgm->commands_start + read_be16(data);
            if (!bgm->repeat_rem && data[2] && target < bgm->song_end) {
                bgm->resume_cursor = bgm->cursor + 3u;
                bgm->cursor = target;
                bgm->repeat_rem = data[2];
                continue;
            }
            bgm->cursor += 3u;
            continue;
        } else {
            unsigned high = status >> 4u;
            if (status == 0x82u) {
                size = 1;
                bgm->loop_cursor = bgm->cursor + 1u;
            } else if (high == 0xau || high == 0xbu) size = 3;
            else if (high == 0xcu || high == 0xdu || high == 0xeu) size = 2;
            else { bgm->cursor = bgm->loop_cursor; break; }
            if (bgm->song_end - bgm->cursor < size) { bgm->cursor = bgm->loop_cursor; break; }
            delay = data[size - 1u];
            if (high == 0xbu) {
                if (data[0] == 32u) bgm->ch_bank[ch] = data[1];
                else if (data[0] == 7u) bgm->ch_vol[ch] = data[1] & 127u;
                else if (data[0] == 10u) bgm->ch_pan[ch] = data[1] & 127u;
            } else if (high == 0xcu) {
                bgm->ch_prog[ch] = data[0];
            } else if (high == 0xeu) {
                bgm->ch_bend[ch] = (int16_t)((int)(data[0] & 127u) - 64);
            }
        }
        uint32_t step_ticks = delay + bgm->step_ext;
        bgm->step_ext = 0;
        bgm->cursor += size;
        if (bgm->repeat_rem && !--bgm->repeat_rem) bgm->cursor = bgm->resume_cursor;
        if (step_ticks) {
            bgm->samples_until_next += bgm_tick_samples(bgm, bgm->cur_tick, step_ticks);
            bgm->cur_tick += step_ticks;
        }
    }
}

void runway_sfx_bgm_render(runway_sfx_bgm *bgm, int16_t *stereo_out, size_t frames) {
    if (!stereo_out || !frames) return;
    if (!bgm || !bgm->active) {
        memset(stereo_out, 0, frames * 2u * sizeof(int16_t));
        return;
    }
    double mvol = (bgm->master_vol / 127.0) * 0.55;
    for (size_t f = 0; f < frames; ++f) {
        if (bgm->samples_until_next <= 0.0)
            bgm_advance_events(bgm);
        bgm->samples_until_next -= 1.0;

        double mix_l = 0.0, mix_r = 0.0;
        for (unsigned v = 0; v < RUNWAY_BGM_VOICES; ++v) {
            runway_bgm_voice *vc = &bgm->voices[v];
            if (!vc->active) continue;
            if (vc->gate_rem > 0u) {
                if (--vc->gate_rem == 0u) vc->eg_state = EG_RELEASE;
            } else {
                vc->eg_state = EG_RELEASE;
            }
            if (vc->eg_state != EG_ATTACK && vc->atten >= 960.0) {
                vc->active = 0;
                continue;
            }
            if (!vc->ssctl && vc->position >= (double)vc->samples) {
                if (!vc->loop_mode || vc->loop_start >= vc->samples) {
                    vc->active = 0;
                    continue;
                }
                vc->position = vc->loop_start + fmod(vc->position - vc->loop_start,
                                                     (double)(vc->samples - vc->loop_start));
            }
            vc->lfsr = (vc->lfsr >> 1u) ^ (uint32_t)(-(int32_t)(vc->lfsr & 1u) & 0x12000u);
            double pcm = (vc->ssctl == 1u)
                       ? ((vc->lfsr & 1u) ? 20000.0 : -20000.0)
                       : cubic_sample(vc->data, vc->samples, vc->pcm8,
                                      vc->loop_mode, vc->loop_start, vc->position);
            double eg_gain = (vc->atten <= 0.0) ? 1.0 : pow(2.0, -vc->atten / 64.0);
            if (vc->alfo_depth > 0.0) {
                double aw = 0.5 * (1.0 + lfo_wave(vc->alfows, vc->lfo_phase, vc->lfsr));
                eg_gain *= (1.0 - vc->alfo_depth * aw);
            }
            double ch_v = bgm->ch_vol[vc->channel] / 127.0;
            double amp = pcm * vc->vel_gain * ch_v * eg_gain * mvol;
            mix_l += amp * vc->pan_l;
            mix_r += amp * vc->pan_r;

            double step = vc->base_step;
            if (bgm->ch_bend[vc->channel])
                step *= pow(2.0, ((double)bgm->ch_bend[vc->channel] * (2.0 / 64.0)) / 12.0);
            if (vc->plfo_cents > 0.0) {
                double pw = lfo_wave(vc->plfows, vc->lfo_phase, vc->lfsr);
                step *= pow(2.0, (pw * vc->plfo_cents) / 1200.0);
            }
            vc->position += step;
            vc->lfo_phase += vc->lfo_inc;
            if (vc->lfo_phase >= 1.0) vc->lfo_phase -= 1.0;

            if (vc->eg_state == EG_ATTACK) {
                vc->atten -= (1024.0 - vc->atten) * vc->ar_step / 256.0 + vc->ar_step * 0.5;
                if (vc->atten <= 0.0) {
                    vc->atten = 0.0;
                    vc->eg_state = (vc->dl_target > 0.0) ? EG_DECAY1 : EG_DECAY2;
                }
            } else if (vc->eg_state == EG_DECAY1) {
                if (vc->d1_step > 0.0) {
                    vc->atten += vc->d1_step;
                    if (vc->atten >= vc->dl_target) {
                        vc->atten = vc->dl_target;
                        vc->eg_state = EG_DECAY2;
                    }
                }
            } else if (vc->eg_state == EG_DECAY2) {
                vc->atten += vc->d2_step;
            } else {
                vc->atten += vc->rr_step;
            }
        }
        stereo_out[2u * f]      = soft_clip_s16((int32_t)mix_l);
        stereo_out[2u * f + 1u] = soft_clip_s16((int32_t)mix_r);
    }
}
