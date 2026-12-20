/* ============================================================================
 * game_state.c — состояние, сцены, флаги, посещения, xorshift, фейды.
 *
 * СЕМАНТИКА ФЕЙДОВ (для scene_manager.c):
 *   fade_out(n): режим 1, таймер растёт до n; fade_done()=1 когда дошёл.
 *   fade_in(n):  режим 2, таймер падает до 0; fade_done()=1 когда дошёл.
 *   Режим не сбрасывается сам, чтобы fade_done() оставался истинным до
 *   следующего fade_out/fade_in.
 *
 * reset_campaign(): обнуляет всё, что сериализуется в сохранение, кроме
 *   current/requested/fade — используется титулом для «новой игры».
 * ==========================================================================*/

#include <stddef.h>
#include <string.h>
#include "game_state.h"

static GameState g_state;

static const char *SCENE_NAMES[GS_COUNT] = {
    "BOOT", "TITLE", "WORLD", "BATTLE", "MENU", "DIALOG", "SHOP"
};

void game_state_init(void)
{
    memset(&g_state, 0, sizeof(g_state));
    g_state.current = GS_BOOT;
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

const char *game_state_name(int id)
{
    if (id < 0 || id >= GS_COUNT) { return "BOOT"; }
    return SCENE_NAMES[id];
}

void game_state_set(int id)
{
    if (id < 0 || id >= GS_COUNT) { return; }
    g_state.current = id;
    g_state.requested = -1;
}

void game_state_request(int id)
{
    if (id < 0 || id >= GS_COUNT) { return; }
    g_state.requested = id;
}

int game_state_take_request(void)
{
    int r = g_state.requested;
    g_state.requested = -1;
    return r;
}

void game_state_reset_campaign(void)
{
    int i;
    g_state.chapter = 0;
    g_state.gold = 120;
    g_state.difficulty = 1;
    g_state.playtime_frames = 0;
    g_state.visited = 0;
    g_state.hommage_seen = 0;
    for (i = 0; i < GS_FLAG_COUNT; i++) { g_state.flags[i] = 0; }
    g_state.rng_state = 0x9E3779B9u ^ g_state.frame;
    if (g_state.rng_state == 0u) { g_state.rng_state = 0x1234567u; }
}

void game_state_set_chapter(int chapter)
{
    if (chapter < 0) { chapter = 0; }
    if (chapter > 9) { chapter = 9; }
    g_state.chapter = chapter;
}

void game_state_update(void)
{
    g_state.frame++;
    g_state.playtime_frames++;

    if (g_state.fade_mode == 1) {
        if (g_state.fade_timer < g_state.fade_frames) {
            g_state.fade_timer++;
        }
    } else if (g_state.fade_mode == 2) {
        if (g_state.fade_timer > 0) {
            g_state.fade_timer--;
        }
    }
}

int game_state_chapter(void) { return g_state.chapter; }
int game_state_gold(void) { return g_state.gold; }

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
    int t;
    if (lo > hi) { t = lo; lo = hi; hi = t; }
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

int game_state_fade_done(void)
{
    if (g_state.fade_mode == 1) {
        return (g_state.fade_timer >= g_state.fade_frames) ? 1 : 0;
    }
    if (g_state.fade_mode == 2) {
        return (g_state.fade_timer <= 0) ? 1 : 0;
    }
    return 0;
}

float game_state_fade_amount(void)
{
    if (g_state.fade_mode == 0) { return 0.0f; }
    if (g_state.fade_frames < 1) { return 0.0f; }
    return (float)g_state.fade_timer / (float)g_state.fade_frames;
}
