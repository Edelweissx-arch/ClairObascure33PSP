/* ============================================================================
 * hud.h — игровой интерфейс поверх сцен.
 *
 * ЧТО ТУТ:
 *   Очередь уведомлений, счётчик FPS, время игры.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   hud_system_init() один раз.
 *   Каждый кадр: hud_update(); затем в мире и меню вызывай
 *   hud_render_campaign() и hud_render_notifications().
 *   hud_notify(text, frames) показывает всплывающее сообщение.
 * ==========================================================================*/

#ifndef CO_HUD_H
#define CO_HUD_H

#define HUD_NOTES       4
#define HUD_NOTE_LEN    48

void hud_system_init(void);
void hud_update(void);
void hud_notify(const char *text, int frames);
void hud_render_campaign(void);
void hud_render_notifications(void);
const char *hud_playtime_string(void);

#endif