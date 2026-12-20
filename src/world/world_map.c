/* ============================================================================
 * world_map.c — исследование мира.
 *
 * ИСПРАВЛЕНО:
 *   - Камера целочисленная, с мёртвой зоной: на стоянке пиксели не дрожат.
 *   - Лепестки в мире отключены (мелькание мелких точек убрано).
 *   - Сюжет Phase 1 подключён: пролог и финал Акта I.
 *   - Легенда плейсхолдеров; тумблер маркеров — SQUARE в окне карты.
 *
 * УПРАВЛЕНИЕ:
 *   SELECT карта (в ней SQUARE — маркеры), CROSS говорить/красить,
 *   SQUARE кисть, TRIANGLE герой, L стычка, R босс, START меню, CIRCLE титул.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "world_map.h"
#include "npc.h"
#include "merchant.h"
#include "../game/game_state.h"
#include "../game/story.h"
#include "../battle/battle_system.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"

static const WorldNode NODES[WORLD_NODE_COUNT] = {
    { "SPRING MEADOWS", 1, 0, { 1, 2, 0, 0 }, 2, 0, 2, -1, 1, 1,
      0xFF5A3A22u, 0xFF120C0Au },
    { "FLYING WATERS", 1, 1, { 0, 3, 0, 0 }, 2, 1, 3, -1, 0, 0,
      0xFF5A4A1Fu, 0xFF140C08u },
    { "ANCIENT SANCTUARY", 1, 2, { 0, 3, 0, 0 }, 2, 2, 4, -1, 0, 1,
      0xFF442A2Au, 0xFF120A0Au },
    { "GESTRAL VILLAGE", 1, 3, { 1, 2, 4, 0 }, 3, 0, 2, -1, 1, 1,
      0xFF4A2A3Au, 0xFF140A0Cu },
    { "STONE WAVE CLIFFS", 1, 4, { 3, 5, 0, 0 }, 2, 3, 5, 8, 0, 0,
      0xFF463A2Eu, 0xFF100A08u },
    { "ESQUIE NEST", 1, 5, { 4, 6, 0, 0 }, 2, 1, 3, -1, 1, 1,
      0xFF524A2Au, 0xFF14100Au },
    { "FORGOTTEN BATTLEFIELD", 1, 6, { 5, 7, 0, 0 }, 2, 4, 6, 9, 0, 1,
      0xFF302E3Au, 0xFF08080Cu },
    { "OLD LUMIERE", 2, 7, { 6, 8, 0, 0 }, 2, 5, 7, -1, 1, 0,
      0xFF3A2E2Au, 0xFF0E0908u },
    { "THE MANOR", 2, 8, { 7, 9, 0, 0 }, 2, 6, 7, 11, 0, 0,
      0xFF3C2832u, 0xFF10080Au },
    { "VISAGES", 2, 9, { 8, 10, 0, 0 }, 2, 6, 7, 3, 0, 1,
      0xFF42322Eu, 0xFF120A09u },
    { "SIRENE", 2, 10, { 9, 11, 0, 0 }, 2, 7, 7, 7, 1, 1,
      0xFF40243Au, 0xFF10060Cu },
    { "THE MONOLITH", 2, 11, { 10, 0, 0, 0 }, 1, 7, 7, 10, 0, 0,
      0xFF2E1A1Au, 0xFF080505u }
};

static TileMap g_map;
static SpriteInstance g_hero;
static int g_node = 0;
static int g_built_node = -1;
static float g_cam_fx = 0.0f;
static float g_cam_fy = 0.0f;
static int g_cam_x = 0;
static int g_cam_y = 0;
static int g_steps = 0;
static int g_travel = 0;
static int g_travel_index = 0;
static int g_brush = 0;
static char g_msg[WORLD_MSG_LEN];
static int g_msg_timer = 0;
static int g_ready = 0;

static const char *BRUSH_NAMES[3] = { "OCHRE", "INDIGO", "VERMILION" };
static const int BRUSH_TILES[3] = {
    TILE_PAINT_OCHRE, TILE_PAINT_INDIGO, TILE_PAINT_VERMILION
};

void world_map_message(const char *text)
{
    if (text == NULL) { return; }
    strncpy(g_msg, text, WORLD_MSG_LEN - 1);
    g_msg[WORLD_MSG_LEN - 1] = '\0';
    g_msg_timer = 150;
}

const WorldNode *world_map_node(int index)
{
    if (index < 0 || index >= WORLD_NODE_COUNT) { return &NODES[0]; }
    return &NODES[index];
}

const char *world_map_node_name(int index)
{
    return world_map_node(index)->name;
}

int world_map_current_node(void) { return g_node; }
int world_map_travel_open(void) { return g_travel; }
float world_map_hero_x(void) { return g_hero.x; }
float world_map_hero_y(void) { return g_hero.y; }

void world_map_init(void)
{
    if (g_ready) { return; }
    tilemap_system_init();
    npc_system_init();
    merchant_system_init();
    battle_system_init();
    story_system_init();
    g_node = 0;
    g_built_node = -1;
    g_travel = 0;
    g_travel_index = 0;
    g_brush = 0;
    g_msg[0] = '\0';
    g_msg_timer = 0;
    sprite_instance_init(&g_hero, CHAR_MAELLE, 8.0f, 8.0f);
    g_ready = 1;
}

static void camera_snap(void)
{
    g_cam_x = (int)(g_cam_fx >= 0.0f ? g_cam_fx + 0.5f : g_cam_fx - 0.5f);
    g_cam_y = (int)(g_cam_fy >= 0.0f ? g_cam_fy + 0.5f : g_cam_fy - 0.5f);
}

static void world_build(void)
{
    const WorldNode *n = world_map_node(g_node);
    tilemap_generate_hub(&g_map, n->variant);
    g_map.origin_x = 240;
    g_map.origin_y = 20;
    g_hero.x = 8.0f;
    g_hero.y = 8.0f;
    g_hero.dir = DIR_DOWN;
    g_cam_fx = 0.0f;
    g_cam_fy = 0.0f;
    camera_snap();
    g_steps = 0;
    g_built_node = g_node;
    game_state_visit(g_node);
    world_foes_spawn(&g_map, g_node);
}

void world_map_enter(void)
{
    world_map_init();
    if (g_built_node != g_node) { world_build(); }
    g_travel = 0;
    audio_play_music(MUSIC_MEADOWS);
    world_map_message(world_map_node_name(g_node));
    story_on_world_enter(g_node);
}

void world_map_travel(int node)
{
    if (node < 0 || node >= WORLD_NODE_COUNT) { return; }
    g_node = node;
    world_build();
    g_travel = 0;
    audio_play_sfx(SFX_CONFIRM);
    world_map_message(world_map_node_name(g_node));
    story_on_world_enter(g_node);
}

void world_map_start_battle(int boss)
{
    const WorldNode *n = world_map_node(g_node);
    int id;
    if (boss) {
        id = (n->boss >= 0) ? n->boss : ENEMY_DUELLIST;
        battle_system_start(id, 1);
    } else {
        id = n->enemy_min +
             (int)(game_rand() %
                   (unsigned int)(n->enemy_max - n->enemy_min + 1));
        battle_system_start(id, 0);
    }
}

static void world_interact(void)
{
    int tx = (int)(g_hero.x + 0.5f);
    int ty = (int)(g_hero.y + 0.5f);
    int index;

    index = npc_find_near(g_node, tx, ty);
    if (index >= 0) {
        npc_start(index);
        audio_play_sfx(SFX_CONFIRM);
        return;
    }
    index = merchant_find_near(g_node, tx, ty);
    if (index >= 0) {
        merchant_open(index);
        return;
    }
    if (tilemap_prop_get(&g_map, tx, ty) == PROP_CHEST) {
        tilemap_prop_set(&g_map, tx, ty, PROP_NONE);
        game_state_add_gold(60);
        audio_play_sfx(SFX_CHEST);
        world_map_message("CHEST OPENED  +60 GOLD");
        return;
    }
    if (tilemap_prop_get(&g_map, tx, ty) == PROP_SIGN) {
        world_map_message("SIGN: THE CANVAS REMEMBERS EVERY STEP");
        audio_play_sfx(SFX_CONFIRM);
        return;
    }
    if (tilemap_prop_get(&g_map, tx, ty) == PROP_GATE) {
        g_travel = 1;
        g_travel_index = 0;
        audio_play_sfx(SFX_CONFIRM);
        return;
    }
    tilemap_set(&g_map, tx, ty, BRUSH_TILES[g_brush], 0,
                TILE_FLAG_WALK | TILE_FLAG_ENCOUNTER);
    audio_play_sfx(SFX_PAINT);
    world_map_message(BRUSH_NAMES[g_brush]);
}

static void world_update_travel(void)
{
    const WorldNode *n = world_map_node(g_node);
    if (input_pressed(PSP_CTRL_SQUARE)) {
        tilemap_set_markers(!tilemap_markers());
        audio_play_sfx(SFX_CURSOR);
    }
    if (n->link_count <= 0) { g_travel = 0; return; }
    if (input_repeat(PSP_CTRL_UP)) {
        g_travel_index = (g_travel_index + n->link_count - 1) % n->link_count;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_travel_index = (g_travel_index + 1) % n->link_count;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_pressed(PSP_CTRL_CROSS)) {
        world_map_travel(n->links[g_travel_index]);
    }
    if (input_pressed(PSP_CTRL_CIRCLE) || input_pressed(PSP_CTRL_SELECT)) {
        g_travel = 0;
        audio_play_sfx(SFX_CANCEL);
    }
}

static void world_update_walk(void)
{
    float dx = 0.0f;
    float dy = 0.0f;
    float speed = 0.07f;
    float nx;
    float ny;
    float tx;
    float ty;
    int moving = 0;
    int gx;
    int gy;
    int sx;
    int sy;
    int foe_tid = -1;
    int ax = input_analog_x();
    int ay = input_analog_y();

    if (input_held(PSP_CTRL_UP) || ay < -60) { dy -= speed; moving = 1; }
    if (input_held(PSP_CTRL_DOWN) || ay > 60) { dy += speed; moving = 1; }
    if (input_held(PSP_CTRL_LEFT) || ax < -60) { dx -= speed; moving = 1; }
    if (input_held(PSP_CTRL_RIGHT) || ax > 60) { dx += speed; moving = 1; }

    if (dx > 0.0f && dy == 0.0f) { g_hero.dir = DIR_RIGHT; }
    if (dx < 0.0f && dy == 0.0f) { g_hero.dir = DIR_LEFT; }
    if (dy > 0.0f) { g_hero.dir = DIR_DOWN; }
    if (dy < 0.0f) { g_hero.dir = DIR_UP; }

    if (moving) {
        nx = g_hero.x + dx;
        ny = g_hero.y + dy;
        if (tilemap_walkable(&g_map, (int)(nx + 0.5f), (int)(g_hero.y + 0.5f))) {
            g_hero.x = nx;
        }
        if (tilemap_walkable(&g_map, (int)(g_hero.x + 0.5f), (int)(ny + 0.5f))) {
            g_hero.y = ny;
        }
        g_steps++;
        if (g_steps >= 130) {
            g_steps = 0;
            gx = (int)(g_hero.x + 0.5f);
            gy = (int)(g_hero.y + 0.5f);
            if ((tilemap_flags_at(&g_map, gx, gy) & TILE_FLAG_ENCOUNTER) &&
                npc_find_near(g_node, gx, gy) < 0 &&
                merchant_find_near(g_node, gx, gy) < 0) {
                if (game_rand_range(0, 11) == 0) {
                    world_map_start_battle(0);
                    return;
                }
            }
        }
    }

    sprite_instance_update(&g_hero, moving);
    tilemap_world_to_screen(&g_map, g_hero.x, g_hero.y, 0.0f, &sx, &sy);

    tx = (float)(240 - sx);
    ty = (float)(150 - sy);
    g_cam_fx += (tx - g_cam_fx) * 0.18f;
    g_cam_fy += (ty - g_cam_fy) * 0.18f;
    if (g_cam_fx - tx > -0.6f && g_cam_fx - tx < 0.6f) { g_cam_fx = tx; }
    if (g_cam_fy - ty > -0.6f && g_cam_fy - ty < 0.6f) { g_cam_fy = ty; }
    camera_snap();

    world_foes_update(&g_map, g_hero.x, g_hero.y, &foe_tid);
    if (foe_tid >= 0) {
        audio_play_sfx(SFX_HIT);
        battle_system_start(foe_tid, 0);
        return;
    }

    if (input_pressed(PSP_CTRL_SELECT)) {
        g_travel = 1;
        g_travel_index = 0;
        audio_play_sfx(SFX_CONFIRM);
    }
    if (input_pressed(PSP_CTRL_CROSS)) { world_interact(); }
    if (input_pressed(PSP_CTRL_SQUARE)) {
        g_brush = (g_brush + 1) % 3;
        world_map_message(BRUSH_NAMES[g_brush]);
    }
    if (input_pressed(PSP_CTRL_TRIANGLE)) {
        g_hero.character = (g_hero.character + 1) % CHAR_COUNT;
        world_map_message(sprite_character_name(g_hero.character));
    }
    if (input_pressed(PSP_CTRL_LTRIGGER)) { world_map_start_battle(0); }
    if (input_pressed(PSP_CTRL_RTRIGGER)) { world_map_start_battle(1); }
    if (input_pressed(PSP_CTRL_START)) { game_state_request(GS_MENU); }
    if (input_pressed(PSP_CTRL_CIRCLE)) { game_state_request(GS_TITLE); }
}

void world_map_update(void)
{
    if (g_msg_timer > 0) { g_msg_timer--; }

    if (story_active()) {
        story_update();
        return;
    }
    if (npc_conversation_active()) {
        npc_update();
        return;
    }
    if (g_travel) {
        world_update_travel();
        return;
    }
    world_update_walk();
}

static void world_render_travel(void)
{
    const WorldNode *n = world_map_node(g_node);
    int i;
    int y;

    renderer_rect(90.0f, 46.0f, 300.0f, 176.0f, 0xF010121Au);
    renderer_rect_outline(90.0f, 46.0f, 300.0f, 176.0f, 1.0f, 0xFFC9A227u);
    renderer_text(106, 58, 2, 0xFFC9A227u, "LA TOILE");
    renderer_text(106, 82, 1, 0xFF8C97A3u, "TRAVEL TO");
    for (i = 0; i < n->link_count; i++) {
        y = 100 + i * 22;
        if (i == g_travel_index) {
            renderer_rect(102.0f, (float)(y - 4), 276.0f, 16.0f, 0x6027A2C9u);
            renderer_text(106, y, 1, 0xFFC9A227u, ">");
        }
        renderer_text(122, y, 1,
                      (i == g_travel_index) ? 0xFFE8E4D8u : 0xFF8C97A3u,
                      world_map_node_name(n->links[i]));
        if (game_state_visited(n->links[i])) {
            renderer_text_right(374, y, 1, 0xFF3CA85Au, "SEEN");
        }
    }
    renderer_text(106, 186, 1, 0xFF5A6068u, "CROSS TRAVEL   CIRCLE CLOSE");
    renderer_text(106, 202, 1, 0xFF8C97A3u,
                  tilemap_markers() ? "SQUARE: MARKERS ON"
                                    : "SQUARE: MARKERS OFF");
}

void world_map_render(void)
{
    const WorldNode *n = world_map_node(g_node);
    int sx;
    int sy;
    int tx = (int)(g_hero.x + 0.5f);
    int ty = (int)(g_hero.y + 0.5f);
    int near_npc = npc_find_near(g_node, tx, ty);
    int near_shop = merchant_find_near(g_node, tx, ty);
    char line[96];

    renderer_rect(0.0f, 0.0f, 480.0f, 272.0f, n->sky_top);
    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, n->sky_top, n->sky_bottom);

    tilemap_render(&g_map, g_cam_x, g_cam_y);
    npc_render_world(&g_map, g_node, g_cam_x, g_cam_y);
    merchant_render_world(&g_map, g_node, g_cam_x, g_cam_y);
    world_foes_render(&g_map, g_cam_x, g_cam_y);

    tilemap_world_to_screen(&g_map, g_hero.x, g_hero.y, 0.0f, &sx, &sy);
    renderer_rect((float)(sx + g_cam_x - 9), (float)(sy + g_cam_y + 2),
                  18.0f, 3.0f, 0x60000000u);
    sprite_draw_character(g_hero.character, g_hero.dir, g_hero.frame,
                          (float)(sx + g_cam_x - 16),
                          (float)(sy + g_cam_y - 34),
                          1.0f, 0, 0xFFFFFFFFu);

    renderer_rect(0.0f, 0.0f, 480.0f, 20.0f, 0xD0080A10u);
    renderer_rect(0.0f, 19.0f, 480.0f, 1.0f, 0xFFC9A227u);
    renderer_text(6, 6, 1, 0xFFE8E4D8u, n->name);
    snprintf(line, sizeof(line), "%s  FOES %d  GOLD %d",
             story_act_name(), world_foes_alive_count(), game_state_gold());
    renderer_text_right(474, 6, 1, 0xFFC9A227u, line);

    if (tilemap_markers()) {
        renderer_rect(0.0f, 226.0f, 480.0f, 12.0f, 0xB0080A10u);
        renderer_text(6, 228, 1, 0xFF8C97A3u,
                      "T TREE B BUSH R ROCK F FLWR H HOUSE C CHEST G GATE");
    }

    renderer_rect(0.0f, 240.0f, 480.0f, 32.0f, 0xD0080A10u);
    renderer_rect(0.0f, 240.0f, 480.0f, 1.0f, 0xFFC9A227u);
    if (near_npc >= 0) {
        snprintf(line, sizeof(line), "CROSS: TALK TO %s", npc_name(near_npc));
    } else if (near_shop >= 0) {
        snprintf(line, sizeof(line), "CROSS: TRADE WITH %s",
                 merchant_name(near_shop));
    } else {
        snprintf(line, sizeof(line), "TILE %d,%d  %s  BRUSH %s", tx, ty,
                 tilemap_tile_name(tilemap_get(&g_map, tx, ty)),
                 BRUSH_NAMES[g_brush]);
    }
    renderer_text(6, 246, 1, 0xFF8C97A3u, line);
    renderer_text(6, 258, 1, 0xFF5A6068u,
                  "SELECT MAP  L FIGHT  R BOSS  SQ BRUSH  TRI HERO");

    if (g_travel) { world_render_travel(); }
    if (npc_conversation_active()) { npc_render(); }

    if (g_msg_timer > 0 && g_msg[0] != '\0' &&
        !npc_conversation_active() && !story_active()) {
        renderer_rect(40.0f, 200.0f, 400.0f, 22.0f, 0xE010121Au);
        renderer_rect(40.0f, 200.0f, 400.0f, 1.0f, 0xFFC9A227u);
        renderer_text_center(207, 1, 0xFFE8E4D8u, g_msg);
    }

    if (story_active()) { story_render(); }
}
