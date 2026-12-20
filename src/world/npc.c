/* ============================================================================
 * npc.c — NPC и разговоры.
 *
 * ИСПРАВЛЕНО:
 *   - Софи (индекс 0) исчезает из мира после гоммажа (hommage_seen).
 *   - Сюжетная катсцена больше не открывает текстовый диалог поверх себя.
 *   - Пьерро (жестраль) убран из Люмьера в деревню жестралов.
 *   - Добавлены жители города и гавани с собственными репликами.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "npc.h"
#include "merchant.h"
#include "../game/game_state.h"
#include "../game/quest.h"
#include "../game/story.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"

static const NpcDef NPCS[NPC_COUNT] = {
    {  0,  9,  9, "SOPHIE",         0,  0, -1, CHAR_SCIEL },
    {  1, 10,  9, "GUSTAVE",        2,  1, -1, CHAR_GUSTAVE },
    {  0, 13, 10, "MARGOT",         0,  2, -1, CHAR_LUNE },
    {  1, 13, 11, "DOCKMASTER",     2,  3, -1, CHAR_VERSO },
    {  2,  7,  6, "ELISE",          0,  4, -1, CHAR_LUNE },
    {  2, 12,  9, "TOULON",         2,  5, -1, CHAR_GUSTAVE },
    {  5,  8,  8, "MASTER BRAC",    1,  6,  1, CHAR_MONOCO },
    {  5, 12, 10, "LITTLE TAC",     1,  7,  2, CHAR_MONOCO },
    {  4, 10, 12, "SISTER VAIL",    0,  8, -1, CHAR_SCIEL },
    {  7,  9, 10, "ESQUIE",         3,  9, -1, CHAR_GUSTAVE },
    {  3, 11,  8, "ARCHIVIST REN",  0, 10, -1, CHAR_LUNE },
    {  6, 12, 11, "CLIFF WARDEN",   2, 11, -1, CHAR_VERSO },
    {  8, 11, 11, "SERGEANT DUC",   2, 12, -1, CHAR_GUSTAVE },
    {  5, 16, 12, "GRANDIS OHM",    3, 13, -1, CHAR_GUSTAVE },
    {  5,  6, 12, "PIERROT",        1, 14,  0, CHAR_MONOCO },
    { 21, 10,  9, "WIDOW MAREN",    0, 15, -1, CHAR_SCIEL },
    {  9,  9,  9, "FERRYMAN",       0,  3, -1, CHAR_VERSO },
    { 10, 10, 10, "GROVE KEEPER",   0,  4, -1, CHAR_LUNE },
    { 11,  9, 11, "WEEPING MONK",   0,  8, -1, CHAR_SCIEL },
    { 12, 11,  9, "CAVE DELVER",    2, 11, -1, CHAR_GUSTAVE },
    { 13, 10,  8, "REEF DIVER",     0, 10, -1, CHAR_LUNE },
    { 14, 12, 10, "ASH PILGRIM",    0,  8, -1, CHAR_SCIEL },
    { 15,  9, 10, "LANTERN GIRL",   0,  2, -1, CHAR_MAELLE },
    { 16, 11, 11, "HOLLOW SCRIBE",  0, 10, -1, CHAR_LUNE },
    { 17, 10, 10, "DROWNED CANTOR", 0,  8, -1, CHAR_SCIEL },
    { 18, 12,  9, "CROSSING GUARD", 2, 11, -1, CHAR_VERSO },
    { 19,  9,  9, "WHITE HERMIT",   0, 13, -1, CHAR_GUSTAVE },
    { 20, 11, 10, "GATE USHER",     0, 15, -1, CHAR_LUNE },
    { 22, 10, 10, "PAINTED SCOUT",  2, 12, -1, CHAR_VERSO },
    { 41,  9, 10, "LAST WATCHER",   2, 15, -1, CHAR_VERSO },
    {  0,  7, 10, "COLETTE",        0, 16, -1, CHAR_LUNE },
    {  0, 11,  7, "BRUN",           0, 17, -1, CHAR_GUSTAVE },
    {  0,  9, 12, "ODETTE",         0, 18, -1, CHAR_SCIEL },
    {  0, 12, 12, "FATHER ILLIC",   0, 19, -1, CHAR_VERSO },
    {  0,  6, 10, "NANON",          0, 20, -1, CHAR_SCIEL },
    {  0, 10,  6, "RECORDER VESS",  2, 21, -1, CHAR_LUNE },
    {  1,  8, 10, "ROPEMAN DED",    0, 17, -1, CHAR_GUSTAVE },
    {  1, 12,  8, "WIDOW ASHE",     0, 18, -1, CHAR_SCIEL },
    {  1,  9, 12, "BOY TIMO",       0, 20, -1, CHAR_MAELLE },
    {  1, 13,  9, "CUSTOMS CLERK",  2, 21, -1, CHAR_VERSO }
};

static const char *DIALOGS[NPC_DIALOG_COUNT][NPC_DIALOG_LINES] = {
    { "You came. I was afraid you would sleep through it.",
      "Thirty-three. I always thought it sounded young.",
      "Take my brush. Go and be inconvenient.",
      "Make her stop counting." },
    { "Sixty-seven crews sailed. We are the sixty-eighth.",
      "The canvas is stable. It will hold our weight.",
      "Stay close, little flame. And keep the brush.",
      "We leave at dawn. Do not be late." },
    { "THE NUMBER FELL AGAIN THIS MORNING.",
      "MY SISTER WAS THIRTY-THREE. NOW SHE IS PAINT.",
      "GO WEST. THE MEADOWS REMEMBER YOU.",
      "TRY NOT TO BE BRAVE. BE USEFUL." },
    { "THE HARBOUR TAKES MORE THAN IT GIVES.",
      "ONE SHIP LEFT. THE REST ARE NAMES ON A HULL.",
      "CROSS TO THE MEADOWS WHEN YOU ARE READY.",
      "DO NOT LOOK BACK AT THE GREY." },
    { "THE MEADOWS ARE QUIET. TOO QUIET.",
      "NEVRONS WALK HERE NOW. THEY DO NOT SLEEP.",
      "THE WATER TO THE EAST HOLDS A JOURNAL.",
      "BRING IT BACK. WORDS MATTER." },
    { "I MARCHED WITH THE THIRTY-FOURTH. I CAME BACK ALONE.",
      "SIXTY-SEVEN CREWS SAILED BEFORE YOURS.",
      "THEIR JOURNALS ARE STILL OUT THERE.",
      "WE OWE THE DEAD THEIR WORDS." },
    { "BRAC KEEPS THE VILLAGE. BRAC KEEPS THE BEAT.",
      "THE DRUMS NEED WORDS FROM THE OLD MARCHES.",
      "AN EXPEDITION JOURNAL. THAT IS THE PRICE.",
      "THE CLIFFS OPEN WHEN BRAC SAYS SO." },
    { "TAC IS SMALL! TAC IS FAST! TAC WANTS SHINY!",
      "A CHROMA CATALYST! BRIGHTER THAN TAC!",
      "BRING ONE AND TAC WILL DANCE.",
      "TAC DANCES VERY BADLY." },
    { "WE PRAY IN COLOUR HERE.",
      "OCHRE FOR MERCY. INDIGO FOR SLEEP.",
      "VERMILION FOR ANGER.",
      "THE PAINTRESS USES ALL THREE." },
    { "I AM... SLOW. YOU ARE... QUICK.",
      "I SWIM. THEN I FLY. THEN I CLIMB.",
      "THE FIELD BEYOND IS FULL OF OLD FLAGS.",
      "WALK SOFTLY. THE CANVAS IS THIN." },
    { "PAPER OUTLASTS PAINT. BARELY.",
      "THE FIRST JOURNAL IS FROM THE THIRTY-NINTH.",
      "READ IT AND YOU WILL KNOW THE ROAD.",
      "THE VILLAGE LIES SOUTH." },
    { "THE STONE WAVE DOES NOT BREAK.",
      "A SENTINEL KEEPS IT. IT DOES NOT TIRE.",
      "PARRY IT. DO NOT TRADE BLOWS.",
      "THEN THE NEST IS OPEN." },
    { "THIS FIELD HOLDS SIXTY-SEVEN FLAGS.",
      "ONE FOR EVERY CREW BEFORE YOURS.",
      "THE DUELLIST STILL WALKS THE LINE.",
      "END HIM AND THE ROAD GOES ON." },
    { "I AM... SLOW. YOU ARE... QUICK.",
      "THE DIFFERENCE... IS ONLY PAINT.",
      "WALK SOFTLY HERE.",
      "GOODBYE... SMALL... FIRE." },
    { "HA! A LIVING ONE! WITH LEGS!",
      "PIERROT PLAYS FOR COINS. PIERROT HAS NONE.",
      "BRING A MUSIC RECORD AND I PLAY LOUD.",
      "LOUD ENOUGH FOR THE MONOLITH." },
    { "THE COUNT STARTED AT ONE HUNDRED.",
      "SIXTY-SEVEN PASSED THIS STONE.",
      "DO NOT COUNT YEARS. COUNT STEPS.",
      "MAKE HER STOP." },
    { "THE SQUARE IS QUIET TODAY. TOO QUIET.",
      "MY DAUGHTER TURNED THIRTY-THREE IN SPRING.",
      "SHE KEEPS JOKING ABOUT IT. I DO NOT.",
      "WHEN THE LIGHT COMES, HOLD SOMEONE'S HAND." },
    { "I BAKE BREAD. THE COUNT TAKES BAKERS TOO.",
      "SIXTY-SEVEN SHIPS LEFT. NOT ONE RETURNED.",
      "IF YOU GO, EAT FIRST. THE PAINT IS COLD.",
      "BRING BACK A STORY. ANY STORY." },
    { "THEY SAY THE CANVAS KEEPS WHAT IT TAKES.",
      "I LEAVE A CUP OUT FOR MY BROTHER.",
      "IF YOU MEET HIM IN THERE, TELL HIM I WAIT.",
      "TELL HIM THE SOUP IS STILL WARM." },
    { "WE PRAY TO NO ONE NOW. THE NUMBER IS OUR GOD.",
      "IT FALLS EACH YEAR AND WE CALL IT MERCY.",
      "GO AND BE THE FIRST BAD NEWS SHE EVER GETS.",
      "THAT IS A HOLY KIND OF SPITE." },
    { "CHILDREN DRAW ON THE WALLS AGAIN.",
      "THEY PAINT SHIPS. SILLY, LOVELY SHIPS.",
      "MAYBE ONE OF THEM WILL BE TRUE.",
      "MAYBE YOURS." },
    { "I WRITE THE NAMES OF EVERY CREW.",
      "SIXTY-SEVEN PAGES OF NAMES. YOURS IS NEXT.",
      "DO NOT MAKE ME CLOSE YOUR PAGE EARLY.",
      "COME BACK AND I WILL LEAVE IT OPEN." }
};

static const NpcQuest QUESTS[NPC_QUEST_COUNT] = {
    { "THE LOST RECORD",     9, 120, "BRING A MUSIC RECORD" },
    { "WORDS OF THE FALLEN", 8, 160, "BRING AN EXPEDITION JOURNAL" },
    { "A BRIGHTER PIGMENT",  6, 220, "BRING A CHROMA CATALYST" }
};

static const char *ROLE_NAMES[4] = {
    "CITIZEN", "GESTRAL", "EXPEDITIONER", "GRANDIS"
};

static int g_active = 0, g_npc = -1, g_line = 0, g_reveal = 0, g_timer = 0;
static char g_status[64];
static int g_status_timer = 0;

static int npc_is_gone(int index)
{
    if (index == 0) { return game_state_get()->hommage_seen; }
    return 0;
}

void npc_system_init(void)
{
    g_active = 0; g_npc = -1; g_line = 0; g_reveal = 0; g_timer = 0;
    g_status[0] = '\0'; g_status_timer = 0;
}

static void npc_status(const char *t)
{
    strncpy(g_status, t, sizeof(g_status) - 1);
    g_status[sizeof(g_status) - 1] = '\0';
    g_status_timer = 120;
}

int npc_find_near(int node, int x, int y)
{
    int i, dx, dy;
    for (i = 0; i < NPC_COUNT; i++) {
        if (NPCS[i].node != node) { continue; }
        if (npc_is_gone(i)) { continue; }
        dx = NPCS[i].x - x; dy = NPCS[i].y - y;
        if (dx < 0) { dx = -dx; }
        if (dy < 0) { dy = -dy; }
        if (dx <= 1 && dy <= 1) { return i; }
    }
    return -1;
}

const char *npc_name(int i)
{
    if (i < 0 || i >= NPC_COUNT) { return "STRANGER"; }
    return NPCS[i].name;
}

int npc_role(int i)
{
    if (i < 0 || i >= NPC_COUNT) { return NPC_ROLE_CITIZEN; }
    return NPCS[i].role;
}

const char *npc_role_name(int r)
{
    if (r < 0 || r > 3) { return "CITIZEN"; }
    return ROLE_NAMES[r];
}

int npc_quest_state(int q)
{
    if (q < 0 || q >= NPC_QUEST_COUNT) { return 0; }
    if (game_state_flag_get(42 + q * 2)) { return 2; }
    if (game_state_flag_get(40 + q * 2)) { return 1; }
    return 0;
}

void npc_quest_accept(int q)
{
    if (q < 0 || q >= NPC_QUEST_COUNT) { return; }
    game_state_flag_set(40 + q * 2);
    audio_play_sfx(SFX_CONFIRM);
    npc_status("QUEST ACCEPTED");
}

int npc_quest_try_complete(int q)
{
    if (q < 0 || q >= NPC_QUEST_COUNT) { return 0; }
    if (npc_quest_state(q) != 1) { return 0; }
    if (merchant_inventory_count(QUESTS[q].item) <= 0) {
        npc_status(QUESTS[q].hint);
        audio_play_sfx(SFX_CANCEL);
        return 0;
    }
    merchant_inventory_consume(QUESTS[q].item, 1);
    game_state_flag_set(42 + q * 2);
    game_state_add_gold(QUESTS[q].reward);
    audio_play_sfx(SFX_LEVELUP);
    npc_status("QUEST COMPLETE");
    return 1;
}

const char *npc_quest_name(int q)
{
    if (q < 0 || q >= NPC_QUEST_COUNT) { return "NONE"; }
    return QUESTS[q].name;
}

const char *npc_quest_hint(int q)
{
    if (q < 0 || q >= NPC_QUEST_COUNT) { return "NONE"; }
    return QUESTS[q].hint;
}

void npc_start(int index)
{
    int scene = -1;

    if (index < 0 || index >= NPC_COUNT) { return; }
    if (npc_is_gone(index)) { return; }

    quest_on_talk(NPCS[index].node, index);

    if (index == 0 && !game_state_get()->hommage_seen) { scene = STORY_SOPHIE; }
    if (index == 1 && quest_milestone(0) && !quest_milestone(1)) {
        scene = STORY_DEPART;
    }
    if (scene >= 0) {
        /* Катсцена вместо разговора: диалог поверх не открывается. */
        story_start(scene);
        return;
    }

    g_npc = index; g_line = 0; g_reveal = 0; g_timer = 0; g_active = 1;
    g_status[0] = '\0'; g_status_timer = 0;
    audio_play_sfx(SFX_CONFIRM);
}

int npc_conversation_active(void) { return g_active; }

void npc_update(void)
{
    const char *text;
    int len, quest;

    if (!g_active) { return; }
    if (g_status_timer > 0) { g_status_timer--; }

    text = DIALOGS[NPCS[g_npc].dialog][g_line];
    len = (int)strlen(text);
    g_timer++;
    if ((g_timer % 2) == 0 && g_reveal < len) { g_reveal++; }

    if (input_pressed(PSP_CTRL_CROSS)) {
        if (g_reveal < len) { g_reveal = len; }
        else {
            g_line++; g_reveal = 0;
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
        if (input_pressed(PSP_CTRL_TRIANGLE)) { npc_quest_try_complete(quest); }
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        g_active = 0;
        audio_play_sfx(SFX_CANCEL);
    }
}

static void draw_quest_marker(int sx, int sy, int accepted)
{
    int bounce = (int)((game_state_get()->frame / 10u) % 4u);
    int my = sy - 54 + bounce;
    unsigned int fill = accepted ? 0xFF3CB3E4u : 0xFFC9A227u;
    if (my < 40) { my = 40; }
    if (my > 226) { my = 226; }
    renderer_rect((float)(sx - 4), (float)(my - 1), 8.0f, 15.0f, 0xFF10121Au);
    renderer_rect((float)(sx - 2), (float)(my + 1), 4.0f, 7.0f, fill);
    renderer_rect((float)(sx - 2), (float)(my + 10), 4.0f, 3.0f, fill);
}

void npc_render_world(const TileMap *map, int node, int cam_x, int cam_y)
{
    int i, sx, sy, st;
    if (map == NULL) { return; }
    for (i = 0; i < NPC_COUNT; i++) {
        if (NPCS[i].node != node) { continue; }
        if (npc_is_gone(i)) { continue; }
        tilemap_world_to_screen(map, (float)NPCS[i].x, (float)NPCS[i].y,
                                0.0f, &sx, &sy);
        sx += cam_x; sy += cam_y;
        if (sx < -40 || sx > 520 || sy < -60 || sy > 320) { continue; }
        renderer_rect((float)(sx - 9), (float)(sy + 2), 18.0f, 3.0f, 0x60000000u);
        sprite_draw_character(NPCS[i].character, DIR_DOWN, 0,
                              (float)(sx - 16), (float)(sy - 34),
                              1.0f, 0, 0xFFD8D0C0u);
        if (NPCS[i].quest >= 0) {
            st = npc_quest_state(NPCS[i].quest);
            if (st != 2) { draw_quest_marker(sx, sy, st == 1); }
        }
    }
}

void npc_render(void)
{
    char shown[NPC_LINE_LEN];
    char plate[48];
    const char *text;
    int len, i, quest, state;

    if (!g_active) { return; }
    text = DIALOGS[NPCS[g_npc].dialog][g_line];
    len = (int)strlen(text);
    if (g_reveal > len) { g_reveal = len; }
    for (i = 0; i < g_reveal && i < NPC_LINE_LEN - 1; i++) { shown[i] = text[i]; }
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
