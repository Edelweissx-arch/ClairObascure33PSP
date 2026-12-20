/* ============================================================================
 * renderer.c — ядро рендерера PSP GU. ФИНАЛЬНОЕ ИСПРАВЛЕНИЕ ДЖИТТЕРА.
 *
 * ПРИЧИНА АРТЕФАКТОВ:
 *   sceGuDrawArray ссылается на массив вершин, GE читает его отложенно.
 *   Раньше все flush'и кадра использовали один и тот же буфер, и после
 *   перезаписи уже отправленные примитивы читали чужие данные -> большие
 *   цветные прямоугольники поверх сцены, разные каждый кадр.
 *
 * РЕШЕНИЕ:
 *   Арена вершин с последовательным выделением. Каждый flush отправляет
 *   собственный срез, который до конца кадра НИКТО не перезаписывает.
 *   Указатель арены сбрасывается только в begin_frame.
 * ==========================================================================*/

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <string.h>
#include "renderer.h"

#define VRAM_CPU_UNCACHED 0x44000000u
#define VRAM_GPU_BASE     0x04000000u

#define ARENA_VERTS       32768
#define BATCH_VERTS       2048

static unsigned int __attribute__((aligned(16))) g_gu_list[RENDER_LIST_SIZE];
static RenderVertex __attribute__((aligned(16))) g_arena[ARENA_VERTS];

static int g_arena_used = 0;
static int g_batch_start = 0;
static int g_batch_count = 0;
static int g_in_frame = 0;
static int g_tex_active = 0;
static unsigned int g_tex_offset = VRAM_SPRITE_OFFSET;
static int g_tex_w = SPRITE_ATLAS_W;
static int g_tex_h = SPRITE_ATLAS_H;
static int g_ready = 0;

unsigned int renderer_rgba(int r, int g, int b, int a)
{
    if (r < 0) { r = 0; }
    if (r > 255) { r = 255; }
    if (g < 0) { g = 0; }
    if (g > 255) { g = 255; }
    if (b < 0) { b = 0; }
    if (b > 255) { b = 255; }
    if (a < 0) { a = 0; }
    if (a > 255) { a = 255; }
    return (((unsigned int)a) << 24) | (((unsigned int)r) << 16) |
           (((unsigned int)g) << 8) | ((unsigned int)b);
}

static unsigned int to_gu(unsigned int c)
{
    return (c & 0xFF00FF00u) |
           ((c & 0x00FF0000u) >> 16) |
           ((c & 0x000000FFu) << 16);
}

unsigned int renderer_mix(unsigned int a, unsigned int b, int t)
{
    int ar, ag, ab, aa;
    int br, bg, bb, ba;
    if (t < 0) { t = 0; }
    if (t > 255) { t = 255; }
    aa = (int)((a >> 24) & 0xFFu);
    ar = (int)((a >> 16) & 0xFFu);
    ag = (int)((a >> 8) & 0xFFu);
    ab = (int)(a & 0xFFu);
    ba = (int)((b >> 24) & 0xFFu);
    br = (int)((b >> 16) & 0xFFu);
    bg = (int)((b >> 8) & 0xFFu);
    bb = (int)(b & 0xFFu);
    return renderer_rgba((ar * (255 - t) + br * t) / 255,
                         (ag * (255 - t) + bg * t) / 255,
                         (ab * (255 - t) + bb * t) / 255,
                         (aa * (255 - t) + ba * t) / 255);
}

void renderer_flush(void)
{
    unsigned int bytes;
    if (g_batch_count <= 0) { return; }
    bytes = (unsigned int)(g_batch_count * (int)sizeof(RenderVertex));
    sceKernelDcacheWritebackRange(&g_arena[g_batch_start], bytes);
    sceGuDrawArray(GU_SPRITES,
                   GU_TEXTURE_32BITF | GU_COLOR_8888 |
                   GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                   g_batch_count, NULL, &g_arena[g_batch_start]);
    g_batch_start = g_arena_used;
    g_batch_count = 0;
}

static void renderer_push(float x, float y, float w, float h,
                          float u0, float v0, float u1, float v1,
                          unsigned int color)
{
    RenderVertex *a;
    RenderVertex *b;
    unsigned int gu;

    if (g_batch_count + 2 > BATCH_VERTS) { renderer_flush(); }
    if (g_arena_used + 2 > ARENA_VERTS) { return; }

    gu = to_gu(color);
    a = &g_arena[g_arena_used];
    b = &g_arena[g_arena_used + 1];
    a->u = u0; a->v = v0; a->color = gu;
    a->x = x;     a->y = y;     a->z = 0.0f;
    b->u = u1; b->v = v1; b->color = gu;
    b->x = x + w; b->y = y + h; b->z = 0.0f;
    g_arena_used += 2;
    g_batch_count += 2;
}

static void renderer_apply_texture(void)
{
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, g_tex_w, g_tex_h, g_tex_w,
                  (void *)(VRAM_GPU_BASE + g_tex_offset));
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
    sceGuAlphaFunc(GU_GREATER, 0, 0xFF);
    sceGuEnable(GU_ALPHA_TEST);
    g_tex_active = 1;
}

void renderer_texture_begin(unsigned int vram_offset, int w, int h)
{
    if (!g_ready || !g_in_frame) { return; }
    renderer_flush();
    g_tex_offset = vram_offset;
    g_tex_w = w;
    g_tex_h = h;
    renderer_apply_texture();
}

void renderer_texture_end(void)
{
    if (!g_ready || !g_in_frame) { return; }
    renderer_flush();
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_ALPHA_TEST);
    g_tex_active = 0;
}

static void renderer_ensure_plain(void)
{
    if (g_tex_active) { renderer_texture_end(); }
}

static void renderer_ensure_texture(void)
{
    if (!g_tex_active) {
        renderer_flush();
        renderer_apply_texture();
    }
}

void renderer_rect(float x, float y, float w, float h, unsigned int color)
{
    if (!g_ready || !g_in_frame) { return; }
    if (w <= 0.0f || h <= 0.0f) { return; }
    renderer_ensure_plain();
    renderer_push(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void renderer_rect_outline(float x, float y, float w, float h,
                           float thickness, unsigned int color)
{
    if (thickness < 1.0f) { thickness = 1.0f; }
    renderer_rect(x, y, w, thickness, color);
    renderer_rect(x, y + h - thickness, w, thickness, color);
    renderer_rect(x, y, thickness, h, color);
    renderer_rect(x + w - thickness, y, thickness, h, color);
}

void renderer_gradient_v(float x, float y, float w, float h,
                         unsigned int top, unsigned int bottom)
{
    int bands = 34;
    int i;
    float bh = h / (float)bands;
    for (i = 0; i < bands; i++) {
        int t = (i * 255) / (bands - 1);
        renderer_rect(x, y + bh * (float)i, w, bh + 1.0f,
                      renderer_mix(top, bottom, t));
    }
}

void renderer_line(float x0, float y0, float x1, float y1,
                   float thickness, unsigned int color)
{
    float dx = x1 - x0;
    float dy = y1 - y0;
    float adx = (dx < 0.0f) ? -dx : dx;
    float ady = (dy < 0.0f) ? -dy : dy;
    int steps = (int)((adx > ady) ? adx : ady);
    int i;
    if (thickness < 1.0f) { thickness = 1.0f; }
    if (steps < 1) { steps = 1; }
    if (steps > 512) { steps = 512; }
    for (i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        renderer_rect(x0 + dx * t, y0 + dy * t, thickness, thickness, color);
    }
}

void renderer_textured_rect(float x, float y, float w, float h,
                            float u0, float v0, float u1, float v1,
                            unsigned int color, int flip_h)
{
    float t;
    if (!g_ready || !g_in_frame) { return; }
    if (w <= 0.0f || h <= 0.0f) { return; }
    renderer_ensure_texture();
    if (flip_h) { t = u0; u0 = u1; u1 = t; }
    renderer_push(x, y, w, h, u0, v0, u1, v1, color);
}

void renderer_set_clip(int x, int y, int w, int h)
{
    if (!g_ready || !g_in_frame) { return; }
    renderer_flush();
    if (x < 0) { x = 0; }
    if (y < 0) { y = 0; }
    if (x + w > SCREEN_W) { w = SCREEN_W - x; }
    if (y + h > SCREEN_H) { h = SCREEN_H - y; }
    if (w < 1) { w = 1; }
    if (h < 1) { h = 1; }
    sceGuScissor(x, y, x + w, y + h);
}

void renderer_reset_clip(void)
{
    if (!g_ready || !g_in_frame) { return; }
    renderer_flush();
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
}

void renderer_clear(unsigned int color)
{
    if (!g_ready || !g_in_frame) { return; }
    renderer_flush();
    sceGuClearColor(to_gu(color));
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
}

void renderer_upload_image(unsigned int vram_offset, int atlas_w,
                           int dx, int dy, int w, int h,
                           const unsigned int *pixels)
{
    volatile unsigned int *base;
    const unsigned int *src;
    int y, x;

    if (!g_ready) { return; }
    if (pixels == NULL || w <= 0 || h <= 0) { return; }
    if (dx < 0 || dy < 0) { return; }
    if (dx + w > atlas_w) { return; }

    base = (volatile unsigned int *)(VRAM_CPU_UNCACHED + vram_offset);
    for (y = 0; y < h; y++) {
        volatile unsigned int *row =
            base + (unsigned int)((dy + y) * atlas_w + dx);
        src = pixels + (unsigned int)(y * w);
        for (x = 0; x < w; x++) { row[x] = src[x]; }
    }
}

void renderer_fade(float amount)
{
    int a;
    if (amount <= 0.0f) { return; }
    if (amount > 1.0f) { amount = 1.0f; }
    a = (int)(amount * 255.0f);
    renderer_rect(0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H,
                  renderer_rgba(0, 0, 0, a));
}

void renderer_flash(unsigned int color, float amount)
{
    int a;
    int r = (int)((color >> 16) & 0xFFu);
    int g = (int)((color >> 8) & 0xFFu);
    int b = (int)(color & 0xFFu);
    if (amount <= 0.0f) { return; }
    if (amount > 1.0f) { amount = 1.0f; }
    a = (int)(((float)((color >> 24) & 0xFFu)) * amount);
    renderer_rect(0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H,
                  renderer_rgba(r, g, b, a));
}

void renderer_vignette(int strength)
{
    int i;
    if (strength <= 0) { return; }
    if (strength > 200) { strength = 200; }
    for (i = 0; i < 8; i++) {
        int a = (strength * (8 - i)) / 8;
        unsigned int c = renderer_rgba(0, 0, 0, a);
        float t = (float)i;
        renderer_rect(0.0f, t, (float)SCREEN_W, 1.0f, c);
        renderer_rect(0.0f, (float)SCREEN_H - 1.0f - t, (float)SCREEN_W, 1.0f, c);
        renderer_rect(t, 0.0f, 1.0f, (float)SCREEN_H, c);
        renderer_rect((float)SCREEN_W - 1.0f - t, 0.0f, 1.0f, (float)SCREEN_H, c);
    }
}

void renderer_init(void)
{
    if (g_ready) { return; }
    g_arena_used = 0;
    g_batch_start = 0;
    g_batch_count = 0;
    g_tex_active = 0;
    g_in_frame = 0;
    memset(g_arena, 0, sizeof(g_arena));
    memset(g_gu_list, 0, sizeof(g_gu_list));

    sceGuInit();
    sceGuStart(GU_DIRECT, g_gu_list);
    sceGuDrawBuffer(GU_PSM_5650, (void *)VRAM_DRAW_OFFSET, RENDER_BUF_WIDTH);
    sceGuDispBuffer(SCREEN_W, SCREEN_H,
                    (void *)VRAM_DISP_OFFSET, RENDER_BUF_WIDTH);
    sceGuDepthBuffer((void *)VRAM_DEPTH_OFFSET, RENDER_BUF_WIDTH);
    sceGuOffset(2048 - (SCREEN_W / 2), 2048 - (SCREEN_H / 2));
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuDepthRange(65535, 0);
    sceGuClearDepth(0);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuShadeModel(GU_FLAT);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceKernelDcacheWritebackRange(g_gu_list, sizeof(g_gu_list));
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    g_ready = 1;
}

void renderer_begin_frame(void)
{
    if (!g_ready) { return; }
    g_in_frame = 1;
    g_arena_used = 0;
    g_batch_start = 0;
    g_batch_count = 0;
    g_tex_active = 0;
    sceGuStart(GU_DIRECT, g_gu_list);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuClearColor(0xFF000000);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
}

void renderer_end_frame(void)
{
    if (!g_ready || !g_in_frame) { return; }
    renderer_flush();
    sceKernelDcacheWritebackRange(g_gu_list, sizeof(g_gu_list));
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
    g_in_frame = 0;
    g_tex_active = 0;
}

int renderer_is_ready(void)
{
    return g_ready;
}

void renderer_shutdown(void)
{
    if (!g_ready) { return; }
    g_ready = 0;
    g_in_frame = 0;
    sceGuTerm();
}
