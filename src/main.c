/* ============================================================================
 * main.c — точка входа и главный цикл игры.
 *
 * ЧТО ДЕЛАЕТ:
 *   Регистрирует модуль, ставит обработчик исключений через
 *   pspDebugInstallErrorHandler (правильное имя API в этом SDK).
 *   При падении выводит на экран номер этапа, на котором произошёл крах, —
 *   это позволяет точно найти виновника на реальном железе.
 *   Затем поднимает подсистемы и крутит игровой цикл.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/main.c. Собирается командой make из корня проекта.
 *   Heap 16 МБ — пользовательский раздел PSP около 24 МБ.
 *
 * НОМЕРА ЭТАПОВ ДЛЯ ДИАГНОСТИКИ:
 *   1 renderer   2 input   3 audio   4 save
 *   5 game_state 6 scene_manager     7 главный цикл
 *   8 первый кадр отрисован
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

/* --- Экранное сообщение об исключении ------------------------------------- */

static void crash_handler(void *regs)
{
    (void)regs;
    pspDebugScreenInit();
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  CLAIR OBSCUR PSP - EXCEPTION\n\n");
    pspDebugScreenPrintf("  boot stage : %d\n", g_boot_stage);
    pspDebugScreenPrintf("  frames     : %d\n", g_frames_drawn);
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  1 renderer   2 input   3 audio\n");
    pspDebugScreenPrintf("  4 save       5 state   6 scenes\n");
    pspDebugScreenPrintf("  7 loop       8 first frame\n");
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  Photograph this screen and report it.\n");
    pspDebugScreenPrintf("  Press HOME to exit.\n");
    while (1) {
        sceKernelDelayThread(1000000);
    }
}

/* --- Корректный выход по кнопке HOME -------------------------------------- */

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

    pspDebugInstallErrorHandler(crash_handler);

    setup_exit_callback();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    g_boot_stage = 1;
    renderer_init();

    g_boot_stage = 2;
    input_handler_init();

    g_boot_stage = 3;
    audio_manager_init();

    g_boot_stage = 4;
    save_system_init();

    g_boot_stage = 5;
    game_state_init();

    g_boot_stage = 6;
    scene_manager_init();

    g_boot_stage = 7;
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
