/* ============================================================================
 * game_state.c — реализация состояния игры.
 *
 * ЧТО ДЕЛАЕТ:
 *   Хранит единственную глобальную структуру GameState, ведёт счётчик кадров,
 *   таймеры затемнения, стек состояний, флаги сюжета и bitmask посещённых хабов.
 *   Содержит детерминированный генератор случайных чисел (xorshift32), чтобы
 *   бои и энкаунтеры были воспроизводимы при одинаковом seed.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/game/. Собирается автоматически через make.
 *   Никаких внешних зависимостей, кроме PSPSDK, у него нет.
 * ==========================================================================*/

#include <pspkernel.h>
#include <psprtc.h>
#include <string.h>
#include "game_state.h"

static GameState g_state;
static int g_ready = 0;

static const char *STATE_NAMES[GS_COUNT] = {
    "BOOT",
    "TITLE",
    "WORLD",
    "BATTLE",
    "DIALOG",
    "MENU",
    "SHOP",
    "CUTSCENE",
    "GAME OVER",
    "ENDING"
};

void game_srand(unsigned int seed)
{
    if (seed == 0u) {
        seed = 0x1B2A4A75u;
    }
    g_state.rng_state = seed;
}

unsigned int game_rand(void)
{
    unsigned int x = g_state.rng_state;
    if (x == 0u) {
        x = 0x1B2A4A75u;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_state.rng_state = x;
    return x;
}

int game_rand_range(int lo, int hi)
{
    unsigned int span;
    if (hi < lo) {
        int t = lo;
        lo = hi;
        hi = t;
    }
    span = (unsigned int)(hi - lo + 1);
    if (span == 0u) {
        return lo;
    }
    return lo + (int)(game_rand() % span);
}

void game_state_reset_campaign(void)
{
    int i;
    g_state.chapter = 0;
    g_state.gold = 120;
    g_state.difficulty = 1;
    g_state.battle_result = -1;
    g_state.hommage_seen = 0;
    g_state.visited = 0u;
    g_state.playtime_frames = 0u;
    g_state.paused = 0;
    for (i = 0; i < GS_FLAG_COUNT; i++) {
        g_state.flags[i] = 0;
    }
}

void game_state_init(void)
{
    u64 tick;
    int i;

    memset(&g_state, 0, sizeof(g_state));

    g_state.current = GS_BOOT;
    g_state.previous = GS_BOOT;
    g_state.stack_top = 0;
    for (i = 0; i < GS_STACK_DEPTH; i++) {
        g_state.stack[i] = GS_BOOT;
    }
    g_state.frame = 0u;
    g_state.dt = 1.0f / 60.0f;
    g_state.fade_mode = GS_FADE_NONE;
    g_state.fade_timer = 0;
    g_state.fade_length = 1;
    g_state.requested = -1;

    if (sceRtcGetCurrentTick(&tick) < 0) {
        tick = 0x2468ACE1u;
    }
    game_srand((unsigned int)tick);

    game_state_reset_campaign();
    g_ready = 1;
}

void game_state_update(void)
{
    if (!g_ready) {
        return;
    }

    g_state.frame++;
    if (!g_state.paused) {
        g_state.playtime_frames++;
    }

    if (g_state.fade_mode != GS_FADE_NONE) {
        if (g_state.fade_timer > 0) {
            g_state.fade_timer--;
        }
        if (g_state.fade_timer == 0) {
            if (g_state.fade_mode == GS_FADE_IN) {
                g_state.fade_mode = GS_FADE_NONE;
            }
        }
    }
}

GameState *game_state_get(void)
{
    return &g_state;
}

int game_state_current(void)
{
    return g_state.current;
}

int game_state_previous(void)
{
    return g_state.previous;
}

void game_state_set(int id)
{
    if (id < 0 || id >= GS_COUNT) {
        return;
    }
    if (id == g_state.current) {
        return;
    }
    g_state.previous = g_state.current;
    g_state.current = id;
}

void game_state_push(int id)
{
    if (id < 0 || id >= GS_COUNT) {
        return;
    }
    if (g_state.stack_top >= GS_STACK_DEPTH) {
        return;
    }
    g_state.stack[g_state.stack_top] = g_state.current;
    g_state.stack_top++;
    g_state.previous = g_state.current;
    g_state.current = id;
}

int game_state_pop(void)
{
    int id;
    if (g_state.stack_top <= 0) {
        return g_state.current;
    }
    g_state.stack_top--;
    id = g_state.stack[g_state.stack_top];
    g_state.previous = g_state.current;
    g_state.current = id;
    return id;
}

const char *game_state_name(int id)
{
    if (id < 0 || id >= GS_COUNT) {
        return "UNKNOWN";
    }
    return STATE_NAMES[id];
}

void game_state_request(int id)
{
    if (id < 0 || id >= GS_COUNT) {
        return;
    }
    g_state.requested = id;
}

int game_state_take_request(void)
{
    int id = g_state.requested;
    g_state.requested = -1;
    return id;
}

void game_state_fade_out(int frames)
{
    if (frames < 1) {
        frames = 1;
    }
    g_state.fade_mode = GS_FADE_OUT;
    g_state.fade_length = frames;
    g_state.fade_timer = frames;
}

void game_state_fade_in(int frames)
{
    if (frames < 1) {
        frames = 1;
    }
    g_state.fade_mode = GS_FADE_IN;
    g_state.fade_length = frames;
    g_state.fade_timer = frames;
}

int game_state_fade_done(void)
{
    if (g_state.fade_mode == GS_FADE_NONE) {
        return 1;
    }
    return (g_state.fade_timer == 0) ? 1 : 0;
}

float game_state_fade_amount(void)
{
    float t;
    if (g_state.fade_mode == GS_FADE_NONE) {
        return 0.0f;
    }
    if (g_state.fade_length <= 0) {
        return 0.0f;
    }
    t = (float)g_state.fade_timer / (float)g_state.fade_length;
    if (g_state.fade_mode == GS_FADE_OUT) {
        return 1.0f - t;
    }
    return t;
}

void game_state_flag_set(int index)
{
    if (index < 0 || index >= GS_FLAG_COUNT) {
        return;
    }
    g_state.flags[index] = 1;
}

void game_state_flag_clear(int index)
{
    if (index < 0 || index >= GS_FLAG_COUNT) {
        return;
    }
    g_state.flags[index] = 0;
}

int game_state_flag_get(int index)
{
    if (index < 0 || index >= GS_FLAG_COUNT) {
        return 0;
    }
    return (int)g_state.flags[index];
}

void game_state_visit(int hub)
{
    if (hub < 0 || hub >= GS_HUB_COUNT) {
        return;
    }
    g_state.visited |= (1u << hub);
}

int game_state_visited(int hub)
{
    if (hub < 0 || hub >= GS_HUB_COUNT) {
        return 0;
    }
    return (g_state.visited & (1u << hub)) ? 1 : 0;
}

void game_state_add_gold(int amount)
{
    g_state.gold += amount;
    if (g_state.gold < 0) {
        g_state.gold = 0;
    }
    if (g_state.gold > 999999) {
        g_state.gold = 999999;
    }
}

int game_state_gold(void)
{
    return g_state.gold;
}

void game_state_set_chapter(int chapter)
{
    if (chapter < 0) {
        chapter = 0;
    }
    if (chapter > 9) {
        chapter = 9;
    }
    g_state.chapter = chapter;
}

int game_state_chapter(void)
{
    return g_state.chapter;
}