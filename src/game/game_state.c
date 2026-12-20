/* ============================================================================
 * game_state.c — состояние игры, флаги, посещения, xorshift-рандом, фейды.
 *
 * ИСПРАВЛЕНО: добавлена game_state_flag_set_off() — сброс флага, нужна
 *   quest_reset() для старта новой экспедиции без остатков старого прогресса.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/game/. Вызывается из scene_manager.c и всех модулей.
 * ==========================================================================*/

#include <stddef.h>
#include <string.h>
#include "game_state.h"

static GameState g_state;

void game_state_init(void)
{
    memset(&g_state, 0, sizeof(g_state));
    g_state.current = GS_TITLE;
    g_state.requested = -1;
    g_state.chapter = 0;
    g_state.gold = 120;
    g_state.difficulty = 1;
    g_state.playtime_frames = 0;
    g_state.visited = 0;
    g_state.rng_state = 0x1234567u;
    g_state.frame = 0;
    g_state.hommage_seen = 0;
    g_state.fade_mode = 0;
    g_state.fade_timer = 0;
    g_state.fade_frames = 1;
}

GameState *game_state_get(void)
{
    return &g_state;
}

void game_state_update(void)
{
    g_state.frame++;
    g_state.playtime_frames++;

    if (g_state.fade_mode == 1) {
        g_state.fade_timer++;
        if (g_state.fade_timer >= g_state.fade_frames) {
            g_state.fade_timer = g_state.fade_frames;
        }
    } else if (g_state.fade_mode == 2) {
        g_state.fade_timer--;
        if (g_state.fade_timer <= 0) {
            g_state.fade_timer = 0;
            g_state.fade_mode = 0;
        }
    }
}

void game_state_request(int state)
{
    if (state < 0 || state >= GS_COUNT) { return; }
    g_state.requested = state;
}

int game_state_chapter(void)
{
    return g_state.chapter;
}

int game_state_gold(void)
{
    return g_state.gold;
}

void game_state_add_gold(int amount)
{
    g_state.gold += amount;
    if (g_state.gold < 0) { g_state.gold = 0; }
    if (g_state.gold > 99999) { g_state.gold = 99999; }
}

void game_state_visit(int node)
{
    if (node < 0 || node >= GS_VISIT_MAX) { return; }
    g_state.visited |= (1u << (unsigned int)node);
}

int game_state_visited(int node)
{
    if (node < 0 || node >= GS_VISIT_MAX) { return 0; }
    return (g_state.visited & (1u << (unsigned int)node)) ? 1 : 0;
}

int game_state_flag_get(int index)
{
    if (index < 0 || index >= GS_FLAG_COUNT) { return 0; }
    return g_state.flags[index] ? 1 : 0;
}

void game_state_flag_set(int index)
{
    if (index < 0 || index >= GS_FLAG_COUNT) { return; }
    g_state.flags[index] = 1;
}

void game_state_flag_set_off(int index)
{
    if (index < 0 || index >= GS_FLAG_COUNT) { return; }
    g_state.flags[index] = 0;
}

unsigned int game_rand(void)
{
    unsigned int x = g_state.rng_state;
    if (x == 0u) { x = 0x9E3779B9u; }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_state.rng_state = x;
    return x;
}

int game_rand_range(int lo, int hi)
{
    unsigned int span;
    if (lo > hi) {
        int t = lo;
        lo = hi;
        hi = t;
    }
    span = (unsigned int)(hi - lo) + 1u;
    return lo + (int)(game_rand() % span);
}

void game_state_fade_out(int frames)
{
    if (frames < 1) { frames = 1; }
    g_state.fade_mode = 1;
    g_state.fade_frames = frames;
    g_state.fade_timer = 0;
}

void game_state_fade_in(int frames)
{
    if (frames < 1) { frames = 1; }
    g_state.fade_mode = 2;
    g_state.fade_frames = frames;
    g_state.fade_timer = frames;
}

float game_state_fade_amount(void)
{
    if (g_state.fade_mode == 0) { return 0.0f; }
    return (float)g_state.fade_timer / (float)g_state.fade_frames;
}
