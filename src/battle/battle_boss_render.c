/* ============================================================================
 * battle_boss_render.c — рисование врагов и боссов-людей.
 *
 * ЧТО ДЕЛАЕТ:
 *   Обычные невроны рисуются цветными фигурами. Художница — гигант с
 *   головой-облаком, палитрой и кистью. Ренуар — седой мужчина в тёмном
 *   плаще с золотыми прожилками и тростью.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/battle/. Вызывается из battle_system_part2.c.
 * ==========================================================================*/

#include <stddef.h>
#include "combatant.h"
#include "battle_system.h"
#include "../graphics/renderer.h"

static unsigned int boss_shade(unsigned int c, int amount)
{
    int r = (int)(c & 0xFFu) + amount;
    int g = (int)((c >> 8) & 0xFFu) + amount;
    int b = (int)((c >> 16) & 0xFFu) + amount;
    return renderer_rgba(r, g, b, 255);
}

static void draw_paintress(const Combatant *c, int x, int y)
{
    unsigned int cream = 0xFFD2E0E6u;
    unsigned int gold  = 0xFF37AFD4u;
    unsigned int cloud = 0xFFEAEAE0u;
    unsigned int dark  = 0xFF302A2Au;
    unsigned int petal = 0xFF2F33A8u;
    int i;
    int cx = x + 20;
    int px;
    int py;

    renderer_rect((float)(cx - 26), (float)(y + 74), 52.0f, 6.0f, 0x70000000u);

    renderer_rect((float)(cx - 14), (float)(y + 26), 28.0f, 46.0f, cream);
    renderer_rect((float)(cx - 14), (float)(y + 26), 28.0f, 4.0f, gold);
    renderer_rect((float)(cx - 14), (float)(y + 64), 28.0f, 8.0f, dark);
    renderer_rect((float)(cx - 4), (float)(y + 30), 8.0f, 40.0f,
                  boss_shade(cream, -22));

    renderer_rect((float)(cx - 22), (float)(y + 2), 44.0f, 14.0f, cloud);
    renderer_rect((float)(cx - 16), (float)(y - 6), 32.0f, 12.0f, cloud);
    renderer_rect((float)(cx - 10), (float)(y - 12), 20.0f, 10.0f,
                  boss_shade(cloud, 12));
    renderer_rect((float)(cx - 6), (float)(y + 8), 4.0f, 4.0f, dark);
    renderer_rect((float)(cx + 2), (float)(y + 8), 4.0f, 4.0f, dark);

    renderer_rect((float)(cx - 34), (float)(y + 34), 16.0f, 12.0f,
                  0xFF36628Au);
    renderer_rect((float)(cx - 32), (float)(y + 36), 3.0f, 3.0f, petal);
    renderer_rect((float)(cx - 27), (float)(y + 36), 3.0f, 3.0f, gold);
    renderer_rect((float)(cx - 32), (float)(y + 41), 3.0f, 3.0f, cloud);

    renderer_rect((float)(cx + 26), (float)(y + 20), 3.0f, 26.0f,
                  0xFF36628Au);
    renderer_rect((float)(cx + 25), (float)(y + 14), 5.0f, 8.0f, gold);

    for (i = 0; i < 8; i++) {
        px = cx + ((i * 13) % 60) - 30;
        py = y + ((i * 23) % 70) - 6;
        renderer_rect((float)px, (float)py, 2.0f, 2.0f,
                      (i % 2) ? petal : gold);
    }

    if (c->size == 2) {
        renderer_rect((float)(cx - 30), (float)(y + 40), 4.0f, 22.0f,
                      boss_shade(cream, -30));
        renderer_rect((float)(cx + 26), (float)(y + 40), 4.0f, 22.0f,
                      boss_shade(cream, -30));
    }
}

static void draw_renoir(const Combatant *c, int x, int y)
{
    unsigned int coat = 0xFF2E2E2Au;
    unsigned int gold = 0xFF37AFD4u;
    unsigned int grey = 0xFF707078u;
    unsigned int hair = 0xFF948C8Cu;
    unsigned int skin = 0xFF74A5D4u;
    unsigned int vest = 0xFF6B6B70u;
    int cx = x + 18;

    renderer_rect((float)(cx - 18), (float)(y + 74), 36.0f, 6.0f, 0x70000000u);

    renderer_rect((float)(cx - 18), (float)(y + 22), 36.0f, 52.0f, coat);
    renderer_rect((float)(cx - 18), (float)(y + 22), 3.0f, 52.0f,
                  boss_shade(coat, -20));
    renderer_rect((float)(cx + 15), (float)(y + 22), 3.0f, 52.0f,
                  boss_shade(coat, -20));
    renderer_rect((float)(cx - 14), (float)(y + 30), 2.0f, 1.0f, gold);
    renderer_rect((float)(cx - 10), (float)(y + 44), 3.0f, 1.0f, gold);
    renderer_rect((float)(cx + 8), (float)(y + 38), 2.0f, 1.0f, gold);
    renderer_rect((float)(cx + 12), (float)(y + 56), 3.0f, 1.0f, gold);

    renderer_rect((float)(cx - 6), (float)(y + 24), 12.0f, 26.0f, vest);
    renderer_rect((float)(cx - 2), (float)(y + 24), 4.0f, 18.0f, grey);
    renderer_rect((float)(cx - 1), (float)(y + 26), 2.0f, 14.0f, 0xFF101014u);
    renderer_rect((float)(cx - 5), (float)(y + 40), 10.0f, 1.0f, gold);

    renderer_rect((float)(cx - 8), (float)(y + 6), 16.0f, 16.0f, skin);
    renderer_rect((float)(cx - 9), (float)(y + 2), 18.0f, 7.0f, hair);
    renderer_rect((float)(cx - 9), (float)(y + 6), 3.0f, 8.0f, hair);
    renderer_rect((float)(cx + 6), (float)(y + 6), 3.0f, 8.0f, hair);
    renderer_rect((float)(cx - 7), (float)(y + 16), 14.0f, 5.0f,
                  boss_shade(hair, -25));
    renderer_rect((float)(cx - 5), (float)(y + 12), 3.0f, 2.0f, 0xFF101014u);
    renderer_rect((float)(cx + 2), (float)(y + 12), 3.0f, 2.0f, 0xFF101014u);
    renderer_rect((float)(cx - 6), (float)(y + 11), 5.0f, 1.0f,
                  boss_shade(skin, -45));
    renderer_rect((float)(cx + 1), (float)(y + 11), 5.0f, 1.0f,
                  boss_shade(skin, -45));

    renderer_rect((float)(cx + 20), (float)(y + 18), 2.0f, 56.0f, 0xFF1C1818u);
    renderer_rect((float)(cx + 19), (float)(y + 16), 4.0f, 4.0f, gold);

    if (c->size == 2) {
        renderer_rect((float)(cx - 18), (float)(y + 22), 36.0f, 2.0f, gold);
    }
}

void battle_draw_enemy(const Combatant *c, int x, int y)
{
    unsigned int body;
    unsigned int dark;
    int w;
    int h;

    if (c == NULL) { return; }

    if (c->template_id == ENEMY_PAINTRESS) {
        draw_paintress(c, x, y);
        return;
    }
    if (c->template_id == ENEMY_RENOIR) {
        draw_renoir(c, x, y);
        return;
    }

    body = c->tint;
    dark = boss_shade(body, -40);
    w = 26 + c->size * 8;
    h = 30 + c->size * 10;
    renderer_rect((float)(x + 4), (float)(y + h), (float)(w - 8), 3.0f,
                  0x60000000u);
    renderer_rect((float)x, (float)(y + 10), (float)w, (float)(h - 10), body);
    renderer_rect((float)x, (float)(y + 10), (float)w, 2.0f, dark);
    renderer_rect((float)(x + 3), (float)y, (float)(w - 6), 12.0f, body);
    renderer_rect((float)(x + 5), (float)(y + 4), 3.0f, 3.0f, 0xFF101014u);
    renderer_rect((float)(x + w - 8), (float)(y + 4), 3.0f, 3.0f, 0xFF101014u);
    renderer_rect((float)(x + 2), (float)(y + h - 6), (float)(w - 4), 2.0f,
                  dark);
    if (c->size == 2) {
        renderer_rect((float)(x - 4), (float)(y + 14), 4.0f, 16.0f, dark);
        renderer_rect((float)(x + w), (float)(y + 14), 4.0f, 16.0f, dark);
    }
}
