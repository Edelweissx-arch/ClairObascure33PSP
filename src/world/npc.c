/* ============================================================================
 * npc.c — NPC, разговоры и квесты жестралов.
 *
 * ИСПРАВЛЕНО: метка квеста теперь крупный золотой восклицательный знак
 *   с чёрной обводкой и подпрыгиванием — виден издалека на любом фоне.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/world/. CROSS далее, SQUARE принять, TRIANGLE сдать.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "npc.h"
#include "merchant.h"
#include "../game/game_state.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"

static const NpcDef NPCS[NPC_COUNT] = {
    { 0,  7,  6, "ELISE",         NPC_ROLE_CITIZEN,      0, -1, CHAR_LUNE },
    { 0, 12,  9, "TOULON",        NPC_ROLE_EXPEDITIONER, 1, -1, CHAR_GUSTAVE },
    { 0,  6,  7, "PIERROT",       NPC_ROLE_GESTRAL,      2,  0, CHAR_MONOCO },
    { 2, 10, 12, "SISTER VAIL",   NPC_ROLE_CITIZEN,      3, -1, CHAR_SCIEL },
    { 2, 14,  8, "OLD CARON",     NPC_ROLE_EXPEDITIONER, 4, -1, CHAR_VERSO },
    { 3,  8,  8, "MASTER BRAC",   NPC_ROLE_GESTRAL,      5,  1, CHAR_MONOCO },
    { 3, 12, 10, "LITTLE TAC",    NPC_ROLE_GESTRAL,      6,  2, CHAR_MONOCO },
    { 3, 16, 12, "GRANDIS OHM",   NPC_ROLE_GRANDIS,      7, -1, CHAR_GUSTAVE },
    { 5,  9, 10, "ESQUIE KEEPER", NPC_ROLE_CITIZEN,      8, -1, CHAR_LUNE },
    { 6, 11, 11, "SERGEANT DUC",  NPC_ROLE_EXPEDITIONER, 9, -1, CHAR_GUSTAVE },
    { 7, 10,  9, "WIDOW MAREN",   NPC_ROLE_CITIZEN,      0, -1, CHAR_SCIEL },
    { 9, 13, 12, "MASK KEEPER",   NPC_ROLE_GESTRAL,      5, -1, CHAR_MONOCO },
    { 10, 9, 11, "USHER BELLE",   NPC_ROLE_CITIZEN,      3, -1, CHAR_LUNE },
    { 11, 8, 10, "LAST WATCHER",  NPC_ROLE_EXPEDITIONER, 4, -1, CHAR_VERSO }
};

static const char *DIALOGS[NPC_DIALOG_COUNT][NPC_DIALOG_LINES] = {
    { "THE NUMBER FELL AGAIN THIS MORNING.",
      "MY SISTER WAS THIRTY-THREE. NOW SHE IS PAINT.",
      "GO WEST, EXPEDITIONER. THE MEADOWS REMEMBER YOU.",
      "AND TRY NOT TO BE BRAVE. BE USEFUL." },
    { "I MARCHED WITH THE THIRTY-FIRST. I CAME BACK ALONE.",
      "THEIR JOURNALS ARE STILL OUT THERE, IN THE PAINT.",
      "BRING ONE HOME AND I WILL PAY WHAT I CAN.",
      "WE OWE THE DEAD THEIR WORDS." },
    { "HA! A LIVING ONE! WITH LEGS! WONDERFUL!",
      "PIERROT PLAYS FOR COINS. PIERROT HAS NO COINS.",
      "BRING ME A MUSIC RECORD AND I WILL PLAY LOUD.",
      "LOUD ENOUGH FOR THE MONOLITH TO HEAR." },
    { "WE PRAY IN COLOUR HERE. IT IS ALL WE HAVE LEFT.",
      "OCHRE FOR MERCY. INDIGO FOR SLEEP. VERMILION FOR ANGER.",
      "THE PAINTRESS USES ALL THREE.",
      "SO MUST YOU." },
    { "I HAVE SEEN THIRTY EXPEDITIONS PASS THIS STONE.",
      "NONE RETURNED. YET THE STONE IS STILL WARM.",
      "DO NOT COUNT YOUR YEARS. COUNT YOUR STEPS.",
      "THAT IS THE ONLY ARITHMETIC THAT MATTERS." },
    { "BRAC KEEPS THE VILLAGE. BRAC KEEPS THE BEAT.",
      "THE DRUMS NEED WORDS FROM THE OLD MARCHES.",
      "AN EXPEDITION JOURNAL. THAT IS THE PRICE.",
      "BRAC WILL PAY. BRAC ALWAYS PAYS." },
    { "TAC IS SMALL! TAC IS FAST! TAC WANTS SHINY!",
      "A CHROMA CATALYST! BRIGHT! BRIGHTER THAN TAC!",
      "BRING ONE AND TAC WILL DANCE FOR YOU.",
      "TAC DANCES VERY BADLY. YOU WILL ENJOY IT." },
    { "I AM... SLOW. YOU ARE... QUICK.",
      "THE DIFFERENCE... IS ONLY PAINT.",
      "WALK SOFTLY. THE CANVAS... IS THIN HERE.",
      "GOODBYE... SMALL... FIRE." },
    { "ESQUIE EATS STONES. STONES BECOME ROADS.",
      "SWIM FIRST. THEN FLY. THEN CLIMB. THEN BREAK.",
      "THAT IS THE ORDER OF THE WORLD.",
      "DO NOT ARGUE WITH THE ORDER." },
    { "THIS FIELD HOLDS THIRTY-THREE FLAGS.",
      "WE PLANT ONE EACH YEAR. WE NEVER TAKE THEM DOWN.",
      "THE PAINTRESS COUNTS. SO DO WE.",
      "MAKE HER STOP." }
};

static const NpcQuest QUESTS[NPC_QUEST_COUNT] = {
    { "THE LOST RECORD",     9, 120, "BRING A MUSIC RECORD" },
    { "WORDS OF THE THIRTY", 8, 160, "BRING AN EXPEDITION JOURNAL" },
    { "A BRIGHTER PIGMENT",  6, 220, "BRING A CHROMA CATALYST" }
};

static const char *ROLE_NAMES[4] = {
    "CITIZEN", "GESTRAL", "EXPEDITIONER", "GRANDIS"
};

static int g_active = 0;
static int g_npc = -1;
static int g_line = 0;
static int g_reveal = 0;
static int g_timer = 0;
static char g_status[64];
static int g_status_timer = 0;

void npc_system_init(void)
{
    g_active = 0;
    g_npc = -1;
    g_line = 0;
    g_reveal = 0;
    g_timer = 0;
    g_status[0] = '\0';
    g_status_timer = 0;
}

static void npc_status(const char *text)
{
    strncpy(g_status, text, sizeof(g_status) - 1);
    g_status[sizeof(g_status) - 1] = '\0';
    g_status_timer = 120;
}

int npc_find_near(int node, int x, int y)
{
    int i;
    int dx;
    int dy;
    for (i = 0; i < NPC_COUNT; i++) {
        if (NPCS[i].node != node) { continue; }
        dx = NPCS[i].x - x;
        dy = NPCS[i].y - y;
        if (dx < 0) { dx = -dx; }
        if (dy < 0) { dy = -dy; }
        if (dx <= 1 && dy <= 1) { return i; }
    }
    return -1;
}

const char *npc_name(int index)
{
    if (index < 0 || index >= NPC_COUNT) { return "STRANGER"; }
    return NPCS[index].name;
}

int npc_role(int index)
{
    if (index < 0 || index >= NPC_COUNT) { return NPC_ROLE_CITIZEN; }
    return NPCS[index].role;
}

const char *npc_role_name(int role)
{
    if (role < 0 || role > 3) { return "CITIZEN"; }
    return ROLE_NAMES[role];
}

int npc_quest_state(int quest)
{
    if (quest < 0 || quest >= NPC_QUEST_COUNT) { return 0; }
    if (game_state_flag_get(42 + quest * 2)) { return 2; }
    if (game_state_flag_get(40 + quest * 2)) { return 1; }
    return 0;
}

void npc_quest_accept(int quest)
{
    if (quest < 0 || quest >= NPC_QUEST_COUNT) { return; }
    game_state_flag_set(40 + quest * 2);
    audio_play_sfx(SFX_CONFIRM);
    npc_status("QUEST ACCEPTED");
}

int npc_quest_try_complete(int quest)
{
    if (quest < 0 || quest >= NPC_QUEST_COUNT) { return 0; }
    if (npc_quest_state(quest) != 1) { return 0; }
    if (merchant_inventory_count(QUESTS[quest].item) <= 0) {
        npc_status(QUESTS[quest].hint);
        audio_play_sfx(SFX_CANCEL);
        return 0;
    }
    merchant_inventory_consume(QUESTS[quest].item, 1);
    game_state_flag_set(42 + quest * 2);
    game_state_add_gold(QUESTS[quest].reward);
    audio_play_sfx(SFX_LEVELUP);
    npc_status("QUEST COMPLETE");
    return 1;
}

const char *npc_quest_name(int quest)
{
    if (quest < 0 || quest >= NPC_QUEST_COUNT) { return "NONE"; }
    return QUESTS[quest].name;
}

const char *npc_quest_hint(int quest)
{
    if (quest < 0 || quest >= NPC_QUEST_COUNT) { return "NONE"; }
    return QUESTS[quest].hint;
}

void npc_start(int index)
{
    if (index < 0 || index >= NPC_COUNT) { return; }
    g_npc = index;
    g_line = 0;
    g_reveal = 0;
    g_timer = 0;
    g_active = 1;
    g_status[0] = '\0';
    g_status_timer = 0;
}

int npc_conversation_active(void)
{
    return g_active;
}

void npc_update(void)
{
    const char *text;
    int len;
    int quest;

    if (!g_active) { return; }
    if (g_status_timer > 0) { g_status_timer--; }

    text = DIALOGS[NPCS[g_npc].dialog][g_line];
    len = (int)strlen(text);
    g_timer++;
    if ((g_timer % 2) == 0 && g_reveal < len) { g_reveal++; }

    if (input_pressed(PSP_CTRL_CROSS)) {
        if (g_reveal < len) {
            g_reveal = len;
        } else {
            g_line++;
            g_reveal = 0;
            audio_play_sfx(SFX_CURSOR);
            if (g_line >= NPC_DIALOG_LINES) {
                g_active = 0;
                audio_play_sfx(SFX_CANCEL);
            }
        }
    }
    quest = NPCS[g_npc].quest;
    if (quest >= 0) {
        if (input_pressed(PSP_CTRL_SQUARE) && npc_quest_state(quest) == 0) {
            npc_quest_accept(quest);
        }
        if (input_pressed(PSP_CTRL_TRIANGLE)) {
            npc_quest_try_complete(quest);
        }
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        g_active = 0;
        audio_play_sfx(SFX_CANCEL);
    }
}

/* Крупный подпрыгивающий золотой "!" с чёрной обводкой. */
static void draw_quest_marker(int sx, int sy, int accepted)
{
    int bounce = (int)((game_state_get()->frame / 10u) % 4u);
    int my = sy - 54 + bounce;
    unsigned int fill = accepted ? 0xFF3CB3E4u : 0xFFC9A227u;

    if (my < 26) { my = 26; }
    if (my > 226) { my = 226; }

    renderer_rect((float)(sx - 4), (float)(my - 1), 8.0f, 15.0f, 0xFF10121Au);
    renderer_rect((float)(sx - 2), (float)(my + 1), 4.0f, 7.0f, fill);
    renderer_rect((float)(sx - 2), (float)(my + 10), 4.0f, 3.0f, fill);
}

void npc_render_world(const TileMap *map, int node, int cam_x, int cam_y)
{
    int i;
    int sx;
    int sy;
    if (map == NULL) { return; }
    for (i = 0; i < NPC_COUNT; i++) {
        if (NPCS[i].node != node) { continue; }
        tilemap_world_to_screen(map, (float)NPCS[i].x, (float)NPCS[i].y,
                                0.0f, &sx, &sy);
        sx += cam_x;
        sy += cam_y;
        if (sx < -40 || sx > 520 || sy < -60 || sy > 320) { continue; }
        renderer_rect((float)(sx - 9), (float)(sy + 12), 18.0f, 4.0f,
                      0x60000000u);
        sprite_draw_character(NPCS[i].character, DIR_DOWN, 0,
                              (float)(sx - 16), (float)(sy - 34),
                              1.0f, 0, 0xFFD8D0C0u);
        if (NPCS[i].quest >= 0) {
            int st = npc_quest_state(NPCS[i].quest);
            if (st != 2) {
                draw_quest_marker(sx, sy, st == 1);
            }
        }
    }
}

void npc_render(void)
{
    char shown[NPC_LINE_LEN];
    char plate[48];
    const char *text;
    int len;
    int i;
    int quest;
    int state;

    if (!g_active) { return; }
    text = DIALOGS[NPCS[g_npc].dialog][g_line];
    len = (int)strlen(text);
    if (g_reveal > len) { g_reveal = len; }
    for (i = 0; i < g_reveal && i < NPC_LINE_LEN - 1; i++) {
        shown[i] = text[i];
    }
    shown[i] = '\0';

    renderer_rect(12.0f, 150.0f, 456.0f, 88.0f, 0xF010121Au);
    renderer_rect(12.0f, 150.0f, 456.0f, 1.0f, 0xFFC9A227u);
    renderer_rect(12.0f, 237.0f, 456.0f, 1.0f, 0xFFC9A227u);

    renderer_rect(20.0f, 158.0f, 56.0f, 72.0f, 0xFF181C24u);
    renderer_rect_outline(20.0f, 158.0f, 56.0f, 72.0f, 1.0f, 0xFFC9A227u);
    sprite_draw_character(NPCS[g_npc].character, DIR_DOWN, 0,
                          32.0f, 168.0f, 1.0f, 0, 0xFFFFFFFFu);

    snprintf(plate, sizeof(plate), "%s  /  %s", NPCS[g_npc].name,
             npc_role_name(NPCS[g_npc].role));
    renderer_text(86, 158, 1, 0xFFC9A227u, plate);
    renderer_text_wrapped(86, 174, 372, 1, 0xFFE8E4D8u, shown, 3);

    quest = NPCS[g_npc].quest;
    if (quest >= 0) {
        state = npc_quest_state(quest);
        if (state == 0) {
            renderer_text(86, 218, 1, 0xFFC9A227u, "SQUARE: ACCEPT QUEST");
        } else if (state == 1) {
            renderer_text(86, 218, 1, 0xFF3CB3E4u, QUESTS[quest].hint);
            renderer_text_right(460, 218, 1, 0xFFC9A227u, "TRI: DELIVER");
        } else {
            renderer_text(86, 218, 1, 0xFF3CA85Au, "QUEST COMPLETE");
        }
    } else {
        renderer_text(86, 218, 1, 0xFF5A6068u, "CROSS: NEXT   CIRCLE: LEAVE");
    }

    if (g_status_timer > 0 && g_status[0] != '\0') {
        renderer_rect(140.0f, 128.0f, 200.0f, 18.0f, 0xE010121Au);
        renderer_text_center(133, 1, 0xFFC9A227u, g_status);
    }
}
