/* ============================================================================
 * renderer.h — интерфейс рендерера PSP GU.
 *
 * ЧТО ТУТ:
 *   Константы экрана и раскладка видеопамяти (2 МБ), структура вершины,
 *   примитивы (прямоугольник, градиент, линия, рамка), текстурированные
 *   квады, загрузка изображений в VRAM, текстовый вывод и экранные эффекты.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   renderer_init() один раз. Каждый кадр:
 *     renderer_begin_frame(); ...рисование...; renderer_end_frame();
 *   Загрузку текстур (renderer_upload_image) делать МЕЖДУ кадрами.
 * ==========================================================================*/

#ifndef CO_RENDERER_H
#define CO_RENDERER_H

#define SCREEN_W            480
#define SCREEN_H            272
#define RENDER_BUF_WIDTH    512

#define RENDER_LIST_SIZE    8192
#define RENDER_MAX_VERTS    4096

/* Раскладка VRAM: два цветовых буфера 5650, буфер глубины, три атласа. */
#define VRAM_DRAW_OFFSET    0
#define VRAM_DISP_OFFSET    (512 * 272 * 2)
#define VRAM_DEPTH_OFFSET   (512 * 272 * 4)
#define VRAM_SPRITE_OFFSET  (512 * 272 * 6)
#define VRAM_TILE_OFFSET    (VRAM_SPRITE_OFFSET + 512 * 256 * 4)
#define VRAM_FX_OFFSET      (VRAM_TILE_OFFSET + 256 * 256 * 4)
#define VRAM_USED_TOTAL     (VRAM_FX_OFFSET + 256 * 256 * 4)

#define SPRITE_ATLAS_W      512
#define SPRITE_ATLAS_H      256
#define TILE_ATLAS_W        256
#define TILE_ATLAS_H        256
#define FX_ATLAS_W          256
#define FX_ATLAS_H          256

typedef struct {
    float        u, v;
    unsigned int color;
    float        x, y, z;
} RenderVertex;

void renderer_init(void);
void renderer_shutdown(void);
int  renderer_is_ready(void);

void renderer_begin_frame(void);
void renderer_end_frame(void);
void renderer_flush(void);

void renderer_clear(unsigned int color);
void renderer_rect(float x, float y, float w, float h, unsigned int color);
void renderer_rect_outline(float x, float y, float w, float h,
                           float thickness, unsigned int color);
void renderer_gradient_v(float x, float y, float w, float h,
                         unsigned int top, unsigned int bottom);
void renderer_line(float x0, float y0, float x1, float y1,
                   float thickness, unsigned int color);

void renderer_set_clip(int x, int y, int w, int h);
void renderer_reset_clip(void);

void renderer_texture_begin(unsigned int vram_offset, int w, int h);
void renderer_texture_end(void);
void renderer_textured_rect(float x, float y, float w, float h,
                            float u0, float v0, float u1, float v1,
                            unsigned int color, int flip_h);
void renderer_upload_image(unsigned int vram_offset, int atlas_w,
                           int dx, int dy, int w, int h,
                           const unsigned int *pixels);

unsigned int renderer_rgba(int r, int g, int b, int a);
unsigned int renderer_mix(unsigned int a, unsigned int b, int t);

void renderer_fade(float amount);
void renderer_flash(unsigned int color, float amount);
void renderer_vignette(int strength);

void renderer_petals_reset(void);
void renderer_petals_update(void);
void renderer_petals_draw(void);

/* Текстовый вывод и эффекты реализованы в renderer_part2.c. */
void renderer_text(int x, int y, int scale, unsigned int color, const char *s);
void renderer_text_shadow(int x, int y, int scale,
                          unsigned int color, const char *s);
void renderer_text_center(int y, int scale, unsigned int color, const char *s);
void renderer_text_right(int x_right, int y, int scale,
                         unsigned int color, const char *s);
int  renderer_text_width(const char *s, int scale);
void renderer_text_wrapped(int x, int y, int width, int scale,
                           unsigned int color, const char *s, int max_lines);

#endif