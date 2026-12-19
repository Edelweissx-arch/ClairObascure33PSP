/* ============================================================================
 * dialog.c — диалоговый движок: скрипты, печатная машинка, портреты.
 *
 * ЧТО ДЕЛАЕТ:
 *   Регистрирует сцену GS_DIALOG. Показывает строки скрипта с именем
 *   спикера, чиби-портретом и посимвольным появлением текста.
 *   По окончании возвращает игру в исходную сцену.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/ui/. Скрипты: 0 пролог, 1 оммаж А, 2 оммаж Б.
 *   Все тексты — оригинальные, на английском.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "dialog.h"
#include "../game/game_state.h"
#include "../game/scene_manager.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"

static const DialogScript SCRIPTS[DIALOG_SCRIPT_COUNT] = {
    { "PROLOGUE - THE GOMMAGE",
      {
        { -1, -1, "ONCE, THE PAINTRESS COUNTED TO ONE HUNDRED." },
        { -1, -1, "EVERY YEAR SHE PAINTS A SMALLER NUMBER ON THE MONOLITH." },
        { -1, -1, "ALL WHO ARE THAT OLD, AND OLDER, TURN INTO PAINT." },
        { 0, CHAR_GUSTAVE, "SHE WROTE THIRTY-THREE TODAY. SOPHIE WAS THIRTY-THREE." },
        { 1, CHAR_MAELLE, "THEN WE MUST MAKE HER STOP. I AM SIXTEEN. I HAVE TIME." },
        { 0, CHAR_GUSTAVE, "YOU HAVE SEVENTEEN YEARS LESS THAN I DO. KEEP THEM." },
        { 2, CHAR_LUNE, "THE EXPEDITION SAILS AT DAWN. BRING YOUR COURAGE." },
        { 3, CHAR_VERSO, "COURAGE IS A COLOUR TOO. BRING ENOUGH OF IT." }
      }, 8 },
    { "HOMMAGE - A LIFE TO PAINT",
      {
        { -1, -1, "SHE CHOSE TO STAY." },
        { -1, -1, "THE CITY WAS REPAINTED. GOLD ON EVERY ROOF." },
        { 0, CHAR_GUSTAVE, "IT IS GOOD TO SEE YOU AGAIN, LITTLE SISTER." },
        { 1, CHAR_MAELLE, "AND YOU, GUSTAVE. YOU NEVER LEFT THIS TIME." },
        { -1, -1, "AT THE PIANO, THE PAINTED BOY PLAYED ON, AND DID NOT SMILE." },
        { -1, -1, "IN THE CORNER OF THE FRAME, A GREY CRACK SLOWLY GREW." }
      }, 6 },
    { "HOMMAGE - A LIFE TO LOVE",
      {
        { -1, -1, "HE CHOSE TO LET GO." },
        { -1, -1, "THE WAVE OF ERASURE TOUCHED EACH FRIEND AND SET THEM FREE." },
        { 2, CHAR_LUNE, "THE JOURNAL IS CLOSED. THANK YOU FOR READING IT." },
        { 3, CHAR_SCIEL, "I ALWAYS KNEW HOW THE STORY ENDED. IT IS ALL RIGHT." },
        { -1, -1, "IN THE RAIN, A FAMILY STOOD AROUND A SMALL GRAVE." },
        { -1, -1, "THE GIRL WITH THE SCARRED FACE TOUCHED THE STONE AND SPOKE NO WORD." },
        { -1, -1, "BUT SHE DID NOT NEED WORDS. THE PAINT REMEMBERED FOR HER." }
      }, 7 }
};

static int g_active = 0;
static int g_script = 0;
static int g_line = 0;
static int g_reveal = 0;
static int g_timer = 0;
static int g_return = GS_WORLD;
static int g_registered = 0;

const char *dialog_script_title(int script_id)
{
    if (script_id < 0 || script_id >= DIALOG_SCRIPT_COUNT) { return "DIALOGUE"; }
    return SCRIPTS[script_id].title;
}

void dialog_system_init(void)
{
    if (g_registered) { return; }
    scene_manager_register(GS_DIALOG, "DIALOG",
                           dialog_scene_enter, NULL,
                           dialog_scene_update, dialog_scene_render);
    g_registered = 1;
}

int dialog_active(void)
{
    return g_active;
}

void dialog_begin(int script_id, int return_state)
{
    if (script_id < 0 || script_id >= DIALOG_SCRIPT_COUNT) { return; }
    dialog_system_init();
    g_script = script_id;
    g_line = 0;
    g_reveal = 0;
    g_timer = 0;
    g_active = 1;
    g_return = return_state;
    audio_play_sfx(SFX_CONFIRM);
    game_state_request(GS_DIALOG);
}

static void dialog_finish(void)
{
    g_active = 0;
    audio_play_sfx(SFX_CANCEL);
    if (g_return < 0 || g_return >= GS_COUNT) { g_return = GS_WORLD; }
    game_state_request(g_return);
}

void dialog_scene_enter(void)
{
    renderer_petals_reset();
    audio_play_music(MUSIC_PAINTRESS);
    input_clear();
}

void dialog_scene_update(void)
{
    const DialogScript *s = &SCRIPTS[g_script];
    const DialogLine *ln;
    int len;

    renderer_petals_update();
    if (!g_active) { return; }

    ln = &s->lines[g_line];
    len = (int)strlen(ln->text);
    g_timer++;
    if ((g_timer % 2) == 0 && g_reveal < len) { g_reveal++; }

    if (input_pressed(PSP_CTRL_CROSS)) {
        if (g_reveal < len) {
            g_reveal = len;
        } else {
            g_line++;
            g_reveal = 0;
            audio_play_sfx(SFX_CURSOR);
            if (g_line >= s->count) { dialog_finish(); }
        }
    }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        dialog_finish();
    }
}

void dialog_scene_render(void)
{
    const DialogScript *s = &SCRIPTS[g_script];
    const DialogLine *ln;
    char shown[DIALOG_LINE_LEN];
    char plate[64];
    int len;
    int i;
    char linebuf[48];

    if (!g_active) { return; }
    ln = &s->lines[g_line];
    len = (int)strlen(ln->text);
    if (g_reveal > len) { g_reveal = len; }
    for (i = 0; i < g_reveal && i < DIALOG_LINE_LEN - 1; i++) {
        shown[i] = ln->text[i];
    }
    shown[i] = '\0';

    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, 0xFF0E0A14u, 0xFF050508u);
    renderer_petals_draw();

    renderer_rect(16.0f, 16.0f, 448.0f, 22.0f, 0xE810121Au);
    renderer_rect(16.0f, 37.0f, 448.0f, 1.0f, 0xFFC9A227u);
    renderer_text(24, 22, 1, 0xFFC9A227u, s->title);
    snprintf(linebuf, sizeof(linebuf), "%d / %d", g_line + 1, s->count);
    renderer_text_right(456, 22, 1, 0xFF8C97A3u, linebuf);

    renderer_rect(16.0f, 140.0f, 448.0f, 100.0f, 0xF010121Au);
    renderer_rect(16.0f, 140.0f, 448.0f, 1.0f, 0xFFC9A227u);
    renderer_rect(16.0f, 239.0f, 448.0f, 1.0f, 0xFFC9A227u);

    if (ln->character >= 0) {
        renderer_rect(24.0f, 148.0f, 64.0f, 84.0f, 0xFF181C24u);
        renderer_rect_outline(24.0f, 148.0f, 64.0f, 84.0f, 1.0f, 0xFFC9A227u);
        sprite_draw_character(ln->character, DIR_DOWN, 0, 40.0f, 158.0f,
                              1.5f, 0, 0xFFFFFFFFu);
        snprintf(plate, sizeof(plate), "%s", sprite_character_name(ln->character));
        renderer_text(96, 148, 1, 0xFFC9A227u, plate);
    } else {
        renderer_rect(24.0f, 148.0f, 64.0f, 84.0f, 0xFF181C24u);
        renderer_rect_outline(24.0f, 148.0f, 64.0f, 84.0f, 1.0f, 0xFFC9A227u);
        renderer_text(40, 180, 1, 0xFF8C97A3u, "NARR");
        renderer_text(96, 148, 1, 0xFFC9A227u, "NARRATOR");
    }

    renderer_text_wrapped(96, 164, 356, 1, 0xFFE8E4D8u, shown, 4);
    renderer_text_right(456, 224, 1, 0xFF5A6068u,
                        "CROSS NEXT   CIRCLE SKIP");
}