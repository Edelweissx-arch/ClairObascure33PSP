/* ============================================================================
 * sprite.c — экземпляры спрайтов и имена (часть 1 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Хранит логику экземпляров (ходьба, направления), индексы ячеек и имена.
 *   Сам рисунок персонажей — процедурный, в sprite_part2.c, прямоугольниками
 *   (этот метод доказанно работает на реальном PSP).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/. Оба файла обязательны.
 * ==========================================================================*/

#include <string.h>
#include "sprite.h"
#include "renderer.h"

static int g_ready = 0;

static const char *CHAR_NAMES[CHAR_COUNT] = {
    "MAELLE", "GUSTAVE", "LUNE", "SCIEL", "VERSO", "MONOCO"
};

int sprite_cell_index(int character, int dir, int frame)
{
    if (character < 0) { character = 0; }
    if (character >= CHAR_COUNT) { character = CHAR_COUNT - 1; }
    if (dir < 0) { dir = 0; }
    if (dir >= DIR_COUNT) { dir = DIR_COUNT - 1; }
    if (frame < 0) { frame = 0; }
    if (frame >= SPRITE_FRAMES) { frame = SPRITE_FRAMES - 1; }
    return (character * DIR_COUNT + dir) * SPRITE_FRAMES + frame;
}

void sprite_cell_uv(int cell, float *u0, float *v0, float *u1, float *v1)
{
    int col;
    int row;
    if (cell < 0) { cell = 0; }
    col = cell % SPRITE_COLS;
    row = cell / SPRITE_COLS;
    if (u0) { *u0 = (float)(col * SPRITE_CELL_W); }
    if (v0) { *v0 = (float)(row * SPRITE_CELL_H); }
    if (u1) { *u1 = (float)(col * SPRITE_CELL_W + SPRITE_CELL_W); }
    if (v1) { *v1 = (float)(row * SPRITE_CELL_H + SPRITE_CELL_H); }
}

void sprite_draw_cell(int cell, float x, float y, float scale,
                      int flip, unsigned int tint)
{
    int character = cell / (DIR_COUNT * SPRITE_FRAMES);
    int rest = cell % (DIR_COUNT * SPRITE_FRAMES);
    int dir = rest / SPRITE_FRAMES;
    int frame = rest % SPRITE_FRAMES;
    (void)flip; (void)tint;
    sprite_draw_character(character, dir, frame, x, y, scale, flip, tint);
}

void sprite_instance_init(SpriteInstance *s, int character, float x, float y)
{
    if (s == NULL) { return; }
    if (character < 0) { character = 0; }
    if (character >= CHAR_COUNT) { character = CHAR_COUNT - 1; }
    s->character = character;
    s->dir = DIR_DOWN;
    s->frame = 0;
    s->x = x;
    s->y = y;
    s->scale = 1.0f;
    s->flip = 0;
    s->tint = 0xFFFFFFFFu;
    s->anim_timer = 0;
    s->visible = 1;
}

void sprite_instance_update(SpriteInstance *s, int moving)
{
    if (s == NULL) { return; }
    if (!moving) {
        s->anim_timer = 0;
        s->frame = 0;
        return;
    }
    s->anim_timer++;
    if (s->anim_timer >= 12) {
        s->anim_timer = 0;
        s->frame = (s->frame + 1) % SPRITE_FRAMES;
    }
}

void sprite_instance_draw(const SpriteInstance *s)
{
    if (s == NULL || !s->visible) { return; }
    sprite_draw_character(s->character, s->dir, s->frame,
                          s->x, s->y, s->scale, s->flip, s->tint);
}

const char *sprite_character_name(int character)
{
    if (character < 0 || character >= CHAR_COUNT) { return "UNKNOWN"; }
    return CHAR_NAMES[character];
}

void sprite_system_init(void)
{
    g_ready = 1;
}

int sprite_system_ready(void)
{
    return g_ready;
}

void sprite_generate_all(void)
{
    /* Персонажи рисуются процедурно при отрисовке, атлас не нужен. */
}
