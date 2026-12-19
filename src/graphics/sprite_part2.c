/* ============================================================================
 * sprite_part2.c — процедурная отрисовка чиби-персонажей (часть 2 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Рисует каждого героя прямоугольниками через renderer_rect — тем же
 *   методом, что и врагов в бою. Этот метод проверен на реальном PSP.
 *   Никакого атласа и никакой VRAM-загрузки: ноль зависимостей от железа.
 *   Палитры соответствуют референсам оригинала.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/ рядом с sprite.c.
 * ==========================================================================*/

#include <string.h>
#include "sprite.h"
#include "renderer.h"

typedef struct {
    unsigned int hair, skin, coat, trim, legs, weapon, accent;
    int kind;
} ChibiPal;

static const ChibiPal PALS[CHAR_COUNT] = {
    { 0xFF8B4526u, 0xFFF2CBA4u, 0xFF4A3A6Bu, 0xFFC9A227u,
      0xFF35353Eu, 0xFFD4AF37u, 0xFF9A7AC0u, 0 },
    { 0xFF2A2018u, 0xFFD4A574u, 0xFF2A2A2Eu, 0xFFC9A227u,
      0xFF222226u, 0xFF8C97A3u, 0xFFB08D57u, 1 },
    { 0xFF16141Cu, 0xFF8B6F47u, 0xFF243B5Au, 0xFFE4B33Cu,
      0xFF1A1A24u, 0xFF3CB3E4u, 0xFFE4B33Cu, 2 },
    { 0xFF2A1C14u, 0xFFA88060u, 0xFF1A1A1Eu, 0xFFC9A227u,
      0xFF1A1A1Eu, 0xFFC0B8D8u, 0xFFC9A227u, 3 },
    { 0xFF241C18u, 0xFFE8C39Eu, 0xFF222226u, 0xFFC9A227u,
      0xFF18181Cu, 0xFFD8D2C4u, 0xFF6B4A8Au, 4 },
    { 0xFFC8C0B0u, 0xFF3A3028u, 0xFF2A2418u, 0xFF8A6236u,
      0xFF6A5A42u, 0xFF4A3A28u, 0xFFB08D57u, 6 }
};

static float g_sx = 0.0f;
static float g_sy = 0.0f;
static float g_sc = 1.0f;

static void rr(int rx, int ry, int rw, int rh, unsigned int col)
{
    renderer_rect(g_sx + (float)rx * g_sc, g_sy + (float)ry * g_sc,
                  (float)rw * g_sc, (float)rh * g_sc, col);
}

static unsigned int dark(unsigned int c, int amt)
{
    return renderer_mix(c, 0xFF000000u, amt);
}

static unsigned int light(unsigned int c, int amt)
{
    return renderer_mix(c, 0xFFFFFFFFu, amt);
}

static void draw_weapon(const ChibiPal *p, int dir, int frame)
{
    int left = (dir == DIR_LEFT);
    int bx = left ? 3 : 26;
    int sw = (frame == 1) ? 1 : 0;

    switch (p->kind) {
        case 0:
            rr(bx, 12 + sw, 1, 22, p->weapon);
            rr(bx - 2, 31 + sw, 5, 1, p->trim);
            rr(bx - 1, 32 + sw, 3, 2, p->trim);
            break;
        case 1:
            rr(3, 21 + sw, 5, 11, p->accent);
            rr(3, 24 + sw, 5, 1, dark(p->accent, 90));
            rr(3, 28 + sw, 5, 1, dark(p->accent, 90));
            rr(24, 24 + sw, 4, 3, p->weapon);
            rr(26, 22 + sw, 2, 2, p->weapon);
            break;
        case 2:
            rr(2, 15 + sw, 3, 3, p->weapon);
            rr(27, 18 - sw, 3, 3, p->accent);
            rr(4, 31 - sw, 2, 2, p->accent);
            rr(26, 33 + sw, 2, 2, p->weapon);
            break;
        case 3:
            rr(bx, 4 + sw, 2, 32, dark(p->trim, 60));
            if (left) {
                rr(bx - 6, 4 + sw, 8, 2, p->weapon);
                rr(bx - 6, 6 + sw, 3, 2, p->weapon);
            } else {
                rr(bx, 4 + sw, 8, 2, p->weapon);
                rr(bx + 5, 6 + sw, 3, 2, p->weapon);
            }
            break;
        case 4:
            rr(bx, 13 + sw, 2, 21, p->weapon);
            rr(bx - 2, 31 + sw, 6, 1, p->trim);
            rr(bx, 32 + sw, 2, 3, p->trim);
            break;
        default:
            rr(bx, 4 + sw, 2, 34, p->weapon);
            rr(bx - 3, 4 + sw, 7, 2, p->weapon);
            rr(bx - 3, 6 + sw, 1, 3, p->trim);
            rr(bx - 6, 9 + sw, 7, 6, p->accent);
            rr(bx - 6, 15 + sw, 7, 1, dark(p->accent, 90));
            break;
    }
}

static void draw_chibi(int character, int dir, int frame)
{
    const ChibiPal *p = &PALS[character];
    int bob = (frame == 1) ? 1 : 0;
    int la = (frame == 1) ? 1 : 0;
    int lb = (frame == 1) ? 0 : 1;
    unsigned int outline = dark(p->coat, 110);
    unsigned int eyec = 0xFF14161Cu;

    rr(9, 41, 14, 2, 0x50000000u);

    rr(11, 34 + la, 4, 7 - la, p->legs);
    rr(17, 34 + lb, 4, 7 - lb, p->legs);
    rr(10, 39 + la, 5, 2, dark(p->legs, 60));
    rr(17, 39 + lb, 5, 2, dark(p->legs, 60));

    rr(9, 20 + bob, 14, 15, p->coat);
    rr(9, 20 + bob, 1, 15, outline);
    rr(22, 20 + bob, 1, 15, outline);
    rr(9, 33 + bob, 14, 1, p->trim);
    rr(15, 21 + bob, 2, 12, light(p->coat, 30));
    rr(6, 22 + bob, 3, 9, p->coat);
    rr(23, 22 + bob, 3, 9, p->coat);
    rr(6, 30 + bob, 3, 2, p->skin);
    rr(23, 30 + bob, 3, 2, p->skin);

    if (character == CHAR_MONOCO) {
        rr(8, 3 + bob, 16, 18, p->hair);
        rr(7, 2 + bob, 18, 7, p->hair);
        rr(7, 2 + bob, 2, 15, p->hair);
        rr(23, 2 + bob, 2, 15, p->hair);
        rr(11, 9 + bob, 10, 9, p->skin);
        rr(11, 9 + bob, 10, 1, dark(p->skin, 60));
    } else {
        rr(8, 3 + bob, 16, 18, p->skin);
        rr(8, 3 + bob, 1, 18, dark(p->skin, 50));
        rr(23, 3 + bob, 1, 18, dark(p->skin, 50));
        rr(7, 2 + bob, 18, 6, p->hair);
        rr(7, 2 + bob, 2, 12, p->hair);
        rr(23, 2 + bob, 2, 12, p->hair);
    }

    if (dir == DIR_DOWN) {
        rr(12, 13 + bob, 2, 3, eyec);
        rr(18, 13 + bob, 2, 3, eyec);
        rr(15, 18 + bob, 2, 1, dark(p->skin, 50));
    } else if (dir == DIR_LEFT) {
        rr(10, 13 + bob, 2, 3, eyec);
        rr(15, 13 + bob, 2, 3, eyec);
        if (character != CHAR_MONOCO) { rr(20, 8 + bob, 3, 8, p->hair); }
    } else if (dir == DIR_RIGHT) {
        rr(15, 13 + bob, 2, 3, eyec);
        rr(20, 13 + bob, 2, 3, eyec);
        if (character != CHAR_MONOCO) { rr(9, 8 + bob, 3, 8, p->hair); }
    } else {
        rr(8, 3 + bob, 16, 16, p->hair);
        if (character != CHAR_MONOCO) {
            rr(8, 18 + bob, 16, 3, dark(p->hair, 50));
        }
    }

    rr(11, 19 + bob, 10, 2, p->trim);

    if (character == CHAR_MAELLE && dir != DIR_LEFT) {
        rr(24, 6 + bob, 3, 12, p->hair);
        rr(24, 6 + bob, 1, 12, light(p->hair, 30));
    }
    if (character == CHAR_LUNE) {
        rr(5, 8 + bob, 3, 16, p->hair);
        rr(24, 8 + bob, 3, 16, p->hair);
    }
    if (character == CHAR_VERSO) {
        rr(12, 2 + bob, 3, 8, 0xFFEEEAE2u);
    }
    if (character == CHAR_SCIEL) {
        rr(12, 0 + bob, 7, 3, p->hair);
    }
    if (character == CHAR_GUSTAVE && dir != DIR_UP) {
        rr(11, 17 + bob, 10, 3, p->hair);
    }
    if (character == CHAR_MONOCO && dir == DIR_UP) {
        rr(12, 14 + bob, 8, 11, 0xFF8A3626u);
        rr(13, 15 + bob, 6, 9, 0xFF366B45u);
        rr(14, 17 + bob, 4, 1, p->trim);
        rr(14, 20 + bob, 4, 1, p->trim);
    }

    draw_weapon(p, dir, frame);
}

void sprite_draw_character(int character, int dir, int frame,
                           float x, float y, float scale,
                           int flip, unsigned int tint)
{
    (void)flip; (void)tint;
    if (character < 0) { character = 0; }
    if (character >= CHAR_COUNT) { character = CHAR_COUNT - 1; }
    if (scale <= 0.0f) { scale = 1.0f; }
    g_sx = x;
    g_sy = y;
    g_sc = scale;
    draw_chibi(character, dir, frame);
}
