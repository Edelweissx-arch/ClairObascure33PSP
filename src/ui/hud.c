/* ============================================================================
 * hud.c — HUD: FPS, время игры, уведомления.
 *
 * ЧТО ДЕЛАЕТ:
 *   Считает FPS через RTC, собирает строку времени игры, хранит очередь
 *   уведомлений и рисует их поверх сцены. Мир и меню вызывают рендер.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/ui/. Зависит от psprtc и renderer.
 * ==========================================================================*/

#include <psprtc.h>
#include <stdio.h>
#include <string.h>
#include "hud.h"
#include "../game/game_state.h"
#include "../graphics/renderer.h"

static char g_notes[HUD_NOTES][HUD_NOTE_LEN];
static int  g_note_timer[HUD_NOTES];
static int  g_note_count = 0;
static u64  g_tick_res = 1000000u;
static u64  g_last_tick = 0u;
static int  g_fps_frames = 0;
static int  g_fps = 0;
static char g_playtime[16];
static int  g_ready = 0;

void hud_system_init(void)
{
    u64 res;
    int i;
    if (g_ready) { return; }
    res = sceRtcGetTickResolution();
    g_tick_res = (res > 0u) ? res : 1000000u;
    if (sceRtcGetCurrentTick(&g_last_tick) < 0) { g_last_tick = 0u; }
    for (i = 0; i < HUD_NOTES; i++) {
        g_notes[i][0] = '\0';
        g_note_timer[i] = 0;
    }
    g_note_count = 0;
    g_fps = 0;
    g_fps_frames = 0;
    g_playtime[0] = '\0';
    g_ready = 1;
}

void hud_notify(const char *text, int frames)
{
    int i;
    if (text == NULL) { return; }
    if (g_note_count >= HUD_NOTES) {
        for (i = 0; i < HUD_NOTES - 1; i++) {
            strncpy(g_notes[i], g_notes[i + 1], HUD_NOTE_LEN - 1);
            g_notes[i][HUD_NOTE_LEN - 1] = '\0';
            g_note_timer[i] = g_note_timer[i + 1];
        }
        g_note_count = HUD_NOTES - 1;
    }
    strncpy(g_notes[g_note_count], text, HUD_NOTE_LEN - 1);
    g_notes[g_note_count][HUD_NOTE_LEN - 1] = '\0';
    g_note_timer[g_note_count] = frames;
    g_note_count++;
}

void hud_update(void)
{
    u64 now;
    int i;
    int write;

    if (!g_ready) { return; }

    if (sceRtcGetCurrentTick(&now) == 0) {
        g_fps_frames++;
        if ((now - g_last_tick) >= g_tick_res) {
            g_fps = g_fps_frames;
            g_fps_frames = 0;
            g_last_tick = now;
        }
    }

    write = 0;
    for (i = 0; i < g_note_count; i++) {
        if (g_note_timer[i] > 0) {
            g_note_timer[i]--;
            if (i != write) {
                strncpy(g_notes[write], g_notes[i], HUD_NOTE_LEN - 1);
                g_notes[write][HUD_NOTE_LEN - 1] = '\0';
                g_note_timer[write] = g_note_timer[i];
            }
            write++;
        }
    }
    g_note_count = write;
}

const char *hud_playtime_string(void)
{
    int minutes;
    int seconds;
    GameState *gs = game_state_get();
    minutes = (int)(gs->playtime_frames / 3600u);
    seconds = (int)((gs->playtime_frames / 60u) % 60u);
    snprintf(g_playtime, sizeof(g_playtime), "%02d:%02d", minutes, seconds);
    return g_playtime;
}

void hud_render_campaign(void)
{
    char line[32];
    if (!g_ready) { return; }
    snprintf(line, sizeof(line), "FPS %02d", g_fps);
    renderer_text_right(260, 6, 1, 0xFF8C97A3u, line);
}

void hud_render_notifications(void)
{
    int i;
    int y;
    if (!g_ready) { return; }
    for (i = 0; i < g_note_count; i++) {
        y = 190 - i * 16;
        renderer_rect(120.0f, (float)y, 240.0f, 14.0f, 0xD010121Au);
        renderer_rect(120.0f, (float)y, 240.0f, 1.0f, 0xFFC9A227u);
        renderer_text_center(y + 4, 1, 0xFFE8E4D8u, g_notes[i]);
    }
}