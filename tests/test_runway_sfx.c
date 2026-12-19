#include "core/cdimage.h"
#include "core/identity.h"
#include "core/runway_phase.h"
#include "core/runway_sfx.h"
#include "core/saturn_pad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); return 1; } } while (0)

typedef struct {
    unsigned n;
    unsigned ids[8];
    size_t lens[8];
} play_log;

static void play_cb(void *user, const int8_t *pcm, size_t length, unsigned rate) {
    play_log *log = (play_log *)user;
    (void)pcm;
    if (rate != RUNWAY_SFX_RATE) return;
    if (log->n < 8u) {
        log->lens[log->n] = length;
        log->n++;
    }
}

typedef struct {
    const int16_t *pcm;
    size_t frames;
    unsigned rate;
} stereo_capture;

static void capture_stereo(void *user, const int16_t *pcm, size_t frames, unsigned rate) {
    stereo_capture *capture = (stereo_capture *)user;
    capture->pcm = pcm;
    capture->frames = frames;
    capture->rate = rate;
}

int main(void) {
    const char *disc = getenv("MB_DISC1");
    const char *man = getenv("MB_MANIFEST");
    if (!disc || !man) {
        printf("SKIP runway_sfx (set MB_DISC1 and MB_MANIFEST)\n");
        return 0;
    }

    char err[512];
    cdimage cd;
    id_manifest manifest;
    id_result result;
    runway_sfx sfx;
    runway_phase phase;

    CHECK(manifest_load(&manifest, man, err, sizeof err) == 0);
    CHECK(cd_open(&cd, disc, err, sizeof err) == 0);
    CHECK(identity_check(&manifest, &cd, 1, ID_QUICK, &result));
    manifest_free(&manifest);

    /* §12n: load 05SND1 multi-sample bank (span4/span5 map). */
    CHECK(runway_sfx_load(&sfx, &cd) == 0);
    CHECK(sfx.samples[RUNWAY_SFX_WALK].pcm && sfx.samples[RUNWAY_SFX_WALK].length == 3748u);
    CHECK(sfx.samples[RUNWAY_SFX_TALL].pcm && sfx.samples[RUNWAY_SFX_TALL].length == 3748u);
    CHECK(sfx.samples[RUNWAY_SFX_C].pcm && sfx.samples[RUNWAY_SFX_C].length == 68u);
    CHECK(sfx.samples[RUNWAY_SFX_JUMP].pcm && sfx.samples[RUNWAY_SFX_JUMP].length == 612u);
    CHECK(sfx.samples[RUNWAY_SFX_LAND].pcm && sfx.samples[RUNWAY_SFX_LAND].length == 36u);
    CHECK(sfx.seq_counters[0] == 0u && sfx.seq_counters[1] == 3u);

    /* SoundEvent(0xc) host tally (Stand Down path). */
    runway_sfx_sound_event(&sfx, 0xcu);
    runway_sfx_sound_event(&sfx, 0xcu);
    CHECK(sfx.event_hits[0xc] == 2u);

    /* Multi-flag dispatch: walk+jump → 2 plays; StartSequence rotates groups. */
    {
        play_log log = {0};
        unsigned flags = RUNWAY_SFX_FLAG_WALK | RUNWAY_SFX_FLAG_JUMP;
        runway_sfx_dispatch(&sfx, flags, play_cb, &log);
        CHECK(log.n == 2u);
        CHECK(log.lens[0] == 3748u);
        CHECK(log.lens[1] == 612u);
        CHECK(sfx.seq_counters[0] == 1u); /* group 0 advanced (walk) */
        CHECK(sfx.seq_counters[1] == 4u); /* group 1 advanced (jump) */
    }

    /* Live SCSP .TON decoded PCM path: must avoid raw .TON header metadata. */
    {
        play_log log = {0};
        const int8_t *ev_pcm = NULL;
        size_t ev_len = 0;
        CHECK(sfx.live_samples[RUNWAY_SFX_WALK].pcm != NULL);
        CHECK(sfx.live_samples[RUNWAY_SFX_WALK].length >= 180u);
        CHECK(sfx.live_samples[RUNWAY_SFX_WALK].length != 3748u);
        CHECK(sfx.live_samples[RUNWAY_SFX_JUMP].length != 612u);
        runway_sfx_dispatch_pcm(&sfx, RUNWAY_SFX_FLAG_WALK | RUNWAY_SFX_FLAG_JUMP,
                                play_cb, &log);
        CHECK(log.n == 2u);
        CHECK(log.lens[0] == sfx.live_samples[RUNWAY_SFX_WALK].length);
        CHECK(log.lens[1] == sfx.live_samples[RUNWAY_SFX_JUMP].length);
        CHECK(runway_sfx_event_pcm(&sfx, 0x0cu, &ev_pcm, &ev_len) == 0);
        CHECK(ev_pcm != NULL && ev_len > 16u && ev_len != 3748u && ev_len != 68u);
        runway_sfx_frame frame;
        runway_sfx_begin_frame(&frame);
        runway_sfx_emit(0x0cu);
        runway_sfx_emit(0x23u);
        runway_sfx_end_frame();
        runway_sfx_emit(0x0cu); /* No active frame, no stale command. */
        CHECK(frame.count == 2u && frame.commands[0].bank == 0x0cu &&
              frame.commands[1].bank == 0x23u);
        play_log events = {0};
        CHECK(runway_sfx_dispatch_events(&sfx, &frame, play_cb, &events) == 1u);
        CHECK(events.n == 1u && sfx.event_hits[0x0cu] == 3u &&
              sfx.event_hits[0x23u] == 1u);

        /* Unified frame+flags dispatch: unemitted WALK/LAND resolve to authentic 05SND1 SoundEvents (0x02, 0x13) in one mixed batch without duplicating emitted 0x0c. */
        play_log combined = {0};
        runway_sfx_frame cframe;
        runway_sfx_begin_frame(&cframe);
        runway_sfx_emit(0x0cu);
        runway_sfx_end_frame();
        unsigned hits_02_before = sfx.event_hits[0x02u];
        unsigned hits_13_before = sfx.event_hits[0x13u];
        CHECK(runway_sfx_dispatch_frame(&sfx, &cframe,
                                        RUNWAY_SFX_FLAG_TALL | RUNWAY_SFX_FLAG_WALK | RUNWAY_SFX_FLAG_LAND,
                                        play_cb, &combined) == 1u);
        CHECK(combined.n == 1u && combined.lens[0] > 100u);
        CHECK(sfx.event_hits[0x02u] == hits_02_before + 1u);
        CHECK(sfx.event_hits[0x13u] == hits_13_before + 1u);

        /* 44.1 kHz 16-bit stereo SCSP render + RUNWAY SEQ BGM verification. */
        const int16_t *s16 = NULL;
        size_t s16_frames = 0;
        CHECK(runway_sfx_event_pcm16(&sfx, 0x21u, &s16, &s16_frames) == 0);
        CHECK(s16 != NULL && s16_frames > 4000u);
        CHECK(runway_sfx_event_pcm16(&sfx, 0x18u, &s16, &s16_frames) == 0);
        CHECK(s16 != NULL && s16_frames > 4000u);
        /* Scheduling must move both stereo channels, including pitch
         * bends, without stretching the note or trimming its tail. */
        {
            int16_t *copy = malloc(2 * s16_frames * sizeof *copy);
            CHECK(copy != NULL);
            memcpy(copy, s16, 2 * s16_frames * sizeof *copy);
            runway_sfx_frame delayed;
            runway_sfx_begin_frame(&delayed);
            runway_sfx_emit_at(0x18, 724);
            runway_sfx_end_frame();
            stereo_capture capture = {0};
            CHECK(runway_sfx_dispatch_frame_s16(&sfx, &delayed, 0, capture_stereo, &capture) == 1);
            CHECK(capture.frames == s16_frames + 724 && capture.rate == 44100);
            for (unsigned i = 0; i < 724*2; ++i) CHECK(capture.pcm[i] == 0);
            CHECK(!memcmp(capture.pcm + 724*2, copy, 2 * s16_frames * sizeof *copy));
            free(copy);
        }
        CHECK(sfx.bgm_is_seq == 1 && sfx.bgm_seq_bank == 2u && sfx.bgm_seq_song == 0u);
        {
            runway_sfx_bgm bgm;
            int16_t bgm_buf[2048 * 2];
            int peak = 0;
            CHECK(runway_sfx_bgm_init(&bgm, sfx.blob, sfx.blob_size) == 0);
            CHECK(runway_sfx_bgm_select(&bgm, sfx.bgm_seq_bank, sfx.bgm_seq_song, sfx.bgm_seq_vol) == 0);
            runway_sfx_bgm_render(&bgm, bgm_buf, 2048u);
            for (unsigned k = 0; k < 4096u; ++k) {
                int m = bgm_buf[k] < 0 ? -bgm_buf[k] : bgm_buf[k];
                if (m > peak) peak = m;
            }
            CHECK(peak > 100);
        }
    }

    {
        runway_sfx menu_sfx;
        const int8_t *pcm;
        size_t length;
        CHECK(runway_sfx_load_dir(&menu_sfx, &cd, "/03MENU") == 0);
        CHECK(runway_sfx_event_pcm(&menu_sfx, 2u, &pcm, &length) == 0);
        CHECK(pcm != NULL && length > 16u);
        runway_sfx_free(&menu_sfx);
    }

    /* Multi-stage .TON banks: /05MAUSO (span 4) and /14DRUM (span 5 only). */
    {
        runway_sfx mauso_sfx, drum_sfx;
        CHECK(runway_sfx_load_dir(&mauso_sfx, &cd, "/05MAUSO") == 0);
        CHECK(!mauso_sfx.bgm_is_seq && mauso_sfx.bgm_cdda_track == 6);
        CHECK(mauso_sfx.live_samples[RUNWAY_SFX_WALK].pcm != NULL &&
              mauso_sfx.live_samples[RUNWAY_SFX_WALK].length >= 180u);
        runway_sfx_free(&mauso_sfx);
        {
            runway_sfx bb_sfx;
            runway_sfx_bgm bb_bgm;
            CHECK(runway_sfx_load_dir(&bb_sfx, &cd, "/16BIGBNS") == 0);
            CHECK(bb_sfx.bgm_is_seq == 1 && bb_sfx.bgm_seq_bank == 2u && bb_sfx.bgm_seq_song == 0u);
            CHECK(runway_sfx_bgm_init(&bb_bgm, bb_sfx.blob, bb_sfx.blob_size) == 0);
            CHECK(runway_sfx_bgm_select(&bb_bgm, 2u, 0u, 127u) == 0);
            runway_sfx_bgm_handle_event(&bb_bgm, 0x2fu);
            CHECK(bb_bgm.song == 1u && bb_bgm.sub_active == 1);
            runway_sfx_bgm_handle_event(&bb_bgm, 0x31u);
            CHECK(bb_bgm.song == 0u && bb_bgm.sub_active == 0);
            runway_sfx_free(&bb_sfx);
        }
        CHECK(runway_sfx_load_dir(&drum_sfx, &cd, "/14DRUM") == 0);
        CHECK(drum_sfx.live_samples[RUNWAY_SFX_WALK].pcm != NULL &&
              drum_sfx.live_samples[RUNWAY_SFX_WALK].length >= 180u);
        runway_sfx_free(&drum_sfx);
    }

    /* Disc 2 /26LAFF: 63 spoken jokes in 17SND2/18SND3 + MIDI block 7 SFX in 05SND1. */
    {
        const char *disc2 = getenv("MB_DISC2");
        cdimage cd2;
        if (disc2 && disc2[0]) {
            CHECK(cd_open(&cd2, disc2, err, sizeof err) == 0);
            runway_sfx laff_sfx;
            const int8_t *lpcm = NULL;
            size_t llen = 0;
            play_log jlog = {0};
            runway_sfx_frame jframe;
            CHECK(runway_sfx_load_dir(&laff_sfx, &cd2, "/26LAFF") == 0);
            CHECK(laff_sfx.laff_joke_count == 63u);
            unsigned counts[6] = {0}, spoken = 0, replies = 0;
            const int16_t *speech = NULL;
            size_t frames = 0;
            CHECK(runway_sfx_joke_parts(&laff_sfx, 35u) == 2u);
            CHECK(runway_sfx_joke_parts(&laff_sfx, 22u) == 3u);
            CHECK(runway_sfx_joke_parts(&laff_sfx, 5u) == 4u);
            CHECK(runway_sfx_joke_parts(&laff_sfx, 24u) == 5u);
            for (unsigned j = 0; j < laff_sfx.laff_joke_count; ++j) {
                unsigned parts = runway_sfx_joke_parts(&laff_sfx, j);
                CHECK(parts >= 2u && parts <= 5u);
                ++counts[parts];
                for (unsigned p = 1; p <= parts; ++p) {
                    runway_sfx_begin_frame(&jframe);
                    runway_sfx_emit_joke(j, p);
                    runway_sfx_end_frame();
                    CHECK(runway_sfx_take_speech(&laff_sfx, &jframe, &speech, &frames));
                    CHECK(jframe.count == 0u && speech && frames > 100u);
                    size_t k = 0;
                    while (k < frames * 2u && speech[k] == 0) ++k;
                    CHECK(k < frames * 2u);
                    /* Split speech starts its second note after its SEQ delta.
                     * Bank 20 also requires the bounded FFFE voice lengths. */
                    if (j == 20u && p == 3u) CHECK(frames > 5u * RUNWAY_SFX_NATIVE_RATE);
                    if (j == 55u && p == 5u) CHECK(frames > 8u * RUNWAY_SFX_NATIVE_RATE);
                    ++spoken;
                }
                CHECK(runway_sfx_joke_frames(&laff_sfx, j, parts + 1u) == 0u);
                for (unsigned note = 60u; note <= 72u; note += note == 60u ? 1u : 11u) {
                    play_log direct = {0};
                    runway_sfx_begin_frame(&jframe);
                    runway_sfx_emit_joke_note(j, note);
                    runway_sfx_end_frame();
                    unsigned expected = note == 72u || (j >= 26u && j <= 32u);
                    CHECK(runway_sfx_dispatch_events(&laff_sfx, &jframe, play_cb, &direct) == expected);
                    CHECK(direct.n == expected && (!expected || direct.lens[0] > 100u));
                    if (note != 72u) replies += expected;
                }
            }
            CHECK(counts[2] == 1u && counts[3] == 43u && counts[4] == 12u && counts[5] == 7u);
            CHECK(spoken == 214u && replies == 14u);
            printf("LAFF banks=63 spoken=%u replies=%u reaction_notes=63\n", spoken, replies);
            /* One sequence slot. Preserve notes and bank events when replacing
             * a part or stopping speech on the same step. */
            size_t replacement = runway_sfx_joke_frames(&laff_sfx, 24u, 5u);
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(22u, 1u);
            runway_sfx_emit(0x2du);
            runway_sfx_emit_joke_note(26u, 60u);
            runway_sfx_emit_joke(24u, 5u);
            runway_sfx_end_frame();
            CHECK(runway_sfx_take_speech(&laff_sfx, &jframe, &speech, &frames));
            CHECK(speech && frames == replacement);
            CHECK(jframe.count == 2u && jframe.commands[0].bank == 0x2du &&
                  jframe.commands[1].note == 60u && jframe.commands[1].velocity == 127u);
            CHECK(!runway_sfx_take_speech(&laff_sfx, &jframe, &speech, &frames));
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(22u, 1u);
            runway_sfx_stop_joke();
            runway_sfx_end_frame();
            CHECK(runway_sfx_take_speech(&laff_sfx, &jframe, &speech, &frames));
            CHECK(!speech && frames == 0u && jframe.count == 0u);
            CHECK(runway_sfx_event_pcm(&laff_sfx, 0x29u, &lpcm, &llen) == 0 && llen > 100u);
            CHECK(runway_sfx_event_pcm(&laff_sfx, 0x2au, &lpcm, &llen) == 0 && llen > 100u);
            CHECK(runway_sfx_event_pcm(&laff_sfx, 0x2du, &lpcm, &llen) == 0 && llen > 100u);
            CHECK(runway_sfx_event_pcm(&laff_sfx, 0x30u, &lpcm, &llen) == 0 && llen > 100u);
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(22u, 3u);
            runway_sfx_end_frame();
            CHECK(runway_sfx_dispatch_events(&laff_sfx, &jframe, play_cb, &jlog) == 1u);
            CHECK(jlog.n == 1u && jlog.lens[0] > 60000u);
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(256u, 1u);
            runway_sfx_emit_joke(22u, 0u);
            runway_sfx_emit_joke(22u, 6u);
            runway_sfx_emit_joke_note(22u, 62u);
            runway_sfx_end_frame();
            CHECK(jframe.count == 0u);
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(22u, 4u); /* bank 22 has only three parts */
            runway_sfx_end_frame();
            CHECK(runway_sfx_dispatch_events(&laff_sfx, &jframe, play_cb, &jlog) == 0u);
            CHECK(jlog.n == 1u);
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(laff_sfx.laff_joke_count, 1u);
            runway_sfx_end_frame();
            CHECK(jframe.count == 1u);
            CHECK(runway_sfx_dispatch_events(&laff_sfx, &jframe, play_cb, &jlog) == 0u);
            CHECK(jlog.n == 1u);
            runway_sfx_begin_frame(&jframe);
            runway_sfx_emit_joke(22u, 1u);
            runway_sfx_end_frame();
            jframe.commands[0].program = 0u;
            CHECK(runway_sfx_dispatch_events(&laff_sfx, &jframe, play_cb, &jlog) == 0u);
            CHECK(jlog.n == 1u);
            runway_sfx_free(&laff_sfx);
            cd_close(&cd2);
        }
    }

    /* Phase sync: crouch, footsteps in the running cycle, jump and landing. */
    CHECK(runway_phase_load(&phase, &cd) == 0);
    {
        saturn_pad pad = {0};
        saturn_pad_update_host(&pad, 0);
        runway_phase_step(&phase, &pad); /* boot consume */
        saturn_pad_update_host(&pad, MB_PAD_DOWN);
        runway_phase_step(&phase, &pad);
        CHECK(phase.sound_event_id == 0xcu);
        CHECK(phase.sched_enqueued_0c == 1);
        CHECK(phase.sfx_flags & RUNWAY_SFX_FLAG_TALL);

        saturn_pad_update_host(&pad, 0);
        runway_phase_step(&phase, &pad);
        CHECK(phase.sound_event_id == 0u);

        saturn_pad_update_host(&pad, MB_PAD_RIGHT);
        runway_phase_step(&phase, &pad);
        CHECK(phase.state == RUNWAY_ST_WALK && !(phase.sfx_flags & RUNWAY_SFX_FLAG_WALK));

        saturn_pad_update_host(&pad, 0);
        unsigned steps_seen = 0;
        for (int i = 0; i < 64; i++) {
            unsigned previous = phase.mplay.index;
            runway_phase_step(&phase, &pad);
            int footfall = phase.state == RUNWAY_ST_WALK && phase.mplay.index != previous &&
                           (phase.mplay.index == 3 || phase.mplay.index == 13);
            CHECK(!!(phase.sfx_flags & RUNWAY_SFX_FLAG_WALK) == footfall);
            if (footfall) steps_seen |= phase.mplay.index == 3 ? 1u : 2u;
        }
        CHECK(steps_seen == 3u);
        saturn_pad_update_host(&pad, MB_PAD_B);
        runway_phase_step(&phase, &pad);
        if (phase.airborne)
            CHECK(phase.sfx_flags & RUNWAY_SFX_FLAG_JUMP);

        saturn_pad_update_host(&pad, 0);
        {
            int saw_land = 0;
            for (int i = 0; i < 120; i++) {
                runway_phase_step(&phase, &pad);
                if (phase.sfx_flags & RUNWAY_SFX_FLAG_LAND) {
                    saw_land = 1;
                    break;
                }
            }
            CHECK(saw_land);
        }
    }

    runway_phase_free(&phase);
    runway_sfx_free(&sfx);
    cd_close(&cd);

    /* Disc 2 audio regressions: 27FINALE 0x2f TL offset, 20ICE1 0x2c w1==2
     * sequence, 23MOAT/24STAING zero hard-clip, and 26LAFF no CD-DA BGM. */
    {
        const char *disc2 = getenv("MB_DISC2");
        if (disc2 && disc2[0]) {
            cdimage cd2;
            if (cd_open(&cd2, disc2, err, sizeof err) == 0) {
                runway_sfx d2;
                const int16_t *s16 = NULL;
                size_t nf = 0;
                int pk = 0;
                CHECK(runway_sfx_load_dir(&d2, &cd2, "/27FINALE") == 0);
                CHECK(d2.bgm_is_seq == 0 && d2.bgm_cdda_track == 5);
                CHECK(runway_sfx_event_pcm16(&d2, 0x2fu, &s16, &nf) == 0 && nf > 4000u);
                pk = 0;
                for (size_t k = 0; k < nf * 2u; ++k) {
                    int a = s16[k] < 0 ? -s16[k] : s16[k];
                    if (a > pk) pk = a;
                }
                CHECK(pk > 8000);
                runway_sfx_free(&d2);

                CHECK(runway_sfx_load_dir(&d2, &cd2, "/20ICE1") == 0);
                CHECK(d2.bgm_is_seq == 1 && d2.bgm_cdda_track == 0);
                CHECK(runway_sfx_event_pcm16(&d2, 0x2cu, &s16, &nf) == 0 && nf > 8000u);
                pk = 0;
                for (size_t k = 0; k < nf * 2u; ++k) {
                    int a = s16[k] < 0 ? -s16[k] : s16[k];
                    if (a > pk) pk = a;
                }
                CHECK(pk > 8000);
                runway_sfx_free(&d2);

                CHECK(runway_sfx_load_dir(&d2, &cd2, "/23MOAT") == 0);
                CHECK(runway_sfx_event_pcm16(&d2, 0x3au, &s16, &nf) == 0 && nf > 4000u);
                for (size_t k = 0; k < nf * 2u; ++k)
                    CHECK(s16[k] < 32766 && s16[k] > -32767);
                runway_sfx_free(&d2);

                CHECK(runway_sfx_load_dir(&d2, &cd2, "/24STAING") == 0);
                CHECK(runway_sfx_event_pcm16(&d2, 0x29u, &s16, &nf) == 0 && nf > 4000u);
                for (size_t k = 0; k < nf * 2u; ++k)
                    CHECK(s16[k] < 32766 && s16[k] > -32767);
                runway_sfx_free(&d2);

                CHECK(runway_sfx_load_dir(&d2, &cd2, "/26LAFF") == 0);
                CHECK(d2.bgm_is_seq == 0 && d2.bgm_cdda_track == 0);
                runway_sfx_free(&d2);

                cd_close(&cd2);
            }
        }
    }

    printf("OK runway_sfx sequence\n");
    return 0;
}
