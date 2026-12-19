/* ============================================================================
 * main.c — точка входа и главный цикл игры.
 *
 * ЧТО ДЕЛАЕТ:
 *   Регистрирует модуль, ставит обработчик исключений (чтобы краш на железе
 *   показывал текст, а не чёрный экран), поднимает все подсистемы в правильном
 *   порядке и крутит игровой цикл: ввод -> логика сцен -> отрисовка.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/main.c. Собирается командой make из корня проекта.
 *   Heap уменьшен до 16 МБ — пользовательский раздел PSP около 24 МБ.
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

    /* При падении покажет регистры и код исключения вместо чёрного экрана. */
    pspDebugScreenInstallErrorHandler();

    setup_exit_callback();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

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
    }

    audio_manager_shutdown();
    renderer_shutdown();
    sceKernelExitGame();
    return 0;
}
