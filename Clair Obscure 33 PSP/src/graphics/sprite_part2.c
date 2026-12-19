/* ============================================================================
 * sprite_part2.c — процедурная генерация чиби-спрайтов (часть 2 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Рисует в оперативной памяти 48 ячеек 32x44 (6 героев x 4 направления
 *   x 2 кадра ходьбы) и загружает их в спрайтовый атлас VRAM.
 *   Пропорция чиби 1:2.5 — голова 18 пикселей из 44. Силуэты и палитры
 *   повторяют оригинал: рапира Мэль, латунная рука Густава, сферы Люн,
 *   коса Сьель, сабля Версо, деревянная маска Моноко.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/ рядом с sprite.c. Вызывается автоматически
 *   из sprite_system_init(). Никаких внешних PNG не требуется.
 * ==========================================================================*/

#include <string.h>
#include "sprite.h"
#include "renderer.h"

typedef struct {
    unsigned int hair;
    unsigned int skin;
    unsigned int coat;
    unsigned int trim;
    unsigned int legs;
    unsigned int weapon;
    unsigned int accent;
    int          weapon_kind;   /* 0 рапира, 1 рука, 2 сферы, 3 коса, 4 сабля, 5 маска */
} ChibiPalette;

static const ChibiPalette CHIBI[CHAR_COUNT] = {
    // Маэль: рыжие волосы, светлая кожа, фиолетовый корсет, золотая рапира
    { 0xFF2D52A0u, 0xFF9EC3E8u, 0xFF8A4A6Bu, 0xFF27A2C9u,
      0xFF423A3Au, 0xFF37AFD4u, 0xFF27A2C9u, 0 },
    // Гюстав: тёмные волосы, загар, тёмный плащ, латунная рука
    { 0xFF18202Au, 0xFF74A5D4u, 0xFF2E2A2Au, 0xFF27A2C9u,
      0xFF221C1Eu, 0xFF578DB0u, 0xFFD4B057u, 1 },
    // Люнэ: чёрные волосы, тёмная кожа, тёмный плащ, бирюзовые сферы
    { 0xFF1A1414u, 0xFF476F8Bu, 0xFF3E2A2Au, 0xFF3CB3E4u,
      0xFF241A1Au, 0xFF3CB3E4u, 0xFFC2456Bu, 2 },
    // Сиэль: тёмные волосы, загар, чёрный с золотом, коса-молния
    { 0xFF141C2Au, 0xFF5A78A0u, 0xFF1E1A1Au, 0xFF27A2C9u,
      0xFF1E1A1Au, 0xFFD8B8C0u, 0xFF27A2C9u, 3 },
    // Версо: тёмные волосы с белой прядью, светлая кожа, тёмный плащ, фиолетовый пояс
    { 0xFF18202Au, 0xFF9EC3E8u, 0xFF2E2A2Au, 0xFF27A2C9u,
      0xFF141010u, 0xFFC4D2D8u, 0xFF8A4A6Bu, 4 },
    // Моноко: дерево, кость, бирюзовый плащ
        { 0xFFB0C0C8u, 0xFF28303Au, 0xFF18242Au, 0xFF36628Au,
      0xFF2A2418u, 0xFF36628Au, 0xFF578DB0u, 6 }
};

static unsigned int __attribute__((aligned(16))) g_cell[SPRITE_CELL_W * SPRITE_CELL_H];

static void cell_clear(void)
{
    memset(g_cell, 0, sizeof(g_cell));
}

static void cell_pixel(int x, int y, unsigned int color)
{
    if (x < 0 || y < 0 || x >= SPRITE_CELL_W || y >= SPRITE_CELL_H) {
        return;
    }
    g_cell[y * SPRITE_CELL_W + x] = color;
}

static void cell_rect(int x, int y, int w, int h, unsigned int color)
{
    int i, j;
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            cell_pixel(x + i, y + j, color);
        }
    }
}

static unsigned int shade(unsigned int c, int amount)
{
    int r = (int)(c & 0xFFu) + amount;
    int g = (int)((c >> 8) & 0xFFu) + amount;
    int b = (int)((c >> 16) & 0xFFu) + amount;
    return renderer_rgba(r, g, b, 255);
}

static void draw_weapon(const ChibiPalette *p, int dir, int frame)
{
    int side = (dir == DIR_LEFT) ? 0 : 1;
    int bx = side ? 25 : 4;
    int sway = (frame == 1) ? 1 : 0;

    switch (p->weapon_kind) {
        case 0: /* рапира Мэль */
            cell_rect(bx, 12 + sway, 2, 22, p->weapon);
            cell_rect(bx - 1, 30 + sway, 4, 2, p->trim);
            break;
        case 1: /* механическая рука Густава */
            cell_rect(3, 22 + sway, 5, 11, p->weapon);
            cell_rect(3, 26 + sway, 5, 1, shade(p->weapon, -40));
            cell_rect(3, 30 + sway, 5, 1, shade(p->weapon, -40));
            cell_rect(24, 23 + sway, 4, 8, p->skin);
            break;
        case 2: /* хроматические сферы Люн */
            cell_rect(2, 16 + sway, 3, 3, p->accent);
            cell_rect(27, 18 - sway, 3, 3, p->weapon);
            cell_rect(4, 32 - sway, 2, 2, p->accent);
            cell_rect(26, 33 + sway, 2, 2, p->weapon);
            break;
        case 3: /* коса Сьель */
            cell_rect(bx, 4 + sway, 2, 34, shade(p->trim, -40));
            if (side) {
                cell_rect(bx - 6, 4 + sway, 8, 2, p->weapon);
                cell_rect(bx - 6, 6 + sway, 3, 2, p->weapon);
            } else {
                cell_rect(bx, 4 + sway, 8, 2, p->weapon);
                cell_rect(bx + 5, 6 + sway, 3, 2, p->weapon);
            }
            break;
        case 4: /* сабля Версо */
            cell_rect(bx, 14 + sway, 2, 20, p->weapon);
            cell_rect(bx - 1, 32 + sway, 4, 3, p->accent);
            break;
        default: /* маска и колокольчик Моноко */
            cell_rect(bx, 24 + sway, 4, 6, p->weapon);
            cell_rect(bx, 30 + sway, 4, 2, p->accent);
            break;
    }
}

static void draw_chibi(int character, int dir, int frame)
{
    const ChibiPalette *p = &CHIBI[character];
    int bob = (frame == 1) ? 1 : 0;
    int leg_a = (frame == 1) ? 1 : 0;
    int leg_b = (frame == 1) ? 0 : 1;
    unsigned int outline = shade(p->coat, -55);
    unsigned int skin_shadow = shade(p->skin, -35);

    cell_clear();

    /* тень под ногами */
    cell_rect(9, 41, 14, 2, 0x50000000u);
    cell_rect(11, 43, 10, 1, 0x30000000u);

    /* ноги */
    cell_rect(11, 34 + leg_a, 4, 7 - leg_a, p->legs);
    cell_rect(17, 34 + leg_b, 4, 7 - leg_b, p->legs);
    cell_rect(11, 40, 4, 1, shade(p->legs, -30));
    cell_rect(17, 40, 4, 1, shade(p->legs, -30));

    /* корпус-мундир */
    cell_rect(9, 20 + bob, 14, 15, p->coat);
    cell_rect(9, 20 + bob, 1, 15, outline);
    cell_rect(22, 20 + bob, 1, 15, outline);
    cell_rect(9, 33 + bob, 14, 1, p->trim);
    cell_rect(15, 21 + bob, 2, 12, shade(p->coat, 22));

    /* руки */
    cell_rect(6, 22 + bob, 3, 9, p->coat);
    cell_rect(23, 22 + bob, 3, 9, p->coat);
    cell_rect(6, 30 + bob, 3, 2, p->skin);
    cell_rect(23, 30 + bob, 3, 2, p->skin);

    /* голова: 18 пикселей из 44 = пропорция 1:2.5 */
    cell_rect(8, 3 + bob, 16, 18, p->skin);
    cell_rect(8, 3 + bob, 16, 1, skin_shadow);
    cell_rect(8, 3 + bob, 1, 18, skin_shadow);
    cell_rect(23, 3 + bob, 1, 18, skin_shadow);

    /* волосы */
    cell_rect(7, 2 + bob, 18, 6, p->hair);
    cell_rect(7, 2 + bob, 2, 12, p->hair);
    cell_rect(23, 2 + bob, 2, 12, p->hair);
    if (character == CHAR_LUNE || character == CHAR_SCIEL) {
        cell_rect(6, 8 + bob, 2, 14, p->hair);
        cell_rect(24, 8 + bob, 2, 14, p->hair);
    }
    if (character == CHAR_MONOCO) {
        cell_rect(9, 8 + bob, 14, 12, p->skin);
        cell_rect(9, 8 + bob, 14, 1, shade(p->skin, -50));
    }

    /* лицо зависит от направления */
    if (dir == DIR_DOWN) {
        cell_rect(12, 13 + bob, 2, 3, 0xFF14161Cu);
        cell_rect(18, 13 + bob, 2, 3, 0xFF14161Cu);
        cell_rect(15, 18 + bob, 2, 1, skin_shadow);
    } else if (dir == DIR_LEFT) {
        cell_rect(10, 13 + bob, 2, 3, 0xFF14161Cu);
        cell_rect(15, 13 + bob, 2, 3, 0xFF14161Cu);
        cell_rect(8, 10 + bob, 4, 8, p->hair);
    } else if (dir == DIR_RIGHT) {
        cell_rect(15, 13 + bob, 2, 3, 0xFF14161Cu);
        cell_rect(20, 13 + bob, 2, 3, 0xFF14161Cu);
        cell_rect(20, 10 + bob, 4, 8, p->hair);
    } else {
        cell_rect(8, 3 + bob, 16, 16, p->hair);
        cell_rect(8, 18 + bob, 16, 3, shade(p->hair, -25));
    }

    /* воротник-акцент экспедиции */
    cell_rect(11, 19 + bob, 10, 2, p->trim);

    draw_weapon(p, dir, frame);
}

void sprite_generate_all(void)
{
    int character;
    int dir;
    int frame;
    int cell;
    int col;
    int row;

    for (character = 0; character < CHAR_COUNT; character++) {
        for (dir = 0; dir < DIR_COUNT; dir++) {
            for (frame = 0; frame < SPRITE_FRAMES; frame++) {
                draw_chibi(character, dir, frame);
                cell = sprite_cell_index(character, dir, frame);
                col = cell % SPRITE_COLS;
                row = cell / SPRITE_COLS;
                renderer_upload_image(VRAM_SPRITE_OFFSET, SPRITE_ATLAS_W,
                                      col * SPRITE_CELL_W, row * SPRITE_CELL_H,
                                      SPRITE_CELL_W, SPRITE_CELL_H, g_cell);
            }
        }
    }
}