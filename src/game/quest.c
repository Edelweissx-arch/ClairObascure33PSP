/* ============================================================================
 * quest.c — цели, ворота прогресса, трекер.
 * ==========================================================================*/

#include <stddef.h>
#include "quest.h"
#include "game_state.h"
#include "../graphics/renderer.h"
#include "../audio/audio_manager.h"

typedef struct {
    const char *title;
    const char *hint;
} QuestDef;

static const QuestDef MQ[MQ_COUNT] = {
    { "THE LAST COLOUR",   "LUMIERE: SPEAK WITH SOPHIE" },
    { "BOARD AT DAWN",     "THE HARBOUR: SPEAK WITH GUSTAVE" },
    { "INTO THE PAINT",    "TRAVEL TO SPRING MEADOWS" },
    { "THE FIRST JOURNAL", "FLYING WATERS: OPEN THE CHEST" },
    { "WORDS OF THE ELDER","GESTRAL VILLAGE: SPEAK WITH BRAC" },
    { "THE STONE WAVE",    "STONE WAVE CLIFFS: DEFEAT THE SENTINEL" },
    { "WAKE THE SWIMMER",  "ESQUIE NEST: SPEAK WITH ESQUIE" },
    { "THE OLD FIELD",     "FORGOTTEN BATTLEFIELD: DEFEAT THE DUELLIST" },
    { "WHAT GREY TAKES",   "TRAVEL TO OLD LUMIERE" },
    { "THE LONG CANVAS",   "ACT II: REACH THE PAINTED FOREST" },
    { "SALT AND ASH",      "ACT II: REACH ASHFALL RIDGE" },
    { "THE DROWNED CHOIR", "ACT II: REACH THE DROWNED CHAPEL" },
    { "WHITE SHORE",       "ACT II: REACH THE WHITE SHORE" },
    { "THE CANVAS GATE",   "ACT II: REACH THE CANVAS GATE" },
    { "THE MONOLITH",      "ACT II: REACH THE MONOLITH" },
    { "END THE COUNT",     "MONOLITH: DEFEAT THE PAINTRESS" }
};

void quest_reset(void)
{
    int i;
    for (i = 0; i < MQ_COUNT; i++) { game_state_flag_set_off(i); }
}

int quest_milestone(int i)
{
    if (i < 0 || i >= MQ_COUNT) { return 0; }
    return game_state_flag_get(i);
}

void quest_set(int i)
{
    if (i < 0 || i >= MQ_COUNT) { return; }
    if (game_state_flag_get(i)) { return; }
    game_state_flag_set(i);
    audio_play_sfx(SFX_LEVELUP);
}

int quest_stage(void)
{
    int i;
    for (i = 0; i < MQ_COUNT; i++) {
        if (!game_state_flag_get(i)) { return i; }
    }
    return MQ_COUNT;
}

int quest_done(void) { return quest_stage() >= MQ_COUNT; }

const char *quest_title(void)
{
    int s = quest_stage();
    if (s >= MQ_COUNT) { return "EXPEDITION COMPLETE"; }
    return MQ[s].title;
}

const char *quest_hint(void)
{
    int s = quest_stage();
    if (s >= MQ_COUNT) { return "THE COUNT HAS STOPPED"; }
    return MQ[s].hint;
}

int quest_required(int node)
{
    if (node <= 0) { return 0; }
    if (node == 1) { return 0; }
    if (node == 2) { return 1; }
    if (node == 3) { return 2; }
    if (node == 4) { return 2; }
    if (node == 5) { return 3; }
    if (node == 6) { return 4; }
    if (node == 7) { return 5; }
    if (node == 8) { return 6; }
    if (node >= 9 && node <= 20) { return 7; }
    if (node == 21) { return 7; }
    if (node >= 22 && node <= 27) { return 8; }
    if (node >= 28 && node <= 31) { return 9; }
    if (node >= 32 && node <= 35) { return 10; }
    if (node >= 36 && node <= 38) { return 11; }
    if (node == 39) { return 12; }
    if (node == 40) { return 13; }
    return 14;
}

int quest_node_open(int node)
{
    return quest_milestone(quest_required(node));
}

void quest_on_talk(int node, int npc_index)
{
    if (node == 0 && npc_index == 0) { quest_set(0); }
    if (node == 1 && npc_index == 1) { quest_set(1); }
    if (node == 5 && npc_index == 6) { quest_set(4); }
    if (node == 7 && npc_index == 9) { quest_set(6); }
}

void quest_on_chest(int node)
{
    if (node == 3) { quest_set(3); }
}

void quest_on_boss(int node, int enemy_id)
{
    (void)enemy_id;
    if (node == 6) { quest_set(5); }
    if (node == 8) { quest_set(7); }
    if (node == 41) { quest_set(15); }
}

void quest_on_visit(int node)
{
    if (node == 2) { quest_set(2); }
    if (node == 21) { quest_set(8); }
    if (node == 22) { quest_set(9); }
    if (node == 28) { quest_set(10); }
    if (node == 32) { quest_set(11); }
    if (node == 36) { quest_set(12); }
    if (node == 39) { quest_set(13); }
    if (node == 41) { quest_set(14); }
}

void quest_render_tracker(void)
{
    int s = quest_stage();
    int i;
    int x;

    renderer_rect(0.0f, 20.0f, 480.0f, 14.0f, 0xC0080A10u);
    renderer_text(6, 23, 1, 0xFFC9A227u, quest_title());
    renderer_text_right(474, 23, 1, 0xFF8C97A3u, quest_hint());

    for (i = 0; i < MQ_COUNT; i++) {
        x = 6 + i * 8;
        renderer_rect((float)x, 32.0f, 6.0f, 2.0f,
                      (i < s) ? 0xFF3CA85Au :
                      ((i == s) ? 0xFFC9A227u : 0xFF2A2E38u));
    }
}
