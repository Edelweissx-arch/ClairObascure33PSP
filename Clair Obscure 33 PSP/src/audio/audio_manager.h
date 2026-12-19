/* ============================================================================
 * audio_manager.h — интерфейс звукового движка. ДОБАВЛЕНЫ ГРОМКОСТИ.
 *
 * ЧТО ТУТ:
 *   Идентификаторы треков и эффектов, общее состояние потоков, публичное API.
 *   Добавлены audio_sfx_volume() и audio_master_volume() для меню опций.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Заменить прежний файл этим целиком. Все старые вызовы работают.
 * ==========================================================================*/

#ifndef CO_AUDIO_MANAGER_H
#define CO_AUDIO_MANAGER_H

#define AUDIO_SAMPLE_RATE   48000
#define AUDIO_SAMPLES       512
#define AUDIO_BUFFERS       2
#define AUDIO_MUSIC_VOICES  4
#define AUDIO_SFX_VOICES    4
#define AUDIO_SFX_QUEUE     8
#define AUDIO_VAG_SLOTS     4
#define AUDIO_SFX_MAX_LEN   8192

typedef enum {
    MUSIC_NONE = -1,
    MUSIC_TITLE = 0,
    MUSIC_LUMIERE,
    MUSIC_MEADOWS,
    MUSIC_BATTLE,
    MUSIC_BOSS,
    MUSIC_PAINTRESS,
    MUSIC_HOMMAGE,
    MUSIC_COUNT
} MusicId;

typedef enum {
    SFX_CURSOR = 0,
    SFX_CONFIRM,
    SFX_CANCEL,
    SFX_HIT,
    SFX_PARRY,
    SFX_PERFECT,
    SFX_MISS,
    SFX_PAINT,
    SFX_HEAL,
    SFX_LEVELUP,
    SFX_CHEST,
    SFX_STEP,
    SFX_GOMMAGE,
    SFX_VICTORY,
    SFX_DEFEAT,
    SFX_COUNT
} SfxId;

typedef struct {
    short *data;
    int    length;
    int    rate;
    int    used;
} AudioVagSlot;

typedef struct {
    volatile int music_command;
    volatile int music_request_id;
    volatile int music_id;
    volatile int music_playing;
    volatile int music_paused;
    volatile int music_volume;
    volatile int sfx_volume;
    volatile int master_volume;
    volatile int music_tick;
    volatile int sfx_head;
    volatile int sfx_tail;
    volatile int sfx_id[AUDIO_SFX_QUEUE];
    volatile int sfx_pitch[AUDIO_SFX_QUEUE];
    volatile int vag_command;
    volatile int vag_volume;
} AudioShared;

extern AudioShared  g_audio_shared;
extern short        g_sfx_bank[SFX_COUNT][AUDIO_SFX_MAX_LEN];
extern int          g_sfx_len[SFX_COUNT];
extern AudioVagSlot g_vag_slots[AUDIO_VAG_SLOTS];

void audio_manager_init(void);
void audio_manager_update(void);
void audio_manager_shutdown(void);
int  audio_manager_ready(void);

void audio_play_music(int id);
void audio_stop_music(void);
void audio_pause_music(int paused);
void audio_set_music_volume(int volume);
void audio_set_sfx_volume(int volume);
void audio_set_master_volume(int volume);
void audio_fade_music(int target_volume, int frames);
int  audio_music_volume(void);
int  audio_sfx_volume(void);
int  audio_master_volume(void);
int  audio_current_music(void);
int  audio_music_tick(void);
const char *audio_music_name(int id);

void audio_play_sfx(int id);
void audio_play_sfx_pitch(int id, int semitones);
const char *audio_sfx_name(int id);

int  audio_register_vag(int slot, const void *data, int size);
void audio_play_vag(int slot, int volume);
int  audio_vag_sample_rate(const void *data);
int  audio_vag_decode(const void *data, int size, short *out, int max_samples);

void audio_internal_init(void);
void audio_internal_mix(short *out, int count);
void audio_internal_stop(void);

#endif