/* ============================================================================
 * audio_manager_part2.c — синтезатор, секвенсор, микшер. ФИНАЛЬНАЯ ВЕРСИЯ.
 *
 * ЧТО ДЕЛАЕТ:
 *   Эмулирует чип "SG-8": 2 pulse, triangle-бас, wavetable-пэд, noise-перкуссия.
 *   Секвенсор читает паттерны, микшер складывает музыку и 4 голоса эффектов.
 *   ИСПРАВЛЕНО: audio_stop_music() теперь действительно останавливает музыку,
 *   а audio_play_music() снимает паузу.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком. Все мелодии оригинальные.
 * ==========================================================================*/

#include <pspkernel.h>
#include <string.h>
#include "audio_manager.h"

#define MN(note, len, vol) \
    (((unsigned int)(note) << 16) | ((unsigned int)(len) << 8) | (unsigned int)(vol))

static const unsigned int SEMITONE_X256[12] = {
    256u, 271u, 287u, 304u, 323u, 342u, 362u, 384u, 406u, 431u, 456u, 483u
};

static const signed char WAVE32[32] = {
    0, 25, 49, 71, 90, 106, 117, 125, 127, 125, 117, 106, 90, 71, 49, 25,
    0, -25, -49, -71, -90, -106, -117, -125, -127, -125, -117, -106, -90, -71, -49, -25
};

typedef struct {
    unsigned int phase;
    unsigned int inc;
    unsigned int duty_thresh;
    unsigned int lfsr;
    int volume;
    int wave;
    int env_len;
    int env_pos;
    int active;
} SynthVoice;

typedef struct {
    unsigned int pos;
    unsigned int inc;
    int id;
    int length;
    int volume;
    int kind;
    const short *data;
    int active;
} SfxVoice;

typedef struct {
    const char         *name;
    int                 tempo;
    const unsigned int *lead;
    int                 lead_len;
    const unsigned int *bass;
    int                 bass_len;
    const unsigned int *pad;
    int                 pad_len;
    const unsigned int *drum;
    int                 drum_len;
} MusicTrackDef;

static const unsigned int PAT_TITLE_LEAD[] = {
    MN(69,4,200), MN(72,4,180), MN(76,4,210), MN(74,4,180),
    MN(72,4,190), MN(71,4,170), MN(69,6,200), MN(255,2,0),
    MN(65,4,190), MN(69,4,180), MN(72,4,200), MN(71,4,175),
    MN(69,4,190), MN(67,4,170), MN(64,6,185), MN(255,2,0)
};
static const unsigned int PAT_TITLE_BASS[] = {
    MN(45,8,220), MN(45,8,175), MN(41,8,210), MN(41,8,170),
    MN(43,8,210), MN(43,8,170), MN(40,8,200), MN(40,8,165)
};
static const unsigned int PAT_LUM_LEAD[] = {
    MN(74,3,195), MN(76,3,180), MN(77,2,190), MN(74,4,200),
    MN(72,3,185), MN(74,3,175), MN(69,6,195), MN(255,2,0),
    MN(77,3,195), MN(79,3,180), MN(81,2,200), MN(77,4,195),
    MN(76,3,180), MN(74,3,175), MN(72,6,190), MN(255,2,0)
};
static const unsigned int PAT_LUM_BASS[] = {
    MN(50,4,215), MN(57,4,165), MN(50,4,200), MN(57,4,160),
    MN(48,4,210), MN(55,4,165), MN(45,4,205), MN(52,4,160)
};
static const unsigned int PAT_MEADOW_LEAD[] = {
    MN(72,2,175), MN(76,2,165), MN(79,4,190), MN(77,2,170),
    MN(76,2,160), MN(72,4,180), MN(74,2,170), MN(79,2,175),
    MN(81,4,195), MN(79,2,175), MN(76,2,165), MN(72,4,180),
    MN(69,4,175), MN(72,6,185), MN(255,2,0), MN(255,2,0)
};
static const unsigned int PAT_MEADOW_BASS[] = {
    MN(48,8,200), MN(43,8,180), MN(45,8,195), MN(41,8,180),
    MN(48,8,200), MN(43,8,180), MN(45,8,195), MN(48,8,170)
};
static const unsigned int PAT_BATTLE_LEAD[] = {
    MN(69,2,215), MN(69,2,180), MN(72,2,205), MN(74,2,190),
    MN(76,4,220), MN(74,2,195), MN(72,2,185), MN(71,4,205),
    MN(69,2,215), MN(72,2,190), MN(76,2,215), MN(79,2,200),
    MN(81,4,225), MN(79,2,200), MN(76,2,190), MN(74,4,205)
};
static const unsigned int PAT_BATTLE_BASS[] = {
    MN(33,2,230), MN(33,2,190), MN(45,2,215), MN(33,2,190),
    MN(31,2,225), MN(31,2,185), MN(43,2,210), MN(31,2,185),
    MN(33,2,230), MN(33,2,190), MN(45,2,215), MN(33,2,190),
    MN(28,2,225), MN(28,2,185), MN(40,2,210), MN(28,2,185)
};
static const unsigned int PAT_BOSS_LEAD[] = {
    MN(62,2,220), MN(65,2,200), MN(69,2,225), MN(70,2,205),
    MN(69,4,220), MN(65,2,200), MN(62,2,195), MN(60,4,215),
    MN(62,2,220), MN(65,2,200), MN(70,2,225), MN(74,2,210),
    MN(72,4,225), MN(69,2,205), MN(65,2,200), MN(62,4,215)
};
static const unsigned int PAT_PAINTRESS_LEAD[] = {
    MN(64,4,225), MN(67,4,210), MN(71,4,230), MN(72,4,215),
    MN(71,8,235), MN(67,4,210), MN(64,4,205), MN(59,8,225),
    MN(64,4,225), MN(69,4,215), MN(72,4,235), MN(76,4,220),
    MN(74,8,240), MN(71,4,215), MN(67,4,210), MN(64,8,230)
};
static const unsigned int PAT_HOMMAGE_LEAD[] = {
    MN(69,8,170), MN(72,8,160), MN(76,8,175), MN(74,8,165),
    MN(72,8,170), MN(71,8,155), MN(69,12,175), MN(255,4,0)
};
static const unsigned int PAT_HOMMAGE_BASS[] = {
    MN(45,16,165), MN(41,16,160), MN(43,16,160), MN(40,16,155)
};
static const unsigned int PAT_PAD_A[] = {
    MN(57,16,95), MN(53,16,95), MN(55,16,95), MN(52,16,95)
};
static const unsigned int PAT_PAD_B[] = {
    MN(50,16,100), MN(48,16,100), MN(45,16,100), MN(43,16,100)
};
static const unsigned int PAT_DRUM_SLOW[] = {
    MN(0,8,200), MN(2,8,105), MN(1,8,170), MN(2,8,105),
    MN(0,8,195), MN(2,8,105), MN(1,8,170), MN(2,8,110)
};
static const unsigned int PAT_DRUM_FAST[] = {
    MN(0,4,225), MN(2,4,120), MN(1,4,195), MN(2,4,120),
    MN(0,4,215), MN(2,4,120), MN(1,4,195), MN(2,4,125)
};
static const unsigned int PAT_DRUM_NONE[] = {
    MN(255,16,0), MN(255,16,0), MN(255,16,0), MN(255,16,0)
};

#define TRACK(nm, tp, ld, bs, pd, dr) \
    { nm, tp, ld, (int)(sizeof(ld)/sizeof(unsigned int)), \
      bs, (int)(sizeof(bs)/sizeof(unsigned int)), \
      pd, (int)(sizeof(pd)/sizeof(unsigned int)), \
      dr, (int)(sizeof(dr)/sizeof(unsigned int)) }

static const MusicTrackDef TRACKS[MUSIC_COUNT] = {
    TRACK("TITLE - THE PAINTED CITY", 104, PAT_TITLE_LEAD, PAT_TITLE_BASS,
          PAT_PAD_A, PAT_DRUM_SLOW),
    TRACK("LUMIERE - CITY OF LIGHT", 126, PAT_LUM_LEAD, PAT_LUM_BASS,
          PAT_PAD_A, PAT_DRUM_SLOW),
    TRACK("SPRING MEADOWS", 112, PAT_MEADOW_LEAD, PAT_MEADOW_BASS,
          PAT_PAD_B, PAT_DRUM_SLOW),
    TRACK("BATTLE - ECLAT", 152, PAT_BATTLE_LEAD, PAT_BATTLE_BASS,
          PAT_PAD_B, PAT_DRUM_FAST),
    TRACK("BOSS - THE DUELLIST", 160, PAT_BOSS_LEAD, PAT_BATTLE_BASS,
          PAT_PAD_B, PAT_DRUM_FAST),
    TRACK("THE PAINTRESS", 92, PAT_PAINTRESS_LEAD, PAT_TITLE_BASS,
          PAT_PAD_A, PAT_DRUM_SLOW),
    TRACK("HOMMAGE", 68, PAT_HOMMAGE_LEAD, PAT_HOMMAGE_BASS,
          PAT_PAD_A, PAT_DRUM_NONE)
};

static SynthVoice g_voice[AUDIO_MUSIC_VOICES];
static SfxVoice   g_sfx_voice[AUDIO_SFX_VOICES];
static const unsigned int *g_pat[AUDIO_MUSIC_VOICES];
static int g_pat_len[AUDIO_MUSIC_VOICES];
static int g_seq_pos[AUDIO_MUSIC_VOICES];
static int g_seq_left[AUDIO_MUSIC_VOICES];
static int g_seq_wave[AUDIO_MUSIC_VOICES];
static int g_seq_track = MUSIC_NONE;
static int g_samples_left = 0;
static int g_samples_per_tick = 6000;

static unsigned int note_inc(int note)
{
    int octave;
    int semi;
    unsigned int freq_x256;
    if (note < 12) { note = 12; }
    if (note > 107) { note = 107; }
    octave = note / 12 - 1;
    semi = note % 12;
    freq_x256 = (4186u * SEMITONE_X256[semi]) >> 8;
    freq_x256 <<= octave;
    return (freq_x256 << 8) / AUDIO_SAMPLE_RATE;
}

static unsigned int pitch_inc(int semitones)
{
    unsigned int inc = 65536u;
    int oct = 0;
    int s = semitones;
    while (s >= 12) { s -= 12; oct++; }
    while (s < 0) { s += 12; oct--; }
    inc = (inc * SEMITONE_X256[s]) >> 8;
    if (oct > 0) { inc <<= oct; }
    if (oct < 0) { inc >>= (-oct); }
    if (inc == 0u) { inc = 1u; }
    return inc;
}

static void voice_off(SynthVoice *v)
{
    v->active = 0;
    v->volume = 0;
    v->env_pos = 0;
    v->env_len = 0;
}

static void voice_note(SynthVoice *v, int note, int vol, int wave,
                       int duty, int env_len)
{
    v->inc = note_inc(note);
    v->volume = vol;
    v->wave = wave;
    v->duty_thresh = (unsigned int)(duty * 16384);
    v->env_len = env_len;
    v->env_pos = 0;
    v->active = 1;
    if (wave == 2) { v->lfsr = 0xACE1u; }
}

static int voice_sample(SynthVoice *v)
{
    int vol;
    int s = 0;
    unsigned int pos;

    if (!v->active) { return 0; }
    vol = v->volume;
    if (v->env_len > 0) {
        if (v->env_pos >= v->env_len) { voice_off(v); return 0; }
        vol = (v->volume * (v->env_len - v->env_pos)) / v->env_len;
        v->env_pos++;
    }
    pos = v->phase >> 16;
    switch (v->wave) {
        case 0:
            s = (pos < v->duty_thresh) ? (vol * 16) : -(vol * 16);
            break;
        case 1: {
            int p = (int)(v->phase >> 17);
            int tri = (p < 16384) ? (p * 2) : (65535 - p * 2);
            s = ((tri - 16384) * vol) >> 10;
            break;
        }
        case 2:
            v->lfsr = (v->lfsr >> 1) ^ ((v->lfsr & 1u) ? 0xB400u : 0u);
            if (v->lfsr == 0u) { v->lfsr = 0xACE1u; }
            s = (v->lfsr & 1u) ? (vol * 16) : -(vol * 16);
            break;
        default: {
            int idx = (int)((v->phase >> 27) & 31u);
            s = ((int)WAVE32[idx] * vol) >> 3;
            break;
        }
    }
    v->phase += v->inc;
    return s;
}

static int sfx_voice_sample(SfxVoice *v)
{
    int idx;
    int s;
    if (!v->active) { return 0; }
    idx = (int)(v->pos >> 16);
    if (idx >= v->length) { v->active = 0; return 0; }
    if (v->kind == 0) {
        s = (int)g_sfx_bank[v->id][idx];
    } else {
        if (v->data == NULL) { v->active = 0; return 0; }
        s = (int)v->data[idx];
    }
    v->pos += v->inc;
    return (s * v->volume) >> 11;
}

static void sfx_trigger(int id, int semitones)
{
    int i;
    int slot = 0;
    if (id < 0 || id >= SFX_COUNT) { return; }
    for (i = 0; i < AUDIO_SFX_VOICES; i++) {
        if (!g_sfx_voice[i].active) { slot = i; break; }
    }
    g_sfx_voice[slot].pos = 0u;
    g_sfx_voice[slot].inc = pitch_inc(semitones);
    g_sfx_voice[slot].id = id;
    g_sfx_voice[slot].length = g_sfx_len[id];
    g_sfx_voice[slot].volume = 255;
    g_sfx_voice[slot].kind = 0;
    g_sfx_voice[slot].data = NULL;
    g_sfx_voice[slot].active = 1;
}

static void vag_trigger(int slot, int volume)
{
    int i;
    int free_slot = AUDIO_SFX_VOICES - 1;
    AudioVagSlot *vs;
    if (slot < 0 || slot >= AUDIO_VAG_SLOTS) { return; }
    vs = &g_vag_slots[slot];
    if (!vs->used || vs->data == NULL) { return; }
    for (i = 0; i < AUDIO_SFX_VOICES; i++) {
        if (!g_sfx_voice[i].active) { free_slot = i; break; }
    }
    g_sfx_voice[free_slot].pos = 0u;
    g_sfx_voice[free_slot].inc = ((unsigned int)vs->rate << 16) / AUDIO_SAMPLE_RATE;
    g_sfx_voice[free_slot].id = slot;
    g_sfx_voice[free_slot].length = vs->length;
    g_sfx_voice[free_slot].volume = volume;
    g_sfx_voice[free_slot].kind = 1;
    g_sfx_voice[free_slot].data = vs->data;
    g_sfx_voice[free_slot].active = 1;
}

static void seq_stop(void)
{
    int c;
    for (c = 0; c < AUDIO_MUSIC_VOICES; c++) {
        voice_off(&g_voice[c]);
        g_seq_pos[c] = 0;
        g_seq_left[c] = 0;
    }
    g_seq_track = MUSIC_NONE;
    g_samples_left = 0;
    g_audio_shared.music_playing = 0;
    g_audio_shared.music_id = MUSIC_NONE;
}

static void seq_start(int id)
{
    const MusicTrackDef *t;
    int c;
    if (id < 0 || id >= MUSIC_COUNT) { seq_stop(); return; }
    t = &TRACKS[id];
    g_pat[0] = t->lead; g_pat_len[0] = t->lead_len; g_seq_wave[0] = 0;
    g_pat[1] = t->bass; g_pat_len[1] = t->bass_len; g_seq_wave[1] = 1;
    g_pat[2] = t->pad;  g_pat_len[2] = t->pad_len;  g_seq_wave[2] = 3;
    g_pat[3] = t->drum; g_pat_len[3] = t->drum_len; g_seq_wave[3] = 2;
    g_samples_per_tick = (AUDIO_SAMPLE_RATE * 60) / (t->tempo * 4);
    if (g_samples_per_tick < 64) { g_samples_per_tick = 64; }
    for (c = 0; c < AUDIO_MUSIC_VOICES; c++) {
        g_seq_pos[c] = 0;
        g_seq_left[c] = 0;
        voice_off(&g_voice[c]);
        g_voice[c].phase = 0u;
    }
    g_samples_left = 0;
    g_seq_track = id;
    g_audio_shared.music_id = id;
    g_audio_shared.music_playing = 1;
    g_audio_shared.music_paused = 0;
    g_audio_shared.music_tick = 0;
}

static void seq_tick(void)
{
    int c;
    for (c = 0; c < AUDIO_MUSIC_VOICES; c++) {
        if (g_seq_left[c] > 0) { g_seq_left[c]--; }
        if (g_seq_left[c] <= 0) {
            unsigned int ev;
            int note;
            int len;
            int vol;
            int env;
            if (g_pat[c] == NULL || g_pat_len[c] <= 0) {
                g_seq_left[c] = 4;
                continue;
            }
            ev = g_pat[c][g_seq_pos[c]];
            note = (int)((ev >> 16) & 0xFFu);
            len = (int)((ev >> 8) & 0xFFu);
            vol = (int)(ev & 0xFFu);
            if (len < 1) { len = 1; }
            g_seq_pos[c] = (g_seq_pos[c] + 1) % g_pat_len[c];
            g_seq_left[c] = len;
            env = len * g_samples_per_tick;
            if (note == 255) {
                voice_off(&g_voice[c]);
            } else if (c == 3) {
                if (note == 0) {
                    voice_note(&g_voice[c], 36, vol, 1, 1, g_samples_per_tick * 2);
                } else if (note == 1) {
                    voice_note(&g_voice[c], 60, vol, 2, 1, g_samples_per_tick * 2);
                } else {
                    voice_note(&g_voice[c], 96, vol, 2, 1, g_samples_per_tick);
                }
            } else if (c == 2) {
                voice_note(&g_voice[c], note, vol, g_seq_wave[c], 1, 0);
            } else {
                voice_note(&g_voice[c], note, vol, g_seq_wave[c],
                           (c == 0) ? 2 : 1, env);
            }
        }
    }
    g_audio_shared.music_tick++;
}

void audio_internal_mix(short *out, int count)
{
    int done = 0;
    int command;
    int mv;
    int sv;
    int master;
    int paused;

    command = g_audio_shared.music_command;
    if (command == 1) {
        g_audio_shared.music_command = 0;
        seq_start(g_audio_shared.music_request_id);
    } else if (command == 2) {
        g_audio_shared.music_command = 0;
        seq_stop();
    }

    while (g_audio_shared.sfx_tail != g_audio_shared.sfx_head) {
        int tail = g_audio_shared.sfx_tail;
        int id = g_audio_shared.sfx_id[tail];
        int pitch = g_audio_shared.sfx_pitch[tail];
        g_audio_shared.sfx_tail = (tail + 1) % AUDIO_SFX_QUEUE;
        sfx_trigger(id, pitch);
    }

    if (g_audio_shared.vag_command != 0) {
        int slot = g_audio_shared.vag_command - 1;
        int vol = g_audio_shared.vag_volume;
        g_audio_shared.vag_command = 0;
        vag_trigger(slot, vol);
    }

    mv = g_audio_shared.music_volume;
    sv = g_audio_shared.sfx_volume;
    master = g_audio_shared.master_volume;
    paused = g_audio_shared.music_paused;

    while (done < count) {
        int chunk = count - done;
        int i;
        int c;
        int music_on = (g_seq_track >= 0 && !paused) ? 1 : 0;

        if (music_on) {
            if (g_samples_left <= 0) {
                seq_tick();
                g_samples_left = g_samples_per_tick;
            }
            if (g_samples_left < chunk) { chunk = g_samples_left; }
        }
        if (chunk <= 0) { chunk = 1; }

        for (i = 0; i < chunk; i++) {
            int macc = 0;
            int sacc = 0;
            int acc;
            if (music_on) {
                for (c = 0; c < AUDIO_MUSIC_VOICES; c++) {
                    macc += voice_sample(&g_voice[c]);
                }
            }
            for (c = 0; c < AUDIO_SFX_VOICES; c++) {
                sacc += sfx_voice_sample(&g_sfx_voice[c]);
            }
            acc = ((macc * mv) + (sacc * sv)) >> 8;
            acc = (acc * master) >> 8;
            if (acc > 32767) { acc = 32767; }
            if (acc < -32768) { acc = -32768; }
            out[done + i] = (short)acc;
        }
        done += chunk;
        if (music_on) { g_samples_left -= chunk; }
    }
}

void audio_internal_init(void)
{
    int i;
    for (i = 0; i < AUDIO_MUSIC_VOICES; i++) {
        memset(&g_voice[i], 0, sizeof(SynthVoice));
        g_pat[i] = NULL;
        g_pat_len[i] = 0;
        g_seq_pos[i] = 0;
        g_seq_left[i] = 0;
        g_seq_wave[i] = 0;
    }
    for (i = 0; i < AUDIO_SFX_VOICES; i++) {
        memset(&g_sfx_voice[i], 0, sizeof(SfxVoice));
    }
    g_seq_track = MUSIC_NONE;
    g_samples_left = 0;
    g_samples_per_tick = 6000;
}

void audio_internal_stop(void)
{
    int i;
    seq_stop();
    for (i = 0; i < AUDIO_SFX_VOICES; i++) {
        g_sfx_voice[i].active = 0;
    }
}

const char *audio_music_name(int id)
{
    if (id < 0 || id >= MUSIC_COUNT) { return "SILENCE"; }
    return TRACKS[id].name;
}