/* ============================================================================
 * main.c — точка входа и главный цикл игры Clair Obscur: Expedition 33 (PSP).
 *
 * ЧТО ДЕЛАЕТ ЭТОТ ФАЙЛ:
 *   1. Регистрирует модуль PSP и настраивает память (heap 20 МБ).
 *   2. Создаёт поток обратного вызова выхода (кнопка HOME корректно закрывает игру).
 *   3. Инициализирует графический процессор GU (480x272, буферы в VRAM).
 *   4. Рисует автономный загрузочный экран: градиент, лепестки краски,
 *      пиксельный шрифт 8x8, счётчик FPS. Это проверка, что тулчейн работает.
 *   5. Когда определён макрос CO_MODULES_READY (включается на этапе 10),
 *      вместо загрузочного экрана работает настоящий игровой цикл через
 *      модули renderer / input_handler / scene_manager.
 *
 * КАК ИСПОЛЬЗОВАТЬ:
 *   Файл кладётся в src/main.c. Собирается командой make из корня проекта.
 *   Ничего править вручную не нужно. Переключатель CO_MODULES_READY
 *   включается одной строкой в Makefile после этапа 10.
 *
 * УПРАВЛЕНИЕ В ЗАГРУЗОЧНОМ ЭКРАНЕ:
 *   Cross    — перейти к экрану системной информации
 *   Circle   — назад / выход
 *   Triangle — переключить палитру светотени
 *   Start    — вернуться на титульный экран
 * ==========================================================================*/

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <psprtc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#ifdef CO_MODULES_READY
#include "game/game_state.h"
#include "game/scene_manager.h"
#include "graphics/renderer.h"
#include "audio/audio_manager.h"
#include "input/input_handler.h"
#include "save/save_system.h"
#endif

PSP_MODULE_INFO("ClairObscur33", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(256);
PSP_HEAP_SIZE_KB(20 * 1024);

#define SCR_WIDTH   480
#define SCR_HEIGHT  272
#define BUF_WIDTH   512
#define MAX_VERTS   2048
#define PETAL_COUNT 48
#define GRAD_BANDS  34

#define RGBA(r, g, b, a) \
    ((unsigned int)(((unsigned int)(r) & 0xFFu) | \
                    (((unsigned int)(g) & 0xFFu) << 8) | \
                    (((unsigned int)(b) & 0xFFu) << 16) | \
                    (((unsigned int)(a) & 0xFFu) << 24)))

/* Вершина для GU: текстурные координаты, цвет ABGR, позиция. */
typedef struct {
    float u, v;
    unsigned int color;
    float x, y, z;
} BootVertex;

/* Палитра светотени: верх фона, низ фона, акцент, тень. */
typedef struct {
    int top_r, top_g, top_b;
    int bot_r, bot_g, bot_b;
    unsigned int accent;
    unsigned int dim;
} BootPalette;

static const BootPalette PALETTES[3] = {
    {  27,  42,  74,   8,   9,  14, 0xFF27A2C9u, 0xFF6B7280u },
    {  46,  20,  28,  10,   6,   8, 0xFF2F45A8u, 0xFF7A6A60u },
    {  16,  38,  40,   6,  10,  12, 0xFF3CB39Eu, 0xFF607078u }
};

/* Порядок глифов строго соответствует строке FONT_CHARS ниже. */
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

typedef struct {
    float x, y, vx, vy;
    int size;
    unsigned int color;
} Petal;

static volatile int g_exit_request = 0;
static unsigned int __attribute__((aligned(16))) g_list[8192];
static BootVertex __attribute__((aligned(16))) g_verts[MAX_VERTS];
static int g_vert_count = 0;
static Petal g_petals[PETAL_COUNT];
static int g_palette = 0;
static int g_screen = 0;
static unsigned int g_prev_buttons = 0;
static unsigned int g_frame = 0;
static int g_fps = 0;

/* --- Обратные вызовы выхода ------------------------------------------------ */

static int exit_callback(int arg1, int arg2, void *common)
{
    (void)arg1; (void)arg2; (void)common;
    g_exit_request = 1;
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp)
{
    int cbid;
    (void)args; (void)argp;
    cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    if (cbid >= 0) {
        sceKernelRegisterExitCallback(cbid);
    }
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_exit_callback(void)
{
    int thid = sceKernelCreateThread("exit_thread", callback_thread,
                                     0x11, 0xFA0, 0, NULL);
    if (thid >= 0) {
        sceKernelStartThread(thid, 0, NULL);
    }
}

/* --- Примитивы рисования --------------------------------------------------- */

static void spr_flush(void)
{
    if (g_vert_count <= 0) {
        return;
    }
    sceKernelDcacheWritebackInvalidateRange(g_verts,
        (unsigned int)(g_vert_count * (int)sizeof(BootVertex)));
    sceGuDrawArray(GU_SPRITES,
                   GU_TEXTURE_32BITF | GU_COLOR_8888 |
                   GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                   g_vert_count, NULL, g_verts);
    g_vert_count = 0;
}

static void spr_push(float x, float y, float w, float h, unsigned int color)
{
    BootVertex *a;
    BootVertex *b;
    if (g_vert_count + 2 > MAX_VERTS) {
        spr_flush();
    }
    a = &g_verts[g_vert_count];
    b = &g_verts[g_vert_count + 1];
    a->u = 0.0f; a->v = 0.0f; a->color = color;
    a->x = x;     a->y = y;     a->z = 0.0f;
    b->u = w;     b->v = h;     b->color = color;
    b->x = x + w; b->y = y + h; b->z = 0.0f;
    g_vert_count += 2;
}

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

static void draw_text(int x, int y, int scale, unsigned int color,
                      const char *text)
{
    int cx = x;
    int i, r, c, idx;
    for (i = 0; text[i] != '\0'; i++) {
        char ch = text[i];
        if (ch >= 'a' && ch <= 'z') {
            ch = (char)(ch - 'a' + 'A');
        }
        idx = font_index(ch);
        if (idx >= 0) {
            for (r = 0; r < 8; r++) {
                unsigned char row = FONT_DATA[idx][r];
                for (c = 0; c < 8; c++) {
                    if (row & (0x80 >> c)) {
                        spr_push((float)(cx + c * scale),
                                 (float)(y + r * scale),
                                 (float)scale, (float)scale, color);
                    }
                }
            }
        }
        cx += 8 * scale;
    }
}

static void draw_text_center(int y, int scale, unsigned int color,
                             const char *text)
{
    int w = (int)strlen(text) * 8 * scale;
    draw_text((SCR_WIDTH - w) / 2, y, scale, color, text);
}

/* --- Фоновые эффекты ------------------------------------------------------- */

static void petals_init(void)
{
    int i;
    for (i = 0; i < PETAL_COUNT; i++) {
        g_petals[i].x = (float)(rand() % SCR_WIDTH);
        g_petals[i].y = (float)(rand() % SCR_HEIGHT);
        g_petals[i].vx = ((float)(rand() % 100) / 100.0f) * 0.6f - 0.3f;
        g_petals[i].vy = 0.25f + ((float)(rand() % 100) / 100.0f) * 0.9f;
        g_petals[i].size = 1 + (rand() % 3);
        if ((rand() % 3) == 0) {
            g_petals[i].color = RGBA(201, 162, 39, 200);
        } else if ((rand() % 2) == 0) {
            g_petals[i].color = RGBA(168, 51, 47, 170);
        } else {
            g_petals[i].color = RGBA(232, 228, 216, 130);
        }
    }
}

static void petals_update(void)
{
    int i;
    for (i = 0; i < PETAL_COUNT; i++) {
        g_petals[i].x += g_petals[i].vx;
        g_petals[i].y += g_petals[i].vy;
        if (g_petals[i].y > (float)SCR_HEIGHT) {
            g_petals[i].y = -4.0f;
            g_petals[i].x = (float)(rand() % SCR_WIDTH);
        }
        if (g_petals[i].x < -4.0f) {
            g_petals[i].x = (float)SCR_WIDTH;
        }
        if (g_petals[i].x > (float)SCR_WIDTH) {
            g_petals[i].x = -4.0f;
        }
    }
}

static void draw_background(void)
{
    const BootPalette *p = &PALETTES[g_palette];
    int i;
    for (i = 0; i < GRAD_BANDS; i++) {
        int t = (i * 255) / (GRAD_BANDS - 1);
        int r = (p->top_r * (255 - t) + p->bot_r * t) / 255;
        int g = (p->top_g * (255 - t) + p->bot_g * t) / 255;
        int b = (p->top_b * (255 - t) + p->bot_b * t) / 255;
        spr_push(0.0f, (float)(i * 8), (float)SCR_WIDTH, 8.0f,
                 RGBA(r, g, b, 255));
    }
}

static void draw_petals(void)
{
    int i;
    for (i = 0; i < PETAL_COUNT; i++) {
        spr_push(g_petals[i].x, g_petals[i].y,
                 (float)g_petals[i].size, (float)g_petals[i].size,
                 g_petals[i].color);
    }
}

/* --- Экраны загрузочной оболочки ------------------------------------------- */

static void draw_title_screen(void)
{
    const BootPalette *p = &PALETTES[g_palette];
    draw_background();
    draw_petals();
    spr_push(0.0f, 96.0f, (float)SCR_WIDTH, 1.0f, p->accent);
    draw_text_center(52, 3, p->accent, "CLAIR OBSCUR");
    draw_text_center(84, 2, RGBA(232, 228, 216, 255), "EXPEDITION 33");
    spr_push(0.0f, 112.0f, (float)SCR_WIDTH, 1.0f, p->accent);
    draw_text_center(128, 1, p->dim, "PSP DEMAKE - 2.5D CHIBI PIXEL ART");
    draw_text_center(146, 1, p->dim, "BOOTSTRAP BUILD - STAGE 1");
    if ((g_frame / 30) % 2 == 0) {
        draw_text_center(196, 1, RGBA(232, 228, 216, 255),
                         "PRESS CROSS TO CONTINUE");
    }
    draw_text_center(216, 1, p->dim, "TRIANGLE: PALETTE   CIRCLE: QUIT");
    draw_text(8, 256, 1, p->dim, "480X272  GU READY");
}

static void draw_info_screen(void)
{
    const BootPalette *p = &PALETTES[g_palette];
    char line[80];
    draw_background();
    draw_petals();
    spr_push(16.0f, 24.0f, 448.0f, 224.0f, RGBA(8, 9, 14, 210));
    spr_push(16.0f, 24.0f, 448.0f, 1.0f, p->accent);
    spr_push(16.0f, 247.0f, 448.0f, 1.0f, p->accent);
    draw_text(32, 36, 2, p->accent, "ENGINE STATUS");
    draw_text(32, 68, 1, RGBA(232, 228, 216, 255),
              "RENDERER : PSP GU / 480X272 / VRAM 2MB");
    draw_text(32, 84, 1, RGBA(232, 228, 216, 255),
              "CPU      : 333 MHZ   HEAP: 20 MB");
    snprintf(line, sizeof(line), "FPS      : %d", g_fps);
    draw_text(32, 100, 1, RGBA(232, 228, 216, 255), line);
    snprintf(line, sizeof(line), "FRAME    : %u", g_frame);
    draw_text(32, 116, 1, RGBA(232, 228, 216, 255), line);
    snprintf(line, sizeof(line), "PALETTE  : %d / 3", g_palette + 1);
    draw_text(32, 132, 1, RGBA(232, 228, 216, 255), line);
    draw_text(32, 156, 1, p->dim, "MODULES LOADED: NONE (BOOTSTRAP MODE)");
    draw_text(32, 172, 1, p->dim, "BATTLE / WORLD / DIALOG: STAGES 2-9");
    draw_text(32, 196, 1, p->dim, "ALL IN-GAME TEXT IS ENGLISH.");
    draw_text(32, 220, 1, p->accent, "CIRCLE: BACK   START: TITLE");
}

/* --- Инициализация GU ------------------------------------------------------ */

static void boot_gu_init(void)
{
    sceGuInit();
    sceGuStart(GU_DIRECT, g_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT,
                    (void *)(BUF_WIDTH * SCR_HEIGHT * 4), BUF_WIDTH);
    sceGuDepthBuffer((void *)(BUF_WIDTH * SCR_HEIGHT * 8), BUF_WIDTH);
    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuClearDepth(0);
    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

/* --- Главный цикл ---------------------------------------------------------- */

static void boot_frame(unsigned int pressed)
{
    if (pressed & PSP_CTRL_TRIANGLE) {
        g_palette = (g_palette + 1) % 3;
    }
    if (g_screen == 0) {
        if (pressed & PSP_CTRL_CROSS) {
            g_screen = 1;
        }
        if (pressed & PSP_CTRL_CIRCLE) {
            g_exit_request = 1;
        }
    } else {
        if ((pressed & PSP_CTRL_CIRCLE) || (pressed & PSP_CTRL_START)) {
            g_screen = 0;
        }
    }

    petals_update();

    sceGuStart(GU_DIRECT, g_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    g_vert_count = 0;
    if (g_screen == 0) {
        draw_title_screen();
    } else {
        draw_info_screen();
    }
    spr_flush();
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

int main(int argc, char *argv[])
{
    SceCtrlData pad;
    u64 tick_res;
    u64 last_tick;
    u64 now_tick;
    int fps_frames = 0;

    (void)argc; (void)argv;

    setup_exit_callback();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    tick_res = sceRtcGetTickResolution();
    if (tick_res == 0) {
        tick_res = 1000000;
    }
    sceRtcGetCurrentTick(&last_tick);
    srand((unsigned int)last_tick);
    petals_init();

#ifdef CO_MODULES_READY
    renderer_init();
    input_handler_init();
    audio_manager_init();
    save_system_init();
    game_state_init();
    scene_manager_init();

    while (!g_exit_request) {
        input_handler_update();
        scene_manager_update();
        renderer_begin_frame();
        scene_manager_render();
        renderer_end_frame();
        g_frame++;
    }

    sceKernelExitGame();
    return 0;
#else
    boot_gu_init();

    while (!g_exit_request) {
        unsigned int pressed;
        sceCtrlReadBufferPositive(&pad, 1);
        pressed = pad.Buttons & ~g_prev_buttons;
        g_prev_buttons = pad.Buttons;

        boot_frame(pressed);
        g_frame++;
        fps_frames++;

        sceRtcGetCurrentTick(&now_tick);
        if ((now_tick - last_tick) >= tick_res) {
            g_fps = fps_frames;
            fps_frames = 0;
            last_tick = now_tick;
        }
    }

    spr_flush();
    sceGuTerm();
    sceKernelExitGame();
    return 0;
#endif
}