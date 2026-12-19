#ifndef MB_RUNWAY_SFX_H
#define MB_RUNWAY_SFX_H
#include "cdimage.h"
#include "snd1.h"
#include <stddef.h>
#include <stdint.h>

/*
 * RUNWAY SFX bank from /04RUNWAY/05SND1 (§12n).
 * Span 4: 20 PCM8 samples (s05/s07 ≈3748 B footsteps/rattles).
 * Span 5: 24 PCM8 samples (mid/short cues).
 * Saturn path: _SoundEvent @0x204128 walks event records (8×BE32) from SND1
 * component 0; _SoundStartSequence @0x2041d0 rotates group slots then calls
 * a start callback. Host maps phase sfx_flags → concrete PCM samples.
 */

#define RUNWAY_SFX_WALK 0u
#define RUNWAY_SFX_TALL 1u
#define RUNWAY_SFX_C 2u
#define RUNWAY_SFX_JUMP 3u
#define RUNWAY_SFX_LAND 4u
#define RUNWAY_SFX_COUNT 5u

#define RUNWAY_SFX_FLAG_WALK (1u << RUNWAY_SFX_WALK)
#define RUNWAY_SFX_FLAG_TALL (1u << RUNWAY_SFX_TALL)
#define RUNWAY_SFX_FLAG_C (1u << RUNWAY_SFX_C)
#define RUNWAY_SFX_FLAG_JUMP (1u << RUNWAY_SFX_JUMP)
#define RUNWAY_SFX_FLAG_LAND (1u << RUNWAY_SFX_LAND)

#define RUNWAY_SFX_RATE 22050u
#define RUNWAY_SFX_NATIVE_RATE 44100u
#define RUNWAY_SFX_FRAME_LIMIT 64u
/* /26LAFF bank 55, part 5 has 8969 ticks at 960 ticks/s. */
#define RUNWAY_SFX_SPEECH_SECONDS 10u

typedef struct {
    uint8_t kind, bank, program, note, velocity;
    uint16_t start_sample; /* 44.1 kHz stereo frames from this field's origin */
} runway_sfx_command;

typedef struct {
    runway_sfx_command commands[RUNWAY_SFX_FRAME_LIMIT];
    unsigned count;
} runway_sfx_frame;

/* Collect commands only while stepping one phase on this thread. */
void runway_sfx_begin_frame(runway_sfx_frame *frame);
void runway_sfx_end_frame(void);
void runway_sfx_emit(unsigned id);
void runway_sfx_emit_at(unsigned id, unsigned start_sample);
void runway_sfx_emit_note(unsigned channel, unsigned note, unsigned velocity);
void runway_sfx_emit_tone(unsigned bank, unsigned program, unsigned note, unsigned velocity);
void runway_sfx_emit_joke(unsigned joke_index, unsigned part);
void runway_sfx_emit_joke_note(unsigned joke_index, unsigned note);
void runway_sfx_stop_joke(void);

typedef struct {
    const int8_t *pcm;
    size_t length;
} runway_sfx_sample;

typedef struct {
    void *blob;
    size_t blob_size;
    void *snd2_blob;
    size_t snd2_size;
    void *snd3_blob;
    size_t snd3_size;
    unsigned laff_joke_count;
    runway_sfx_sample samples[RUNWAY_SFX_COUNT];
    runway_sfx_sample live_samples[RUNWAY_SFX_COUNT]; /* decoded .TON waveforms */
    int8_t *live_scratch[RUNWAY_SFX_COUNT];
    uint32_t seq_counters[2]; /* SoundStartSequence groups */
    unsigned event_hits[64];  /* SoundEvent(index) host tally */
    uint8_t channel_banks[8][16], channel_programs[8][16];
    uint8_t walk_toggle;
    int bgm_is_seq;
    uint8_t bgm_seq_bank, bgm_seq_song, bgm_seq_vol;
    int bgm_cdda_track;
    int8_t *event_pcm_scratch;
    int32_t *event_mix;
    int16_t *stereo_scratch;
    int32_t *stereo_mix;
} runway_sfx;

int runway_sfx_load(runway_sfx *sfx, cdimage *cd);
/* Load 05SND1 from `iso_dir` (e.g. "/04RUNWAY"). */
int runway_sfx_load_dir(runway_sfx *sfx, cdimage *cd, const char *iso_dir);
void runway_sfx_free(runway_sfx *sfx);

/* _SoundEvent stand-in: record index hit (SND1 event table). */
void runway_sfx_sound_event(runway_sfx *sfx, unsigned event_index);

/*
 * Resolve Saturn SoundEvent(id) from 05SND1 span 0 to 8-bit signed PCM.
 * MIDI records select a tone from the stage bank. Sequence records select a
 * song by bank and ordinal. The returned buffer is valid until the next render.
 */
int runway_sfx_event_pcm(runway_sfx *sfx, unsigned event_id,
                         const int8_t **pcm, size_t *length);

/*
 * _SoundStartSequence stand-in then play mapped PCM for `id`.
 * Returns 0 if a sample was selected (caller plays via host_audio).
 */
int runway_sfx_select(runway_sfx *sfx, unsigned id,
                      const int8_t **pcm, size_t *length);

/* Fire every set bit in flags; invokes play(pcm,len,rate,user) per sample. */
typedef void (*runway_sfx_play_fn)(void *user, const int8_t *pcm, size_t length,
                                   unsigned rate);
typedef void (*runway_sfx_play_s16_fn)(void *user, const int16_t *stereo_pcm,
                                       size_t frames, unsigned rate);
unsigned runway_sfx_dispatch_events(runway_sfx *sfx, const runway_sfx_frame *frame,
                                    runway_sfx_play_fn play, void *user);
unsigned runway_sfx_dispatch_frame(runway_sfx *sfx, const runway_sfx_frame *frame,
                                   unsigned flags, runway_sfx_play_fn play, void *user);
unsigned runway_sfx_dispatch_frame_s16(runway_sfx *sfx, const runway_sfx_frame *frame,
                                       unsigned flags, runway_sfx_play_s16_fn play,
                                       void *user);
int runway_sfx_event_pcm16(runway_sfx *sfx, unsigned event_id,
                           const int16_t **stereo_pcm, size_t *frames);
/* Frames at RUNWAY_SFX_NATIVE_RATE produced by the same spoken-cue renderer. */
size_t runway_sfx_joke_frames(runway_sfx *sfx, unsigned joke_index, unsigned part);
/* Banks are zero-based. Sequence zero describes the one-based spoken parts. */
unsigned runway_sfx_joke_parts(const runway_sfx *sfx, unsigned joke_index);
/* Split off the last command on LAFF sequence slot 0. A stop returns 1 with
 * zero frames. Consume PCM before dispatching the remaining effects. */
int runway_sfx_take_speech(runway_sfx *sfx, runway_sfx_frame *frame,
                           const int16_t **pcm, size_t *frames);
void runway_sfx_dispatch(runway_sfx *sfx, unsigned flags,
                         runway_sfx_play_fn play, void *user);

/* Live playback helpers using decoded SCSP .TON waveforms when present. */
int runway_sfx_select_pcm(runway_sfx *sfx, unsigned id,
                          const int8_t **pcm, size_t *length);
void runway_sfx_dispatch_pcm(runway_sfx *sfx, unsigned flags,
                             runway_sfx_play_fn play, void *user);

/* Streaming 44.1 kHz 16-bit stereo SCSP SEQ BGM player for 05SND1 stage music. */
#define RUNWAY_BGM_VOICES 24u

typedef struct {
    const uint8_t *data;
    size_t samples;
    unsigned loop_start, loop_mode, pcm8, ssctl;
    double position, base_step;
    double vel_gain, pan_l, pan_r;
    double atten, dl_target, d1_step, d2_step, rr_step, ar_step;
    double lfo_phase, lfo_inc, plfo_cents, alfo_depth;
    uint32_t lfsr;
    size_t gate_rem;
    uint8_t plfows, alfows, channel, eg_state, active;
} runway_bgm_voice;

typedef struct {
    const uint8_t *blob;
    size_t blob_size;
    snd1_span spans[12];
    uint8_t bank, song, master_vol;
    uint8_t saved_bank, saved_song, saved_vol;
    int sub_active;
    const uint8_t *seq_data;
    size_t seq_size, song_first, song_end, commands_start;
    size_t cursor, loop_cursor, resume_cursor;
    unsigned division, ntempo, repeat_rem;
    uint32_t gate_ext, step_ext, cur_tick;
    double samples_until_next;
    uint8_t ch_bank[16], ch_prog[16], ch_vol[16], ch_pan[16];
    int16_t ch_bend[16];
    runway_bgm_voice voices[RUNWAY_BGM_VOICES];
    int active;
} runway_sfx_bgm;

int runway_sfx_bgm_init(runway_sfx_bgm *bgm, const void *snd1_blob, size_t snd1_size);
int runway_sfx_bgm_select(runway_sfx_bgm *bgm, unsigned bank, unsigned song, unsigned vol);
void runway_sfx_bgm_handle_event(runway_sfx_bgm *bgm, unsigned event_id);
void runway_sfx_bgm_render(runway_sfx_bgm *bgm, int16_t *stereo_out, size_t frames);

#endif
