/* ============================================================================
 * world_map.c — 42 локации, фон за картой, выбор сессии, квест-ворота.
 *
 * УПРАВЛЕНИЕ:
 *   SELECT карта, CROSS действие/говорить, SQUARE метки объектов,
 *   TRIANGLE смена героя, L стычка, R босс, START меню, CIRCLE титул.
 *   Взаимодействие смотрит на тайл под ногами И на 4 соседних.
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
#include "../game/quest.h"
#include "../battle/battle_system.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"
#include "../save/save_system.h"

#define N(nm,ac,bi,l0,l1,l2,lc,emin,emax,bo,me,ge) \
    { nm, ac, bi, { l0, l1, l2, 0 }, lc, emin, emax, bo, me, ge }

static const WorldNode NODES[WORLD_NODE_COUNT] = {
    N("LUMIERE",              0, BIO_CITY,      1, 0, 0, 1, 0, 0, -1, 1, 0),
    N("THE HARBOUR",          1, BIO_CITY,      0, 2, 0, 2, 0, 1, -1, 1, 0),
    N("SPRING MEADOWS",       1, BIO_MEADOW,    1, 3, 4, 3, 0, 2, -1, 1, 1),
    N("FLYING WATERS",        1, BIO_WATER,     2, 5, 0, 2, 1, 3, -1, 0, 0),
    N("ANCIENT SANCTUARY",    1, BIO_SANCTUARY, 2, 5, 0, 2, 2, 4, -1, 0, 1),
    N("GESTRAL VILLAGE",      1, BIO_VILLAGE,   3, 4, 6, 3, 0, 2, -1, 1, 1),
    N("STONE WAVE CLIFFS",    1, BIO_CLIFF,     5, 7, 0, 2, 3, 5,  8, 0, 0),
    N("ESQUIE NEST",          1, BIO_NEST,      6, 8, 0, 2, 1, 3, -1, 1, 1),
    N("FORGOTTEN BATTLEFIELD",1, BIO_FIELD,     7, 9,21, 3, 4, 6,  9, 0, 1),
    N("THE FERRY",            1, BIO_WATER,     8,10, 0, 2, 2, 4, -1, 1, 0),
    N("PAINTED FOREST",       1, BIO_FOREST,    9,11, 0, 2, 3, 5, -1, 0, 1),
    N("WEEPING GROVE",        1, BIO_FOREST,   10,12, 0, 2, 3, 5, -1, 0, 0),
    N("CHROMA CAVERNS",       1, BIO_CAVE,     11,13, 0, 2, 4, 6, -1, 0, 1),
    N("SALT REEF",            1, BIO_REEF,     12,14, 0, 2, 4, 6, -1, 1, 0),
    N("ASHFALL RIDGE",        1, BIO_ASH,      13,15, 0, 2, 5, 7, -1, 0, 0),
    N("THE LANTERN FIELD",    1, BIO_MEADOW,   14,16, 0, 2, 5, 7, -1, 1, 1),
    N("HOLLOW ARCHIVE",       1, BIO_RUIN,     15,17, 0, 2, 6, 7, -1, 0, 0),
    N("DROWNED CHAPEL",       1, BIO_SANCTUARY,16,18, 0, 2, 6, 7, -1, 0, 1),
    N("GRANDIS CROSSING",     1, BIO_VILLAGE,  17,19, 0, 2, 6, 7, -1, 1, 1),
    N("WHITE SHORE",          1, BIO_SNOW,     18,20, 0, 2, 7, 7, -1, 0, 0),
    N("THE CANVAS GATE",      1, BIO_MONOLITH, 19,21, 0, 2, 7, 7, -1, 0, 0),
    N("OLD LUMIERE",          2, BIO_RUIN,      8,22, 0, 2, 5, 7, -1, 1, 0),
    N("THE PAINTED FOREST",   2, BIO_FOREST,   21,23, 0, 2, 5, 7, -1, 0, 1),
    N("MASK TERRACES",        2, BIO_RUIN,     22,24, 0, 2, 6, 7, -1, 0, 1),
    N("THE VISAGES",          2, BIO_RUIN,     23,25, 0, 2, 6, 7,  3, 0, 1),
    N("SIRENE HALLS",         2, BIO_SANCTUARY,24,26, 0, 2, 7, 7,  7, 1, 1),
    N("THE CHOIR LOFT",       2, BIO_SANCTUARY,25,27, 0, 2, 7, 7, -1, 0, 0),
    N("GREY QUARTER",         2, BIO_CITY,     26,28, 0, 2, 7, 7, -1, 1, 0),
    N("ASHFALL DEEP",         2, BIO_ASH,      27,29, 0, 2, 7, 7, -1, 0, 0),
    N("THE SUNKEN ROAD",      2, BIO_WATER,    28,30, 0, 2, 7, 7, -1, 0, 1),
    N("REEF OF NAMES",        2, BIO_REEF,     29,31, 0, 2, 7, 7, -1, 1, 0),
    N("THE LAST ARCHIVE",     2, BIO_RUIN,     30,32, 0, 2, 7, 7, -1, 0, 0),
    N("DROWNED NAVE",         2, BIO_SANCTUARY,31,33, 0, 2, 7, 7, -1, 0, 1),
    N("THE PALE STAIR",       2, BIO_SNOW,     32,34, 0, 2, 7, 7, -1, 0, 0),
    N("CANDLE TERRACE",       2, BIO_MEADOW,   33,35, 0, 2, 7, 7, -1, 1, 1),
    N("THE GREY GARDEN",      2, BIO_FOREST,   34,36, 0, 2, 7, 7, -1, 0, 0),
    N("WHITE SHORE END",      2, BIO_SNOW,     35,37, 0, 2, 7, 7,  8, 0, 0),
    N("THE MANOR",            2, BIO_RUIN,     36,38, 0, 2, 7, 7, 11, 0, 0),
    N("CURATOR STUDY",        2, BIO_RUIN,     37,39, 0, 2, 7, 7, -1, 0, 0),
    N("THE CANVAS GATE",      2, BIO_MONOLITH, 38,40, 0, 2, 7, 7, -1, 0, 0),
    N("APPROACH",             2, BIO_MONOLITH, 39,41, 0, 2, 7, 7, -1, 0, 0),
    N("THE MONOLITH",         2, BIO_MONOLITH, 40, 0, 0, 1, 7, 7, 10, 0, 0)
};

#undef N

static const unsigned int SKY_TOP[BIO_COUNT] = {
    0xFF3A2E4Au, 0xFF5A3A22u, 0xFF2A4A6Au, 0xFF442A2Au, 0xFF4A2A3Au,
    0xFF463A2Eu, 0xFF524A2Au, 0xFF302E3Au, 0xFF24402Au, 0xFF2E2A34u,
    0xFF2A5A6Au, 0xFF3A3230u, 0xFF3A2E2Au, 0xFF6A7A8Au, 0xFF2E1A1Au
};
static const unsigned int SKY_BOT[BIO_COUNT] = {
    0xFF14101Au, 0xFF120C0Au, 0xFF0A1420u, 0xFF120A0Au, 0xFF140A0Cu,
    0xFF100A08u, 0xFF14100Au, 0xFF08080Cu, 0xFF0A140Au, 0xFF0A0A10u,
    0xFF0A1620u, 0xFF100E0Cu, 0xFF0E0908u, 0xFF1A2028u, 0xFF080505u
};
static const unsigned int GROUND_FAR[BIO_COUNT] = {
    0xFF2A2430u, 0xFF2E5A38u, 0xFF1A3A54u, 0xFF34242Au, 0xFF34202Au,
    0xFF322A24u, 0xFF3A3422u, 0xFF24222Au, 0xFF1E3A26u, 0xFF201E26u,
    0xFF1E4450u, 0xFF2A2422u, 0xFF2A221Eu, 0xFF4A5560u, 0xFF201414u
};

static TileMap g_map;
static SpriteInstance g_hero;
static int g_node = 0;
static int g_built = -1;
static float g_cfx = 0.0f, g_cfy = 0.0f;
static int g_cx = 0, g_cy = 0;
static int g_steps = 0, g_travel = 0, g_tindex = 0;
static char g_msg[WORLD_MSG_LEN];
static int g_msg_timer = 0, g_ready = 0;
static int g_session = 0;
static int g_sess_index = 0;
static int g_sess_slot = 0;

void world_map_message(const char *t)
{
    if (t == NULL) { return; }
    strncpy(g_msg, t, WORLD_MSG_LEN - 1);
    g_msg[WORLD_MSG_LEN - 1] = '\0';
    g_msg_timer = 150;
}

const WorldNode *world_map_node(int i)
{
    if (i < 0 || i >= WORLD_NODE_COUNT) { return &NODES[0]; }
    return &NODES[i];
}

const char *world_map_node_name(int i) { return world_map_node(i)->name; }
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
    g_node = 0; g_built = -1; g_travel = 0; g_tindex = 0;
    g_msg[0] = '\0'; g_msg_timer = 0; g_session = 0;
    sprite_instance_init(&g_hero, CHAR_MAELLE, 8.0f, 8.0f);
    g_ready = 1;
}

void world_map_new_game(void)
{
    GameState *gs = game_state_get();
    game_state_reset_campaign();
    game_state_set_chapter(0);
    merchant_inventory_reset();
    quest_reset();
    gs->hommage_seen = 0;
    g_node = 0;
    g_built = -1;
    g_session = 1;
}

static void camera_snap(void)
{
    g_cx = (int)(g_cfx >= 0.0f ? g_cfx + 0.5f : g_cfx - 0.5f);
    g_cy = (int)(g_cfy >= 0.0f ? g_cfy + 0.5f : g_cfy - 0.5f);
}

static void world_build(void)
{
    const WorldNode *n = world_map_node(g_node);
    tilemap_generate_hub(&g_map, n->biome);
    g_map.origin_x = 240;
    g_map.origin_y = 20;
    g_hero.x = 8.0f; g_hero.y = 8.0f; g_hero.dir = DIR_DOWN;
    g_cfx = 0.0f; g_cfy = 0.0f;
    camera_snap();
    g_steps = 0;
    g_built = g_node;
    if (g_node < 32) { game_state_visit(g_node); }
    quest_on_visit(g_node);
    world_foes_spawn(&g_map, g_node);
}

static void world_after_battle(void)
{
    BattleState *b = battle_state();
    if (b->phase != BP_VICTORY) { return; }
    if (b->is_boss) {
        quest_on_boss(g_node, b->encounter_id);
        if (g_node == 41 && !story_active()) { story_start(STORY_ENDING); }
    }
    b->phase = BP_NONE;
}

void world_map_enter(void)
{
    int any = 0;
    int i;

    world_map_init();
    save_system_refresh();

    if (!g_session) {
        for (i = 0; i < SAVE_SLOT_COUNT; i++) {
            if (save_system_exists(i)) { any = 1; }
        }
        if (any) {
            g_session = 2;
            g_sess_index = 0;
            g_sess_slot = save_system_last_slot();
            if (g_built != g_node) { world_build(); }
            return;
        }
        world_map_new_game();
    }

    if (g_built != g_node) { world_build(); }
    g_travel = 0;
    audio_play_music(MUSIC_MEADOWS);
    world_map_message(world_map_node_name(g_node));
    world_after_battle();

    if (g_node == 21 && game_state_get()->chapter < 2 && !story_active()) {
        story_start(STORY_GUSTAVE);
    }
}

void world_map_travel(int node)
{
    if (node < 0 || node >= WORLD_NODE_COUNT) { return; }
    if (!quest_node_open(node)) {
        world_map_message("THE PATH IS NOT OPEN YET");
        audio_play_sfx(SFX_CANCEL);
        return;
    }
    g_node = node;
    world_build();
    g_travel = 0;
    audio_play_sfx(SFX_CONFIRM);
    world_map_message(world_map_node_name(g_node));
    if (g_node == 21 && game_state_get()->chapter < 2 && !story_active()) {
        story_start(STORY_GUSTAVE);
    }
}

void world_map_start_battle(int boss)
{
    const WorldNode *n = world_map_node(g_node);
    int id;
    if (n->biome == BIO_CITY) {
        world_map_message("NO NEVRONS INSIDE THE CITY");
        return;
    }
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

/* Взаимодействие: тайл под ногами + 4 соседних. */
static void world_interact(void)
{
    static const int OX[5] = { 0, 1, -1, 0, 0 };
    static const int OY[5] = { 0, 0, 0, 1, -1 };
    int tx = (int)(g_hero.x + 0.5f);
    int ty = (int)(g_hero.y + 0.5f);
    int index, prop, k, px, py;

    index = npc_find_near(g_node, tx, ty);
    if (index >= 0) {
        npc_start(index);
        return;
    }
    index = merchant_find_near(g_node, tx, ty);
    if (index >= 0) { merchant_open(index); return; }

    for (k = 0; k < 5; k++) {
        px = tx + OX[k];
        py = ty + OY[k];
        prop = tilemap_prop_get(&g_map, px, py);
        if (prop == PROP_CHEST) {
            tilemap_prop_set(&g_map, px, py, PROP_NONE);
            game_state_add_gold(60);
            quest_on_chest(g_node);
            audio_play_sfx(SFX_CHEST);
            world_map_message("CHEST OPENED  +60 GOLD");
            return;
        }
        if (prop == PROP_SIGN) {
            world_map_message(quest_hint());
            audio_play_sfx(SFX_CONFIRM);
            return;
        }
        if (prop == PROP_GATE) {
            g_travel = 1;
            g_tindex = 0;
            audio_play_sfx(SFX_CONFIRM);
            return;
        }
    }
    world_map_message("NOTHING TO USE HERE");
}

static void world_update_session(void)
{
    if (input_repeat(PSP_CTRL_UP) || input_repeat(PSP_CTRL_DOWN)) {
        g_sess_index = (g_sess_index + 1) % 2;
        audio_play_sfx(SFX_CURSOR);
    }
    if (g_sess_index == 0) {
        if (input_repeat(PSP_CTRL_LEFT)) {
            g_sess_slot = (g_sess_slot + SAVE_SLOT_COUNT - 1) % SAVE_SLOT_COUNT;
            audio_play_sfx(SFX_CURSOR);
        }
        if (input_repeat(PSP_CTRL_RIGHT)) {
            g_sess_slot = (g_sess_slot + 1) % SAVE_SLOT_COUNT;
            audio_play_sfx(SFX_CURSOR);
        }
    }
    if (input_pressed(PSP_CTRL_CROSS)) {
        if (g_sess_index == 0) {
            if (save_system_load(g_sess_slot)) {
                g_session = 1;
                g_built = -1;
                world_build();
                world_map_message("EXPEDITION RESUMED");
            } else {
                world_map_message("NO VALID RECORD");
            }
        } else {
            world_map_new_game();
            g_built = -1;
            world_build();
            world_map_message("A NEW EXPEDITION SETS OUT");
        }
        audio_play_sfx(SFX_CONFIRM);
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        game_state_request(GS_TITLE);
    }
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
        g_tindex = (g_tindex + n->link_count - 1) % n->link_count;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_tindex = (g_tindex + 1) % n->link_count;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_pressed(PSP_CTRL_CROSS)) {
        world_map_travel(n->links[g_tindex]);
    }
    if (input_pressed(PSP_CTRL_CIRCLE) || input_pressed(PSP_CTRL_SELECT)) {
        g_travel = 0;
        audio_play_sfx(SFX_CANCEL);
    }
}

static void world_update_walk(void)
{
    float dx = 0.0f, dy = 0.0f, speed = 0.07f;
    float nx, ny, tx, ty;
    int moving = 0, gx, gy, sx, sy, foe = -1;
    int ax = input_analog_x(), ay = input_analog_y();

    if (input_held(PSP_CTRL_UP) || ay < -60) { dy -= speed; moving = 1; }
    if (input_held(PSP_CTRL_DOWN) || ay > 60) { dy += speed; moving = 1; }
    if (input_held(PSP_CTRL_LEFT) || ax < -60) { dx -= speed; moving = 1; }
    if (input_held(PSP_CTRL_RIGHT) || ax > 60) { dx += speed; moving = 1; }

    if (dx > 0.0f && dy == 0.0f) { g_hero.dir = DIR_RIGHT; }
    if (dx < 0.0f && dy == 0.0f) { g_hero.dir = DIR_LEFT; }
    if (dy > 0.0f) { g_hero.dir = DIR_DOWN; }
    if (dy < 0.0f) { g_hero.dir = DIR_UP; }

    if (moving) {
        nx = g_hero.x + dx; ny = g_hero.y + dy;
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
    tx = (float)(240 - sx); ty = (float)(150 - sy);
    g_cfx += (tx - g_cfx) * 0.18f;
    g_cfy += (ty - g_cfy) * 0.18f;
    if (g_cfx - tx > -0.6f && g_cfx - tx < 0.6f) { g_cfx = tx; }
    if (g_cfy - ty > -0.6f && g_cfy - ty < 0.6f) { g_cfy = ty; }
    camera_snap();

    world_foes_update(&g_map, g_hero.x, g_hero.y, &foe);
    if (foe >= 0) {
        audio_play_sfx(SFX_HIT);
        battle_system_start(foe, 0);
        return;
    }

    if (input_pressed(PSP_CTRL_SELECT)) {
        g_travel = 1; g_tindex = 0;
        audio_play_sfx(SFX_CONFIRM);
    }
    if (input_pressed(PSP_CTRL_CROSS)) { world_interact(); }
    if (input_pressed(PSP_CTRL_SQUARE)) {
        tilemap_set_markers(!tilemap_markers());
        world_map_message(tilemap_markers() ? "MARKERS ON" : "MARKERS OFF");
        audio_play_sfx(SFX_CURSOR);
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
    if (story_active()) { story_update(); return; }
    if (g_session == 2) { world_update_session(); return; }
    if (npc_conversation_active()) { npc_update(); return; }
    if (g_travel) { world_update_travel(); return; }
    world_update_walk();
}

/* Фон за пределами карты: небо, дальний план, земля, дымка. */
static void world_backdrop(int biome)
{
    unsigned int top = SKY_TOP[biome];
    unsigned int bot = SKY_BOT[biome];
    unsigned int far = GROUND_FAR[biome];
    unsigned int mid = renderer_mix(far, bot, 90);
    unsigned int near = renderer_mix(far, 0xFF000000u, 30);
    unsigned int seed = (unsigned int)biome * 2654435761u;
    int i, h;

    renderer_rect(0.0f, 0.0f, 480.0f, 272.0f, top);
    renderer_gradient_v(0.0f, 0.0f, 480.0f, 150.0f, top, bot);

    for (i = 0; i < 24; i++) {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        h = 14 + (int)(seed % 46u);
        renderer_rect((float)(i * 20), (float)(150 - h), 20.0f, (float)h, mid);
    }
    renderer_rect(0.0f, 150.0f, 480.0f, 122.0f, far);
    renderer_rect(0.0f, 150.0f, 480.0f, 2.0f,
                  renderer_mix(far, 0xFFFFFFFFu, 22));
    for (i = 0; i < 12; i++) {
        renderer_rect(0.0f, (float)(158 + i * 10), 480.0f, 10.0f,
                      renderer_mix(far, near, (i * 255) / 11));
    }
    for (i = 0; i < 6; i++) {
        renderer_rect(0.0f, (float)(146 + i * 2), 480.0f, 2.0f,
                      renderer_rgba((int)((bot >> 16) & 0xFFu),
                                    (int)((bot >> 8) & 0xFFu),
                                    (int)(bot & 0xFFu), 40 - i * 6));
    }
}

static void world_render_session(void)
{
    char slotline[48];

    renderer_rect(70.0f, 60.0f, 340.0f, 150.0f, 0xF410121Au);
    renderer_rect_outline(70.0f, 60.0f, 340.0f, 150.0f, 1.0f, 0xFFC9A227u);
    renderer_text_center(72, 2, 0xFFC9A227u, "EXPEDITION 33");
    renderer_text_center(96, 1, 0xFF8C97A3u, "RESUME OR BEGIN AGAIN");

    if (g_sess_index == 0) {
        renderer_rect(86.0f, 118.0f, 308.0f, 16.0f, 0x6027A2C9u);
        renderer_text(92, 122, 1, 0xFFC9A227u, ">");
    }
    renderer_text(110, 122, 1,
                  (g_sess_index == 0) ? 0xFFE8E4D8u : 0xFF8C97A3u, "CONTINUE");
    snprintf(slotline, sizeof(slotline), "SLOT %d: %s", g_sess_slot + 1,
             save_system_slot_label(g_sess_slot));
    renderer_text(110, 138, 1, 0xFF5A6068u, slotline);
    renderer_text_right(392, 122, 1, 0xFFC9A227u, "L/R: SLOT");

    if (g_sess_index == 1) {
        renderer_rect(86.0f, 156.0f, 308.0f, 16.0f, 0x6027A2C9u);
        renderer_text(92, 160, 1, 0xFFC9A227u, ">");
    }
    renderer_text(110, 160, 1,
                  (g_sess_index == 1) ? 0xFFE8E4D8u : 0xFF8C97A3u,
                  "NEW EXPEDITION");
    renderer_text(110, 176, 1, 0xFF5A6068u, "ERASES CURRENT PROGRESS");
    renderer_text_center(194, 1, 0xFF8C97A3u, "CROSS: CONFIRM   CIRCLE: TITLE");
}

static void world_render_travel(void)
{
    const WorldNode *n = world_map_node(g_node);
    int i, y, open;

    renderer_rect(70.0f, 44.0f, 340.0f, 180.0f, 0xF410121Au);
    renderer_rect_outline(70.0f, 44.0f, 340.0f, 180.0f, 1.0f, 0xFFC9A227u);
    renderer_text(86, 54, 2, 0xFFC9A227u, "LA TOILE");
    renderer_text(86, 78, 1, 0xFF8C97A3u, quest_hint());
    for (i = 0; i < n->link_count; i++) {
        y = 96 + i * 24;
        open = quest_node_open(n->links[i]);
        if (i == g_tindex) {
            renderer_rect(82.0f, (float)(y - 4), 316.0f, 16.0f, 0x6027A2C9u);
            renderer_text(86, y, 1, 0xFFC9A227u, ">");
        }
        renderer_text(102, y, 1,
                      open ? ((i == g_tindex) ? 0xFFE8E4D8u : 0xFF8C97A3u)
                           : 0xFF6A4A4Au,
                      world_map_node_name(n->links[i]));
        renderer_text_right(396, y, 1, open ? 0xFF3CA85Au : 0xFFA8332Fu,
                            open ? "OPEN" : "LOCKED");
    }
    renderer_text(86, 196, 1, 0xFF5A6068u, "CROSS TRAVEL  CIRCLE CLOSE");
    renderer_text(86, 210, 1, 0xFF8C97A3u,
                  tilemap_markers() ? "SQUARE: MARKERS ON" : "SQUARE: MARKERS OFF");
}

void world_map_render(void)
{
    const WorldNode *n = world_map_node(g_node);
    int sx, sy;
    int tx = (int)(g_hero.x + 0.5f);
    int ty = (int)(g_hero.y + 0.5f);
    int near_npc = npc_find_near(g_node, tx, ty);
    int near_shop = merchant_find_near(g_node, tx, ty);
    int prop = tilemap_prop_get(&g_map, tx, ty);
    char line[96];

    world_backdrop(n->biome);
    tilemap_render(&g_map, g_cx, g_cy);
    npc_render_world(&g_map, g_node, g_cx, g_cy);
    merchant_render_world(&g_map, g_node, g_cx, g_cy);
    world_foes_render(&g_map, g_cx, g_cy);

    tilemap_world_to_screen(&g_map, g_hero.x, g_hero.y, 0.0f, &sx, &sy);
    renderer_rect((float)(sx + g_cx - 9), (float)(sy + g_cy + 2),
                  18.0f, 3.0f, 0x60000000u);
    sprite_draw_character(g_hero.character, g_hero.dir, g_hero.frame,
                          (float)(sx + g_cx - 16), (float)(sy + g_cy - 34),
                          1.0f, 0, 0xFFFFFFFFu);

    renderer_rect(0.0f, 0.0f, 480.0f, 20.0f, 0xD0080A10u);
    renderer_rect(0.0f, 19.0f, 480.0f, 1.0f, 0xFFC9A227u);
    renderer_text(6, 6, 1, 0xFFE8E4D8u, n->name);
    snprintf(line, sizeof(line), "%s  %d/42  GOLD %d",
             story_act_name(), g_node + 1, game_state_gold());
    renderer_text_right(474, 6, 1, 0xFFC9A227u, line);

    quest_render_tracker();

    if (tilemap_markers()) {
        renderer_rect(0.0f, 226.0f, 480.0f, 12.0f, 0xB0080A10u);
        renderer_text(6, 228, 1, 0xFF8C97A3u,
                      "MARKED: H HOUSE  C CHEST  ? SIGN  G GATE");
    }

    renderer_rect(0.0f, 240.0f, 480.0f, 32.0f, 0xD0080A10u);
    renderer_rect(0.0f, 240.0f, 480.0f, 1.0f, 0xFFC9A227u);
    if (near_npc >= 0) {
        snprintf(line, sizeof(line), "CROSS: TALK TO %s", npc_name(near_npc));
    } else if (near_shop >= 0) {
        snprintf(line, sizeof(line), "CROSS: TRADE WITH %s",
                 merchant_name(near_shop));
    } else if (prop != PROP_NONE) {
        snprintf(line, sizeof(line), "TILE %d,%d  %s  AT %s", tx, ty,
                 tilemap_tile_name(tilemap_get(&g_map, tx, ty)),
                 tilemap_prop_name(prop));
    } else {
        snprintf(line, sizeof(line), "TILE %d,%d  %s  FOES %d", tx, ty,
                 tilemap_tile_name(tilemap_get(&g_map, tx, ty)),
                 world_foes_alive_count());
    }
    renderer_text(6, 246, 1, 0xFF8C97A3u, line);
    renderer_text(6, 258, 1, 0xFF5A6068u,
                  "SELECT MAP  SQ MARKS  L FIGHT  R BOSS  TRI HERO");

    if (g_travel) { world_render_travel(); }
    if (npc_conversation_active()) { npc_render(); }
    if (g_session == 2) { world_render_session(); }

    if (g_msg_timer > 0 && g_msg[0] != '\0' &&
        !npc_conversation_active() && !story_active() && g_session != 2) {
        renderer_rect(40.0f, 198.0f, 400.0f, 22.0f, 0xE010121Au);
        renderer_rect(40.0f, 198.0f, 400.0f, 1.0f, 0xFFC9A227u);
        renderer_text_center(205, 1, 0xFFE8E4D8u, g_msg);
    }

    if (story_active()) { story_render(); }
}
