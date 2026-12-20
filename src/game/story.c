/* ============================================================================
 * story.c — проигрыватель катсцен и прогресс сюжета.
 *
 * ЧТО ДЕЛАЕТ:
 *   Пошаговый сценарий: реплика с эффектом печати, пауза, затемнение.
 *   CROSS — допечатать / следующая реплика, CIRCLE — пропустить сцену.
 *   Прогресс пишется в GameState, поэтому переживает save/load.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/game/. Вызывается из world_map.c.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stddef.h>
#include <string.h>
#include "story.h"
#include "game_state.h"
#include "../graphics/renderer.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../world/world_map.h"

#define SS_END       0
#define SS_TEXT      1
#define SS_WAIT      2
#define SS_FADE_OUT  3
#define SS_FADE_IN   4

typedef struct {
    int         kind;
    int         dur;
    const char *speaker;
    const char *text;
} StoryStep;

static const StoryStep PROLOGUE[] = {
    { SS_FADE_OUT, 40, "", "" },
    { SS_TEXT, 0, "", "LUMIERE. THE LAST CITY THAT STILL REMEMBERS COLOUR." },
    { SS_TEXT, 0, "", "EVERY YEAR THE PAINTRESS WAKES AND PAINTS ONE NUMBER." },
    { SS_TEXT, 0, "", "EVERYONE OF THAT AGE IS ERASED BEFORE SUNSET." },
    { SS_WAIT, 40, "", "" },
    { SS_TEXT, 0, "", "THIS YEAR THE NUMBER IS THIRTY-THREE." },
    { SS_TEXT, 0, "MAELLE", "Thirty-two expeditions left. None came back." },
    { SS_TEXT, 0, "GUSTAVE", "Then we will be the ones who do, little flame." },
    { SS_TEXT, 0, "MAELLE", "You always say that before something breaks." },
    { SS_TEXT, 0, "GUSTAVE", "And you always follow me anyway." },
    { SS_WAIT, 30, "", "" },
    { SS_TEXT, 0, "", "THE THIRTY-THIRD EXPEDITION BOARDS AT DAWN." },
    { SS_TEXT, 0, "LUNE", "Chroma is stable. The canvas will hold our weight." },
    { SS_TEXT, 0, "GUSTAVE", "Then let's go and end this. For those we lost." },
    { SS_FADE_IN, 40, "", "" },
    { SS_TEXT, 0, "", "ACT I - INTO THE PAINT" },
    { SS_END, 0, "", "" }
};

static const StoryStep GUSTAVE[] = {
    { SS_FADE_OUT, 40, "", "" },
    { SS_TEXT, 0, "", "OLD LUMIERE. THE ROAD ENDS WHERE THE PAINT BEGINS." },
    { SS_TEXT, 0, "GUSTAVE", "Stay behind me. Whatever comes, stay behind me." },
    { SS_TEXT, 0, "MAELLE", "I am not a child any more, Gustave." },
    { SS_TEXT, 0, "GUSTAVE", "I know. That is what frightens me." },
    { SS_WAIT, 30, "", "" },
    { SS_TEXT, 0, "", "A SHAPE MOVES INSIDE THE CANVAS. IT DOES NOT WALK." },
    { SS_TEXT, 0, "", "IT PAINTS." },
    { SS_TEXT, 0, "GUSTAVE", "MAELLE - RUN!" },
    { SS_WAIT, 24, "", "" },
    { SS_TEXT, 0, "", "THE BRUSH PASSES ONCE. THERE IS NO WOUND." },
    { SS_TEXT, 0, "", "THERE IS SIMPLY LESS OF HIM THAN THERE WAS." },
    { SS_TEXT, 0, "MAELLE", "Gustave? GUSTAVE!" },
    { SS_TEXT, 0, "GUSTAVE", "Finish it. Do not carry me back. Carry it forward." },
    { SS_WAIT, 50, "", "" },
    { SS_TEXT, 0, "", "AND THEN THE COLOUR WHERE HE STOOD IS ONLY GREY." },
    { SS_TEXT, 0, "LUNE", "Maelle. We have to move. Now." },
    { SS_TEXT, 0, "", "A STRANGER STEPS OUT OF THE GREY AND OFFERS A HAND." },
    { SS_TEXT, 0, "VERSO", "You cannot do this alone. Let me carry the blade." },
    { SS_FADE_IN, 50, "", "" },
    { SS_TEXT, 0, "", "ACT I COMPLETE - VERSO JOINS THE EXPEDITION" },
    { SS_END, 0, "", "" }
};

static const StoryStep *g_script = NULL;
static int g_len = 0;
static int g_idx = 0;
static int g_active = 0;
static int g_scene = -1;
static int g_reveal = 0;
static int g_tick = 0;
static int g_timer = 0;
static float g_fade = 0.0f;
static int g_ready = 0;

void story_system_init(void)
{
    if (g_ready) { return; }
    g_script = NULL;
    g_len = 0;
    g_idx = 0;
    g_active = 0;
    g_scene = -1;
    g_reveal = 0;
    g_tick = 0;
    g_timer = 0;
    g_fade = 0.0f;
    g_ready = 1;
}

int story_act(void)
{
    GameState *gs = game_state_get();
    return (gs->chapter >= 2) ? 2 : 1;
}

const char *story_act_name(void)
{
    return (story_act() >= 2) ? "ACT II" : "ACT I";
}

int story_gustave_alive(void)
{
    return (story_act() < 2) ? 1 : 0;
}

int story_party_slot(int slot)
{
    if (story_act() >= 2) {
        if (slot == 0) { return CHAR_MAELLE; }
        if (slot == 1) { return CHAR_VERSO; }
        return CHAR_LUNE;
    }
    if (slot == 0) { return CHAR_MAELLE; }
    if (slot == 1) { return CHAR_GUSTAVE; }
    return CHAR_LUNE;
}

static int script_len(const StoryStep *s)
{
    int n = 0;
    while (s[n].kind != SS_END && n < 128) { n++; }
    return n + 1;
}

void story_start(int scene)
{
    story_system_init();
    g_scene = scene;
    if (scene == STORY_PROLOGUE) {
        g_script = PROLOGUE;
        audio_play_music(MUSIC_LUMIERE);
    } else if (scene == STORY_GUSTAVE) {
        g_script = GUSTAVE;
        audio_play_music(MUSIC_BOSS);
    } else {
        return;
    }
    g_len = script_len(g_script);
    g_idx = 0;
    g_reveal = 0;
    g_tick = 0;
    g_timer = 0;
    g_fade = 0.0f;
    g_active = 1;
}

int story_active(void)
{
    return g_active;
}

static void story_finish(void)
{
    GameState *gs = game_state_get();

    if (g_scene == STORY_PROLOGUE) {
        gs->hommage_seen = 1;
        if (gs->chapter < 1) { gs->chapter = 1; }
        world_map_message("ACT I - INTO THE PAINT");
    } else if (g_scene == STORY_GUSTAVE) {
        gs->chapter = 2;
        world_map_message("VERSO JOINS THE EXPEDITION");
    }
    g_active = 0;
    g_script = NULL;
    g_scene = -1;
    g_fade = 0.0f;
    audio_play_music(MUSIC_MEADOWS);
    audio_play_sfx(SFX_CONFIRM);
}

void story_on_world_enter(int node)
{
    GameState *gs;
    story_system_init();
    if (g_active) { return; }
    gs = game_state_get();

    if (!gs->hommage_seen) {
        story_start(STORY_PROLOGUE);
        return;
    }
    if (gs->chapter < 2 && node == STORY_NODE_ACT1_GATE) {
        story_start(STORY_GUSTAVE);
        return;
    }
}

void story_update(void)
{
    const StoryStep *s;
    int len;

    if (!g_active || g_script == NULL) { return; }
    if (g_idx >= g_len) { story_finish(); return; }

    s = &g_script[g_idx];

    if (input_pressed(PSP_CTRL_CIRCLE)) {
        story_finish();
        return;
    }

    switch (s->kind) {
        case SS_TEXT:
            len = (int)strlen(s->text);
            if (input_pressed(PSP_CTRL_CROSS)) {
                if (g_reveal < len) {
                    g_reveal = len;
                } else {
                    g_idx++;
                    g_reveal = 0;
                    g_tick = 0;
                    audio_play_sfx(SFX_CURSOR);
                }
                break;
            }
            g_tick++;
            if ((g_tick & 1) == 0 && g_reveal < len) { g_reveal++; }
            break;

        case SS_WAIT:
            g_timer++;
            if (g_timer >= s->dur) {
                g_timer = 0;
                g_idx++;
            }
            break;

        case SS_FADE_OUT:
            g_fade += 1.0f / (float)(s->dur > 0 ? s->dur : 1);
            if (g_fade >= 1.0f) { g_fade = 1.0f; g_idx++; }
            break;

        case SS_FADE_IN:
            g_fade -= 1.0f / (float)(s->dur > 0 ? s->dur : 1);
            if (g_fade <= 0.0f) { g_fade = 0.0f; g_idx++; }
            break;

        default:
            story_finish();
            break;
    }
}

void story_render(void)
{
    const StoryStep *s;
    char shown[192];
    int len;
    int i;
    int n;

    if (!g_active || g_script == NULL) { return; }
    if (g_idx >= g_len) { return; }
    s = &g_script[g_idx];

    if (g_fade > 0.0f) { renderer_fade(g_fade); }

    renderer_rect(0.0f, 0.0f, 480.0f, 26.0f, 0xE006070Au);
    renderer_rect(0.0f, 168.0f, 480.0f, 104.0f, 0xE006070Au);
    renderer_rect(0.0f, 26.0f, 480.0f, 1.0f, 0xFFC9A227u);
    renderer_rect(0.0f, 168.0f, 480.0f, 1.0f, 0xFFC9A227u);

    renderer_text(8, 9, 1, 0xFFC9A227u,
                  (g_scene == STORY_PROLOGUE) ? "PROLOGUE" : "ACT I - FINALE");
    renderer_text_right(472, 9, 1, 0xFF5A6068u, "CIRCLE: SKIP");

    if (s->kind != SS_TEXT) { return; }

    len = (int)strlen(s->text);
    if (g_reveal > len) { g_reveal = len; }
    n = 0;
    for (i = 0; i < g_reveal && n < (int)sizeof(shown) - 1; i++) {
        shown[n++] = s->text[i];
    }
    shown[n] = '\0';

    if (s->speaker[0] != '\0') {
        renderer_rect(14.0f, 178.0f, 108.0f, 14.0f, 0xFF1B2A4Au);
        renderer_rect_outline(14.0f, 178.0f, 108.0f, 14.0f, 1.0f, 0xFFC9A227u);
        renderer_text(20, 181, 1, 0xFFE4C24Au, s->speaker);
        renderer_text_wrapped(20, 200, 440, 1, 0xFFE8E4D8u, shown, 3);
    } else {
        renderer_text_wrapped(20, 186, 440, 1, 0xFFCFC7B6u, shown, 4);
    }

    if (g_reveal >= len) {
        renderer_text_right(472, 254, 1, 0xFF8C97A3u, "CROSS: CONTINUE");
    }
}
