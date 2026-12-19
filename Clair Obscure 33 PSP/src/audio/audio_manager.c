/* ============================================================================
 * audio_manager.c — ядро звукового движка (часть 1 из 2). ДОБАВЛЕНЫ ГРОМКОСТИ.
 *
 * ЧТО ДЕЛАЕТ:
 *   Резервирует канал, ведёт звуковой поток, генерирует банк эффектов,
 *   декодирует VAG, управляет громкостью и плавными фейдами.
 *   Добавлены audio_sfx_volume() и audio_master_volume().
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком. Вторая половина без изменений.
 * ==========================================================================*/

#include <pspkernel.h>
#include <pspaudio.h>
#include <pspaudiolib.h>
#include <psprtc.h>
#include <stdlib.h>
#include <string.h>
#include "audio_manager.h"

AudioShared  g_audio_shared;
short        g_sfx_bank[SFX_COUNT][AUDIO_SFX_MAX_LEN];
int          g_sfx_len[SFX_COUNT];
AudioVagSlot g_vag_slots[AUDIO_VAG_SLOTS];

static short __attribute__((aligned(64))) g_out[AUDIO_BUFFERS][AUDIO_SAMPLES];
static int g_channel = -1;
static int g_thread_id = -1;
static volatile int g_quit = 0;
static int g_ready = 0;
static int g_fade_target = 200;
static int g_fade_frames = 0;
static int g_fade_start = 200;

typedef struct {
    int kind;
    int freq;
    int length;
    int decay;
    int freq2;
} SfxDef;

static const SfxDef SFX_DEF[SFX_COUNT] = {
    { 0,  880,  900, 3,    0 },
    { 3,  660, 2600, 2,  990 },
    { 4,  660, 2600, 2,  440 },
    { 1,    0, 2200, 3,    0 },
    { 2, 1200, 5000, 2, 1800 },
    { 3,  880, 6000, 1, 1320 },
    { 5,  160, 3400, 3,    0 },
    { 6,    0, 4200, 2,    0 },
    { 3,  520, 6500, 1,  780 },
    { 3,  440, 8000, 1,  880 },
    { 2,  700, 4800, 2, 1050 },
    { 1,    0,  700, 4,    0 },
    { 7,  300, 8192, 1,    0 },
    { 3,  523, 8000, 1, 1046 },
    { 4,  440, 8000, 2,  220 }
};

static const char *SFX_NAMES[SFX_COUNT] = {
    "CURSOR", "CONFIRM", "CANCEL", "HIT", "PARRY",
    "PERFECT", "MISS", "PAINT", "HEAL", "LEVELUP",
    "CHEST", "STEP", "GOMMAGE", "VICTORY", "DEFEAT"
};

static unsigned int noise_next(unsigned int *state)
{
    unsigned int s = *state;
    s = (s >> 1) ^ ((s & 1u) ? 0xB400u : 0u);
    if (s == 0u) { s = 0xACE1u; }
    *state = s;
    return s;
}

static void sfx_generate(int id)
{
    const SfxDef *d = &SFX_DEF[id];
    int n = d->length;
    int arp[4];
    unsigned int phase = 0u;
    unsigned int phase2 = 0u;
    unsigned int lfsr = 0xACE1u + (unsigned int)id * 37u;
    unsigned int base_inc;
    unsigned int inc2;
    int i;

    if (n > AUDIO_SFX_MAX_LEN) { n = AUDIO_SFX_MAX_LEN; }
    if (n < 1) { n = 1; }

    arp[0] = d->freq;
    arp[1] = (d->freq * 5) / 4;
    arp[2] = (d->freq * 3) / 2;
    arp[3] = (d->freq2 > 0) ? d->freq2 : (d->freq * 2);

    base_inc = ((unsigned int)d->freq << 16) / AUDIO_SAMPLE_RATE;
    inc2 = ((unsigned int)d->freq2 << 16) / AUDIO_SAMPLE_RATE;

    for (i = 0; i < n; i++) {
        int env;
        int s = 0;
        unsigned int step_inc = base_inc;
        int remain = n - i;

        env = (remain * 255) / n;
        if (d->decay >= 2) { env = (env * env) / 255; }
        if (d->decay >= 3) { env = (env * env) / 255; }
        if (d->decay >= 4) { env = (env * env) / 255; }

        switch (d->kind) {
            case 0:
                s = ((phase >> 16) < 32768u) ? 12000 : -12000;
                break;
            case 1:
                s = (noise_next(&lfsr) & 1u) ? 11000 : -11000;
                break;
            case 2: {
                int a = ((phase >> 16) < 32768u) ? 6000 : -6000;
                int b = ((phase2 >> 16) < 20000u) ? 4000 : -4000;
                int c = (noise_next(&lfsr) & 1u) ? 3000 : -3000;
                s = a + b + (c * remain) / n;
                break;
            }
            case 3: {
                int step = (i * 4) / n;
                unsigned int f = (unsigned int)arp[step];
                step_inc = (f << 16) / AUDIO_SAMPLE_RATE;
                s = ((phase >> 16) < 32768u) ? 11000 : -11000;
                break;
            }
            case 4: {
                int step = 3 - (i * 4) / n;
                unsigned int f = (unsigned int)arp[step];
                step_inc = (f << 16) / AUDIO_SAMPLE_RATE;
                s = ((phase >> 16) < 32768u) ? 11000 : -11000;
                break;
            }
            case 5: {
                int p = (int)(phase >> 17);
                int tri = (p < 16384) ? (p * 2) : (65535 - p * 2);
                s = ((tri - 16384) * 12000) / 16384;
                break;
            }
            case 6: {
                int nz = (noise_next(&lfsr) & 1u) ? 9000 : -9000;
                int sweep = (i * 255) / n;
                s = (nz * (255 - sweep)) / 255;
                break;
            }
            default: {
                int p = (int)(phase >> 17);
                int tri = (p < 16384) ? (p * 2) : (65535 - p * 2);
                int nz = (noise_next(&lfsr) & 1u) ? 4000 : -4000;
                env = (i * 255) / n;
                if (i > (n * 3) / 4) { env = ((n - i) * 4 * 255) / n; }
                s = ((tri - 16384) * 10000) / 16384 + nz;
                break;
            }
        }

        phase += step_inc;
        phase2 += inc2;
        g_sfx_bank[id][i] = (short)((s * env) / 255);
    }
    g_sfx_len[id] = n;
}

int audio_vag_sample_rate(const void *data)
{
    const unsigned char *p = (const unsigned char *)data;
    if (data == NULL) { return 0; }
    return ((int)p[16] << 24) | ((int)p[17] << 16) |
           ((int)p[18] << 8) | (int)p[19];
}

int audio_vag_decode(const void *data, int size, short *out, int max_samples)
{
    static const int VAG_F[5][2] = {
        { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 }
    };
    const unsigned char *p = (const unsigned char *)data;
    int pos = 48;
    int n = 0;
    int h1 = 0;
    int h2 = 0;

    if (data == NULL || out == NULL || size < 48) { return 0; }
    if (p[0] != 'V' || p[1] != 'A' || p[2] != 'G' || p[3] != 'p') { return 0; }

    while ((pos + 16) <= size && (n + 28) <= max_samples) {
        int shift = p[pos] & 0x0F;
        int pred = (p[pos] >> 4) & 0x0F;
        int flags = p[pos + 1];
        int i;
        int k;

        if (shift > 12) { shift = 12; }
        if (pred > 4) { pred = 4; }

        for (i = 0; i < 14; i++) {
            int byte = p[pos + 2 + i];
            for (k = 0; k < 2; k++) {
                int nib = (k == 0) ? (byte & 0x0F) : ((byte >> 4) & 0x0F);
                int s;
                if (nib & 8) { nib -= 16; }
                s = (nib << 12) >> shift;
                s += (h1 * VAG_F[pred][0] + h2 * VAG_F[pred][1] + 32) >> 6;
                if (s > 32767) { s = 32767; }
                if (s < -32768) { s = -32768; }
                h2 = h1;
                h1 = s;
                out[n] = (short)s;
                n++;
            }
        }
        if (flags & 1) { break; }
        pos += 16;
    }
    return n;
}

int audio_register_vag(int slot, const void *data, int size)
{
    int capacity;
    int decoded;
    int rate;

    if (slot < 0 || slot >= AUDIO_VAG_SLOTS) { return 0; }
    if (data == NULL || size < 48) { return 0; }
    capacity = ((size - 48) / 16) * 28;
    if (capacity < 28) { return 0; }
    if (capacity > 262144) { capacity = 262144; }

    if (g_vag_slots[slot].data != NULL) {
        free(g_vag_slots[slot].data);
        g_vag_slots[slot].data = NULL;
        g_vag_slots[slot].used = 0;
    }
    g_vag_slots[slot].data = (short *)malloc((unsigned int)capacity * 2u);
    if (g_vag_slots[slot].data == NULL) { return 0; }

    decoded = audio_vag_decode(data, size, g_vag_slots[slot].data, capacity);
    if (decoded <= 0) {
        free(g_vag_slots[slot].data);
        g_vag_slots[slot].data = NULL;
        return 0;
    }
    rate = audio_vag_sample_rate(data);
    if (rate < 4000 || rate > 48000) { rate = 22050; }
    g_vag_slots[slot].length = decoded;
    g_vag_slots[slot].rate = rate;
    g_vag_slots[slot].used = 1;
    return decoded;
}

void audio_play_vag(int slot, int volume)
{
    if (slot < 0 || slot >= AUDIO_VAG_SLOTS) { return; }
    if (!g_vag_slots[slot].used) { return; }
    if (volume < 0) { volume = 0; }
    if (volume > 255) { volume = 255; }
    g_audio_shared.vag_volume = volume;
    g_audio_shared.vag_command = slot + 1;
}

static int audio_thread(SceSize args, void *argp)
{
    int index = 0;
    (void)args;
    (void)argp;

    while (!g_quit) {
        if (g_channel < 0) {
            sceKernelDelayThread(20000);
            continue;
        }
        audio_internal_mix(g_out[index], AUDIO_SAMPLES);
        sceAudioOutputPannedBlocking(g_channel, PSP_AUDIO_VOLUME_MAX,
                                     PSP_AUDIO_VOLUME_MAX, g_out[index]);
        index = (index + 1) % AUDIO_BUFFERS;
    }
    return 0;
}

void audio_manager_init(void)
{
    int i;

    if (g_ready) { return; }

    memset(&g_audio_shared, 0, sizeof(g_audio_shared));
    g_audio_shared.music_command = 0;
    g_audio_shared.music_request_id = MUSIC_TITLE;
    g_audio_shared.music_id = MUSIC_NONE;
    g_audio_shared.music_playing = 0;
    g_audio_shared.music_paused = 0;
    g_audio_shared.music_volume = 200;
    g_audio_shared.sfx_volume = 230;
    g_audio_shared.master_volume = 255;
    g_audio_shared.sfx_head = 0;
    g_audio_shared.sfx_tail = 0;
    g_audio_shared.vag_command = 0;

    g_fade_target = 200;
    g_fade_start = 200;
    g_fade_frames = 0;

    for (i = 0; i < AUDIO_VAG_SLOTS; i++) {
        g_vag_slots[i].data = NULL;
        g_vag_slots[i].length = 0;
        g_vag_slots[i].rate = 22050;
        g_vag_slots[i].used = 0;
    }
    for (i = 0; i < SFX_COUNT; i++) {
        sfx_generate(i);
    }
    audio_internal_init();

    memset(g_out, 0, sizeof(g_out));
    g_quit = 0;

    g_channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_SAMPLES,
                                  PSP_AUDIO_FORMAT_MONO);
    if (g_channel < 0) {
        g_ready = 1;
        return;
    }
    g_thread_id = sceKernelCreateThread("co_audio", audio_thread,
                                        0x12, 0x8000, 0, NULL);
    if (g_thread_id >= 0) {
        sceKernelStartThread(g_thread_id, 0, NULL);
    }
    g_ready = 1;
}

void audio_manager_update(void)
{
    if (!g_ready) { return; }
    if (g_fade_frames > 0) {
        int cur = g_audio_shared.music_volume;
        g_fade_frames--;
        if (g_fade_frames == 0) {
            g_audio_shared.music_volume = g_fade_target;
        } else {
            g_audio_shared.music_volume = cur + (g_fade_target - g_fade_start) /
                                          (g_fade_frames + 1);
        }
    }
}

void audio_manager_shutdown(void)
{
    int i;
    if (!g_ready) { return; }
    g_quit = 1;
    if (g_thread_id >= 0) {
        sceKernelWaitThreadEnd(g_thread_id, NULL);
        sceKernelDeleteThread(g_thread_id);
        g_thread_id = -1;
    }
    if (g_channel >= 0) {
        sceAudioChRelease(g_channel);
        g_channel = -1;
    }
    for (i = 0; i < AUDIO_VAG_SLOTS; i++) {
        if (g_vag_slots[i].data != NULL) {
            free(g_vag_slots[i].data);
            g_vag_slots[i].data = NULL;
        }
        g_vag_slots[i].used = 0;
    }
    audio_internal_stop();
    g_ready = 0;
}

int audio_manager_ready(void)
{
    return g_ready;
}

void audio_play_music(int id)
{
    if (id < 0 || id >= MUSIC_COUNT) { return; }
    g_audio_shared.music_request_id = id;
    g_audio_shared.music_command = 1;
}

void audio_stop_music(void)
{
    g_audio_shared.music_command = 2;
}

void audio_pause_music(int paused)
{
    g_audio_shared.music_paused = paused ? 1 : 0;
}

void audio_set_music_volume(int volume)
{
    if (volume < 0) { volume = 0; }
    if (volume > 255) { volume = 255; }
    g_fade_frames = 0;
    g_fade_target = volume;
    g_fade_start = volume;
    g_audio_shared.music_volume = volume;
}

void audio_set_sfx_volume(int volume)
{
    if (volume < 0) { volume = 0; }
    if (volume > 255) { volume = 255; }
    g_audio_shared.sfx_volume = volume;
}

void audio_set_master_volume(int volume)
{
    if (volume < 0) { volume = 0; }
    if (volume > 255) { volume = 255; }
    g_audio_shared.master_volume = volume;
}

void audio_fade_music(int target_volume, int frames)
{
    if (target_volume < 0) { target_volume = 0; }
    if (target_volume > 255) { target_volume = 255; }
    if (frames < 1) { frames = 1; }
    g_fade_start = g_audio_shared.music_volume;
    g_fade_target = target_volume;
    g_fade_frames = frames;
}

int audio_music_volume(void)
{
    return g_audio_shared.music_volume;
}

int audio_sfx_volume(void)
{
    return g_audio_shared.sfx_volume;
}

int audio_master_volume(void)
{
    return g_audio_shared.master_volume;
}

int audio_current_music(void)
{
    return g_audio_shared.music_id;
}

int audio_music_tick(void)
{
    return g_audio_shared.music_tick;
}

void audio_play_sfx(int id)
{
    audio_play_sfx_pitch(id, 0);
}

void audio_play_sfx_pitch(int id, int semitones)
{
    int head;
    int next;
    if (id < 0 || id >= SFX_COUNT) { return; }
    if (semitones < -12) { semitones = -12; }
    if (semitones > 12) { semitones = 12; }
    head = g_audio_shared.sfx_head;
    next = (head + 1) % AUDIO_SFX_QUEUE;
    if (next == g_audio_shared.sfx_tail) { return; }
    g_audio_shared.sfx_id[head] = id;
    g_audio_shared.sfx_pitch[head] = semitones;
    g_audio_shared.sfx_head = next;
}

const char *audio_sfx_name(int id)
{
    if (id < 0 || id >= SFX_COUNT) { return "UNKNOWN"; }
    return SFX_NAMES[id];
}