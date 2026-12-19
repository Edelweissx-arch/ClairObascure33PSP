/* ============================================================================
 * save_system.c — чтения и запись сохранений через stdio PSPSDK.
 *
 * ЧТО ДЕЛАЕТ:
 *   Пишет бинарный файл слота в ms0:/PSP/SAVEDATA/, при неудаче — рядом
 *   с EBOOT. Контрольная сумма, магия, версия, превью для меню.
 *   ИСПРАВЛЕНО: при инициализации карта памяти НЕ опрашивается — это
 *   убирало краш на реальном PSP в первые миллисекунды после запуска.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/save/. Меню само вызовет save_system_refresh().
 * ==========================================================================*/

#include <pspkernel.h>
#include <stdio.h>
#include <string.h>
#include "save_system.h"
#include "../game/game_state.h"
#include "../battle/combatant.h"
#include "../world/merchant.h"
#include "../world/world_map.h"
#include "../audio/audio_manager.h"

typedef struct {
    unsigned int  magic;
    unsigned int  version;
    unsigned int  checksum;
    int           chapter;
    int           gold;
    int           difficulty;
    unsigned int  playtime_frames;
    unsigned int  visited;
    unsigned int  rng_state;
    int           current_node;
    int           hommage_seen;
    int           inventory[SHOP_ITEM_COUNT];
    int           party_level[PARTY_SLOTS];
    int           party_hp[PARTY_SLOTS];
    unsigned char flags[GS_FLAG_COUNT];
} SaveData;

static char g_labels[SAVE_SLOT_COUNT][SAVE_LABEL_LEN];
static int  g_exists[SAVE_SLOT_COUNT];
static char g_status[SAVE_STATUS_LEN];
static int  g_last_slot = 0;
static int  g_ready = 0;

static void save_set_status(const char *text)
{
    strncpy(g_status, text, SAVE_STATUS_LEN - 1);
    g_status[SAVE_STATUS_LEN - 1] = '\0';
}

static void save_path_primary(int slot, char *out, unsigned int size)
{
    snprintf(out, size, "ms0:/PSP/SAVEDATA/CO33SLOT%d.BIN", slot);
}

static void save_path_fallback(int slot, char *out, unsigned int size)
{
    snprintf(out, size, "CO33SLOT%d.BIN", slot);
}

static unsigned int save_checksum(const SaveData *d)
{
    const unsigned char *p = (const unsigned char *)d;
    unsigned int i;
    unsigned int sum = 0x5A5A5A5Au;
    for (i = 0; i < sizeof(SaveData); i++) {
        if (i >= 8u && i < 12u) { continue; }
        sum = (sum * 33u) ^ (unsigned int)p[i];
    }
    return sum;
}

static int save_read(int slot, SaveData *out)
{
    char path[80];
    FILE *f;
    unsigned int got;
    unsigned int sum;
    unsigned int stored;
    int attempt;

    for (attempt = 0; attempt < 2; attempt++) {
        if (attempt == 0) {
            save_path_primary(slot, path, sizeof(path));
        } else {
            save_path_fallback(slot, path, sizeof(path));
        }
        f = fopen(path, "rb");
        if (f == NULL) { continue; }
        got = (unsigned int)fread(out, 1, sizeof(SaveData), f);
        fclose(f);
        if (got != sizeof(SaveData)) { continue; }
        if (out->magic != SAVE_MAGIC) { continue; }
        if (out->version != SAVE_VERSION) { continue; }
        stored = out->checksum;
        sum = save_checksum(out);
        if (sum != stored) { continue; }
        return 1;
    }
    return 0;
}

static int save_write(int slot, const SaveData *data)
{
    char path[80];
    FILE *f;
    unsigned int put;
    int attempt;

    for (attempt = 0; attempt < 2; attempt++) {
        if (attempt == 0) {
            save_path_primary(slot, path, sizeof(path));
        } else {
            save_path_fallback(slot, path, sizeof(path));
        }
        f = fopen(path, "wb");
        if (f == NULL) { continue; }
        put = (unsigned int)fwrite(data, 1, sizeof(SaveData), f);
        fclose(f);
        if (put == sizeof(SaveData)) { return 1; }
    }
    return 0;
}

void save_system_refresh(void)
{
    SaveData d;
    int slot;
    int minutes;
    int seconds;

    for (slot = 0; slot < SAVE_SLOT_COUNT; slot++) {
        memset(&d, 0, sizeof(d));
        if (save_read(slot, &d)) {
            g_exists[slot] = 1;
            minutes = (int)(d.playtime_frames / 3600u);
            seconds = (int)((d.playtime_frames / 60u) % 60u);
            snprintf(g_labels[slot], SAVE_LABEL_LEN,
                     "CH.%d  %02d:%02d  GOLD %d",
                     d.chapter, minutes, seconds, d.gold);
        } else {
            g_exists[slot] = 0;
            snprintf(g_labels[slot], SAVE_LABEL_LEN, "EMPTY SLOT");
        }
    }
}

/* ВАЖНО: здесь НЕТ обращения к карте памяти.
 * Опрос слотов выполняется только по запросу из меню. */
void save_system_init(void)
{
    if (g_ready) { return; }
    g_last_slot = 0;
    save_set_status("READY");
    g_ready = 1;
}

unsigned int save_system_data_size(void)
{
    return (unsigned int)sizeof(SaveData);
}

int save_system_exists(int slot)
{
    if (slot < 0 || slot >= SAVE_SLOT_COUNT) { return 0; }
    return g_exists[slot];
}

const char *save_system_slot_label(int slot)
{
    if (slot < 0 || slot >= SAVE_SLOT_COUNT) { return "EMPTY SLOT"; }
    return g_labels[slot];
}

const char *save_system_status(void)
{
    return g_status;
}

int save_system_last_slot(void)
{
    return g_last_slot;
}

int save_system_save(int slot)
{
    SaveData d;
    GameState *gs;
    int i;

    if (slot < 0 || slot >= SAVE_SLOT_COUNT) { return 0; }
    gs = game_state_get();

    memset(&d, 0, sizeof(d));
    d.magic = SAVE_MAGIC;
    d.version = SAVE_VERSION;
    d.chapter = gs->chapter;
    d.gold = gs->gold;
    d.difficulty = gs->difficulty;
    d.playtime_frames = gs->playtime_frames;
    d.visited = gs->visited;
    d.rng_state = gs->rng_state;
    d.hommage_seen = gs->hommage_seen;
    d.current_node = world_map_current_node();

    for (i = 0; i < GS_FLAG_COUNT; i++) {
        d.flags[i] = (unsigned char)gs->flags[i];
    }
    for (i = 0; i < SHOP_ITEM_COUNT; i++) {
        d.inventory[i] = merchant_inventory_count(i);
    }
    for (i = 0; i < PARTY_SLOTS; i++) {
        d.party_level[i] = 3 + gs->chapter * 2;
        d.party_hp[i] = 0;
    }
    d.checksum = save_checksum(&d);

    if (!save_write(slot, &d)) {
        save_set_status("WRITE FAILED");
        audio_play_sfx(SFX_CANCEL);
        return 0;
    }
    g_last_slot = slot;
    save_set_status("EXPEDITION RECORDED");
    audio_play_sfx(SFX_CHEST);
    save_system_refresh();
    return 1;
}

int save_system_load(int slot)
{
    SaveData d;
    GameState *gs;
    int i;

    if (slot < 0 || slot >= SAVE_SLOT_COUNT) { return 0; }
    if (!save_read(slot, &d)) {
        save_set_status("NO VALID RECORD");
        audio_play_sfx(SFX_CANCEL);
        return 0;
    }

    gs = game_state_get();
    gs->chapter = d.chapter;
    gs->gold = d.gold;
    gs->difficulty = d.difficulty;
    gs->playtime_frames = d.playtime_frames;
    gs->visited = d.visited;
    gs->hommage_seen = d.hommage_seen;
    if (d.rng_state != 0u) { gs->rng_state = d.rng_state; }
    for (i = 0; i < GS_FLAG_COUNT; i++) {
        gs->flags[i] = d.flags[i];
    }

    merchant_inventory_reset();
    for (i = 0; i < SHOP_ITEM_COUNT; i++) {
        if (d.inventory[i] > 0) {
            merchant_inventory_add(i, d.inventory[i]);
        }
    }

    world_map_travel(d.current_node);
    g_last_slot = slot;
    save_set_status("RECORD RESTORED");
    audio_play_sfx(SFX_CONFIRM);
    return 1;
}

int save_system_delete(int slot)
{
    char path[80];
    int attempt;
    int removed = 0;

    if (slot < 0 || slot >= SAVE_SLOT_COUNT) { return 0; }
    for (attempt = 0; attempt < 2; attempt++) {
        if (attempt == 0) {
            save_path_primary(slot, path, sizeof(path));
        } else {
            save_path_fallback(slot, path, sizeof(path));
        }
        if (remove(path) == 0) { removed = 1; }
    }
    save_system_refresh();
    if (removed) {
        save_set_status("RECORD ERASED");
        audio_play_sfx(SFX_GOMMAGE);
        return 1;
    }
    save_set_status("NOTHING TO ERASE");
    audio_play_sfx(SFX_CANCEL);
    return 0;
}
