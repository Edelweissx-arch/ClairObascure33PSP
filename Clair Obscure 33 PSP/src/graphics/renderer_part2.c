/* ============================================================================
 * renderer_part2.c — шрифт, текст и лепестки краски (часть 2 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Содержит встроенный пиксельный шрифт 8x8 (56 глифов: заглавные латинские
 *   буквы, цифры, знаки препинания). Рисует текст прямоугольниками через GU,
 *   умеет тень, центрирование, выравнивание вправо и перенос по словам.
 *   Также ведёт систему частиц "лепестки краски" — фирменный эффект игры.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/ рядом с renderer.c. Оба файла обязательны.
 *   Все выводимые строки в игре — на английском, шрифт это гарантирует.
 * ==========================================================================*/

#include <pspgu.h>
#include <stdlib.h>
#include <string.h>
#include "renderer.h"

/* Порядок глифов строго соответствует строке FONT_CHARS. */
static const char FONT_CHARS[] =
    " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?-'/()%+<>=*#_\"";

static const unsigned char FONT_DATA[56][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x70,0x88,0x88,0xF8,0x88,0x88,0x88,0x00},
    {0xF0,0x88,0x88,0xF0,0x88,0x88,0xF0,0x00},
    {0x70,0x88,0x80,0x80,0x80,0x88,0x70,0x00},
    {0xF0,0x88,0x88,0x88,0x88,0x88,0xF0,0x00},
    {0xF8,0x80,0x80,0xF0,0x80,0x80,0xF8,0x00},
    {0xF8,0x80,0x80,0xF0,0x80,0x80,0x80,0x00},
    {0x70,0x88,0x80,0xB8,0x88,0x88,0x70,0x00},
    {0x88,0x88,0x88,0xF8,0x88,0x88,0x88,0x00},
    {0x70,0x20,0x20,0x20,0x20,0x20,0x70,0x00},
    {0x38,0x10,0x10,0x10,0x10,0x90,0x60,0x00},
    {0x88,0x90,0xA0,0xC0,0xA0,0x90,0x88,0x00},
    {0x80,0x80,0x80,0x80,0x80,0x80,0xF8,0x00},
    {0x88,0xD8,0xA8,0x88,0x88,0x88,0x88,0x00},
    {0x88,0xC8,0xA8,0x98,0x88,0x88,0x88,0x00},
    {0x70,0x88,0x88,0x88,0x88,0x88,0x70,0x00},
    {0xF0,0x88,0x88,0xF0,0x80,0x80,0x80,0x00},
    {0x70,0x88,0x88,0x88,0xA8,0x90,0x68,0x00},
    {0xF0,0x88,0x88,0xF0,0xA0,0x90,0x88,0x00},
    {0x70,0x88,0x80,0x70,0x08,0x88,0x70,0x00},
    {0xF8,0x20,0x20,0x20,0x20,0x20,0x20,0x00},
    {0x88,0x88,0x88,0x88,0x88,0x88,0x70,0x00},
    {0x88,0x88,0x88,0x88,0x88,0x50,0x20,0x00},
    {0x88,0x88,0x88,0x88,0xA8,0xD8,0x88,0x00},
    {0x88,0x88,0x50,0x20,0x50,0x88,0x88,0x00},
    {0x88,0x88,0x50,0x20,0x20,0x20,0x20,0x00},
    {0xF8,0x08,0x10,0x20,0x40,0x80,0xF8,0x00},
    {0x70,0x88,0x98,0xA8,0xC8,0x88,0x70,0x00},
    {0x20,0x60,0x20,0x20,0x20,0x20,0x70,0x00},
    {0x70,0x88,0x08,0x10,0x20,0x40,0xF8,0x00},
    {0xF8,0x10,0x20,0x10,0x08,0x88,0x70,0x00},
    {0x10,0x30,0x50,0x90,0xF8,0x10,0x10,0x00},
    {0xF8,0x80,0xF0,0x08,0x08,0x88,0x70,0x00},
    {0x30,0x40,0x80,0xF0,0x88,0x88,0x70,0x00},
    {0xF8,0x08,0x10,0x20,0x40,0x40,0x40,0x00},
    {0x70,0x88,0x88,0x70,0x88,0x88,0x70,0x00},
    {0x70,0x88,0x88,0x78,0x08,0x10,0x60,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x60,0x60,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x60,0x60,0x40},
    {0x00,0x60,0x60,0x00,0x60,0x60,0x00,0x00},
    {0x20,0x20,0x20,0x20,0x20,0x00,0x20,0x00},
    {0x70,0x88,0x08,0x10,0x20,0x00,0x20,0x00},
    {0x00,0x00,0x00,0xF8,0x00,0x00,0x00,0x00},
    {0x20,0x20,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x08,0x08,0x10,0x20,0x40,0x80,0x80,0x00},
    {0x10,0x20,0x40,0x40,0x40,0x20,0x10,0x00},
    {0x40,0x20,0x10,0x10,0x10,0x20,0x40,0x00},
    {0x88,0x90,0x10,0x20,0x40,0x48,0x88,0x00},
    {0x00,0x20,0x20,0xF8,0x20,0x20,0x00,0x00},
    {0x10,0x20,0x40,0x80,0x40,0x20,0x10,0x00},
    {0x40,0x20,0x10,0x08,0x10,0x20,0x40,0x00},
    {0x00,0x00,0xF8,0x00,0xF8,0x00,0x00,0x00},
    {0x00,0x88,0x50,0xF8,0x50,0x88,0x00,0x00},
    {0x50,0x50,0xF8,0x50,0xF8,0x50,0x50,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0xF8,0x00},
    {0x50,0x50,0x00,0x00,0x00,0x00,0x00,0x00}
};

#define PETAL_MAX 56

typedef struct {
    float x, y, vx, vy;
    int   size;
    unsigned int color;
} RenderPetal;

static RenderPetal g_petals[PETAL_MAX];
static unsigned int g_petal_seed = 0x9E3779B9u;

static int font_index(char ch)
{
    int i;
    for (i = 0; FONT_CHARS[i] != '\0'; i++) {
        if (FONT_CHARS[i] == ch) {
            return i;
        }
    }
    return -1;
}

static unsigned int petal_rand(void)
{
    unsigned int x = g_petal_seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_petal_seed = x;
    return x;
}

void renderer_text(int x, int y, int scale, unsigned int color, const char *s)
{
    int cx = x;
    int i, r, c, idx;
    if (s == NULL) {
        return;
    }
    if (scale < 1) {
        scale = 1;
    }
    for (i = 0; s[i] != '\0'; i++) {
        char ch = s[i];
        if (ch >= 'a' && ch <= 'z') {
            ch = (char)(ch - 'a' + 'A');
        }
        idx = font_index(ch);
        if (idx >= 0) {
            for (r = 0; r < 8; r++) {
                unsigned char row = FONT_DATA[idx][r];
                for (c = 0; c < 8; c++) {
                    if (row & (0x80 >> c)) {
                        renderer_rect((float)(cx + c * scale),
                                      (float)(y + r * scale),
                                      (float)scale, (float)scale, color);
                    }
                }
            }
        }
        cx += 8 * scale;
    }
}

void renderer_text_shadow(int x, int y, int scale,
                          unsigned int color, const char *s)
{
    renderer_text(x + scale, y + scale, scale, 0xB0000000u, s);
    renderer_text(x, y, scale, color, s);
}

int renderer_text_width(const char *s, int scale)
{
    if (s == NULL) {
        return 0;
    }
    if (scale < 1) {
        scale = 1;
    }
    return (int)strlen(s) * 8 * scale;
}

void renderer_text_center(int y, int scale, unsigned int color, const char *s)
{
    int w = renderer_text_width(s, scale);
    renderer_text((SCREEN_W - w) / 2, y, scale, color, s);
}

void renderer_text_right(int x_right, int y, int scale,
                         unsigned int color, const char *s)
{
    int w = renderer_text_width(s, scale);
    renderer_text(x_right - w, y, scale, color, s);
}

void renderer_text_wrapped(int x, int y, int width, int scale,
                           unsigned int color, const char *s, int max_lines)
{
    char line[128];
    int len;
    int pos = 0;
    int line_index = 0;
    int i;
    int last_space;
    int fill;

    if (s == NULL) {
        return;
    }
    if (scale < 1) {
        scale = 1;
    }
    if (max_lines < 1) {
        max_lines = 1;
    }
    len = (int)strlen(s);

    while (pos < len && line_index < max_lines) {
        fill = 0;
        last_space = -1;
        i = pos;
        while (i < len) {
            if (s[i] == '\n') {
                break;
            }
            if ((fill + 1) * 8 * scale > width) {
                break;
            }
            if (fill < (int)sizeof(line) - 1) {
                line[fill] = s[i];
                fill++;
            }
            if (s[i] == ' ') {
                last_space = fill - 1;
            }
            i++;
        }
        if (i < len && s[i] != '\n' && last_space > 0) {
            fill = last_space;
            i = pos + last_space + 1;
        } else if (i < len && s[i] == '\n') {
            i++;
        }
        line[fill] = '\0';
        while (fill > 0 && line[fill - 1] == ' ') {
            fill--;
            line[fill] = '\0';
        }
        renderer_text(x, y + line_index * (8 * scale + 4), scale, color, line);
        line_index++;
        pos = i;
        if (pos == i && fill == 0) {
            pos++;
        }
    }
}

void renderer_petals_reset(void)
{
    int i;
    for (i = 0; i < PETAL_MAX; i++) {
        g_petals[i].x = (float)(petal_rand() % SCREEN_W);
        g_petals[i].y = (float)(petal_rand() % SCREEN_H);
        g_petals[i].vx = ((float)(petal_rand() % 100) / 100.0f) * 0.7f - 0.35f;
        g_petals[i].vy = 0.20f + ((float)(petal_rand() % 100) / 100.0f) * 0.95f;
        g_petals[i].size = 1 + (int)(petal_rand() % 3u);
        switch (petal_rand() % 3u) {
            case 0:
                g_petals[i].color = renderer_rgba(201, 162, 39, 200);
                break;
            case 1:
                g_petals[i].color = renderer_rgba(168, 51, 47, 170);
                break;
            default:
                g_petals[i].color = renderer_rgba(232, 228, 216, 130);
                break;
        }
    }
}

void renderer_petals_update(void)
{
    int i;
    for (i = 0; i < PETAL_MAX; i++) {
        g_petals[i].x += g_petals[i].vx;
        g_petals[i].y += g_petals[i].vy;
        if (g_petals[i].y > (float)SCREEN_H) {
            g_petals[i].y = -4.0f;
            g_petals[i].x = (float)(petal_rand() % SCREEN_W);
        }
        if (g_petals[i].x < -4.0f) {
            g_petals[i].x = (float)SCREEN_W;
        }
        if (g_petals[i].x > (float)SCREEN_W) {
            g_petals[i].x = -4.0f;
        }
    }
}

void renderer_petals_draw(void)
{
    int i;
    for (i = 0; i < PETAL_MAX; i++) {
        renderer_rect(g_petals[i].x, g_petals[i].y,
                      (float)g_petals[i].size, (float)g_petals[i].size,
                      g_petals[i].color);
    }
}