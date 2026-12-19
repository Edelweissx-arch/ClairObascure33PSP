/* ============================================================================
 * main.c — точка входа, журнал загрузки и главный цикл.
 *
 * ЧТО ДЕЛАЕТ:
 *   1. Сразу выводит текстовый журнал загрузки через pspDebugScreen.
 *      Если игра упадёт на раннем этапе, журнал останется на экране и
 *      покажет последнюю выполненную строку — это и есть диагноз.
 *   2. Поднимает подсистемы по одной, логируя каждую.
 *   3. Передаёт управление GU-рендереру и крутит игровой цикл.
 *   4. При исключении печатает номер этапа и счётчик кадров.
 *
 * КАК ЧИТАТЬ ДИАГНОСТИКУ НА PSP:
 *   Журнал остановился на строке X  ->  краш в модуле, который идёт после X.
 *   Журнал дошёл до "ENTER MAIN LOOP", потом чёрный экран -> краш в кадре/GU.
 *   Появился экран EXCEPTION -> смотри boot stage и frames.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/main.c. Heap 16 МБ под пользовательский раздел PSP.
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

#include "game/game_state.h"
#include "game/scene_manager.h"
#include "graphics/renderer.h"
#include "audio/audio_manager.h"
#include "input/input_handler.h"
#include "save/save_system.h"

PSP_MODULE_INFO("ClairObscur33", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(256);
PSP_HEAP_SIZE_KB(16 * 1024);

static volatile int g_exit_request = 0;
static volatile int g_boot_stage = 0;
static volatile int g_frames_drawn = 0;

/* Печать строки журнала загрузки. */
static void bootlog(const char *msg)
{
    pspDebugScreenPrintf("  [ok] %s\n", msg);
}

/* --- Обработчик исключений ------------------------------------------------- */

static void crash_handler(void *regs)
{
    (void)regs;
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  !! EXCEPTION !!\n");
    pspDebugScreenPrintf("  boot stage : %d\n", g_boot_stage);
    pspDebugScreenPrintf("  frames     : %d\n", g_frames_drawn);
    pspDebugScreenPrintf("  Photograph this screen.\n");
    while (1) {
        sceKernelDelayThread(1000000);
    }
}

/* --- Выход по HOME ---------------------------------------------------------- */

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

/* --- Главный цикл ---------------------------------------------------------- */

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;

    /* Журнал загрузки ДО любой графики. Виден даже если GU упадёт. */
    pspDebugScreenInit();
    pspDebugScreenSetBackColor(0x00000000);
    pspDebugScreenSetTextColor(0x00FFFFFF);
    pspDebugScreenClear();
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  CLAIR OBSCUR PSP - BOOT LOG\n");
    pspDebugScreenPrintf("  ---------------------------\n");

    pspDebugInstallErrorHandler(crash_handler);
    bootlog("error handler");

    setup_exit_callback();
    bootlog("exit callback");

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    bootlog("control");

    g_boot_stage = 1;
    bootlog("renderer init ...");
    renderer_init();
    bootlog("renderer");

    g_boot_stage = 2;
    input_handler_init();
    bootlog("input");

    g_boot_stage = 3;
    audio_manager_init();
    bootlog("audio");

    g_boot_stage = 4;
    save_system_init();
    bootlog("save");

    g_boot_stage = 5;
    game_state_init();
    bootlog("game state");

    g_boot_stage = 6;
    bootlog("scene manager + sprites ...");
    scene_manager_init();
    bootlog("scene manager");

    g_boot_stage = 7;
    bootlog("ENTER MAIN LOOP");
    pspDebugScreenPrintf("\n  starting in 2 sec...\n");
    sceKernelDelayThread(2000000);

    while (!g_exit_request) {
        input_handler_update();
        scene_manager_update();
        renderer_begin_frame();
        scene_manager_render();
        renderer_end_frame();
        g_frames_drawn++;
        if (g_frames_drawn == 1) { g_boot_stage = 8; }
    }

    audio_manager_shutdown();
    renderer_shutdown();
    sceKernelExitGame();
    return 0;
}
