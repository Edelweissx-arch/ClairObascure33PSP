/* ============================================================================
 * sprite.c — спрайтовая система (часть 1 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Инициализирует атлас в VRAM, вычисляет UV-координаты ячеек, рисует
 *   текстурированные квады чиби-персонажей с масштабом, отражением и тинтом.
 *   Ведёт простую анимацию ходьбы (2 кадра, переключение каждые 12 тиков).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/. Вторая половина — sprite_part2.c
 *   (процедурная отрисовка чиби-персонажей). Оба файла обязательны.
 * ==========================================================================*/

#include <pspgu.h>
#include <string.h>
#include "sprite.h"
#include "renderer.h"

static int g_sprite_ready = 0;

static const char *CHAR_NAMES[CHAR_COUNT] = {
    "MAELLE",
    "GUSTAVE",
    "LUNE",
    "SCIEL",
    "VERSO",
    "MONOCO"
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
    if (cell < 0) {
        cell = 0;
    }
    if (cell >= SPRITE_COLS * SPRITE_ROWS) {
        cell = 0;
    }
    col = cell % SPRITE_COLS;
    row = cell / SPRITE_COLS;
    if (u0 != NULL) { *u0 = (float)(col * SPRITE_CELL_W); }
    if (v0 != NULL) { *v0 = (float)(row * SPRITE_CELL_H); }
    if (u1 != NULL) { *u1 = (float)(col * SPRITE_CELL_W + SPRITE_CELL_W); }
    if (v1 != NULL) { *v1 = (float)(row * SPRITE_CELL_H + SPRITE_CELL_H); }
}

void sprite_draw_cell(int cell, float x, float y, float scale,
                      int flip, unsigned int tint)
{
    float u0, v0, u1, v1;
    float w, h;
    if (!g_sprite_ready) {
        return;
    }
    if (scale <= 0.0f) {
        scale = 1.0f;
    }
    sprite_cell_uv(cell, &u0, &v0, &u1, &v1);
    w = (float)SPRITE_CELL_W * scale;
    h = (float)SPRITE_CELL_H * scale;
    renderer_texture_begin(VRAM_SPRITE_OFFSET, SPRITE_ATLAS_W, SPRITE_ATLAS_H);
    renderer_textured_rect(x, y, w, h, u0, v0, u1, v1, tint, flip);
    renderer_texture_end();
}

void sprite_draw_character(int character, int dir, int frame,
                           float x, float y, float scale,
                           int flip, unsigned int tint)
{
    sprite_draw_cell(sprite_cell_index(character, dir, frame),
                     x, y, scale, flip, tint);
}

void sprite_instance_init(SpriteInstance *s, int character, float x, float y)
{
    if (s == NULL) {
        return;
    }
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
    if (s == NULL) {
        return;
    }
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
    if (s == NULL) {
        return;
    }
    if (!s->visible) {
        return;
    }
    sprite_draw_character(s->character, s->dir, s->frame,
                          s->x, s->y, s->scale, s->flip, s->tint);
}

const char *sprite_character_name(int character)
{
    if (character < 0 || character >= CHAR_COUNT) {
        return "UNKNOWN";
    }
    return CHAR_NAMES[character];
}

void sprite_system_init(void)
{
    if (g_sprite_ready) {
        return;
    }
    if (!renderer_is_ready()) {
        renderer_init();
    }
    sprite_generate_all();
    g_sprite_ready = 1;
}

int sprite_system_ready(void)
{
    return g_sprite_ready;
}