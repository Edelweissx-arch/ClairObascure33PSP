/* ============================================================================
 * main.c — ПОШАГОВАЯ ДИАГНОСТИКА загрузки + главный цикл.
 *
 * ЧТО ДЕЛАЕТ:
 *   Перед КАЖДЫМ шагом печатает "STAGE n ... press CROSS" и ждёт Крестик.
 *   После шага печатает "ok". Если на очередном шаге экран гаснет —
 *   виноват именно этот шаг. Номер виден на последней строке.
 *   Когда все шаги пройдены, запускает игру.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/main.c.
 *   На PSP: нажимай КРЕСТИК, чтобы идти по шагам. Смотри, после какого
 *   шага экран станет чёрным.
 *
 * НОМЕРА ШАГОВ:
 *   1 renderer   2 input   3 audio   4 save
 *   5 game_state 6 scenes+sprites    7 main loop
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

/* --- Ожидание Крестика ------------------------------------------------------ */

static void wait_cross(void)
{
    SceCtrlData pad;
    unsigned int prev = 0;
    for (;;) {
        sceCtrlReadBufferPositive(&pad, 1);
        if ((pad.Buttons & PSP_CTRL_CROSS) && !(prev & PSP_CTRL_CROSS)) {
            return;
        }
        prev = pad.Buttons;
        sceDisplayWaitVblankStart();
    }
}

static void announce(int n, const char *name)
{
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  STAGE %d : %s\n", n, name);
    pspDebugScreenPrintf("  >>> press CROSS to run <<<\n");
    wait_cross();
}

static void done(int n)
{
    pspDebugScreenPrintf("  stage %d ok\n", n);
}

/* --- Обработчик исключений ------------------------------------------------- */

static void crash_handler(void *regs)
{
    (void)regs;
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  !! EXCEPTION at stage %d, frames %d !!\n",
                         g_boot_stage, g_frames_drawn);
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

    pspDebugScreenInit();
    pspDebugScreenSetBackColor(0x00000000);
    pspDebugScreenSetTextColor(0x00FFFFFF);
    pspDebugScreenClear();
    pspDebugScreenPrintf("\n");
    pspDebugScreenPrintf("  CLAIR OBSCUR PSP - STEP BOOT\n");
    pspDebugScreenPrintf("  press CROSS at each step\n");
    pspDebugScreenPrintf("  if screen goes black, note last STAGE number\n");

    pspDebugInstallErrorHandler(crash_handler);
    setup_exit_callback();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    announce(1, "renderer_init (GU + VRAM)");
    g_boot_stage = 1;
    renderer_init();
    done(1);

    announce(2, "input_handler_init");
    g_boot_stage = 2;
    input_handler_init();
    done(2);

    announce(3, "audio_manager_init (sound thread)");
    g_boot_stage = 3;
    audio_manager_init();
    done(3);

    announce(4, "save_system_init");
    g_boot_stage = 4;
    save_system_init();
    done(4);

    announce(5, "game_state_init");
    g_boot_stage = 5;
    game_state_init();
    done(5);

    announce(6, "scene_manager_init (sprites to VRAM)");
    g_boot_stage = 6;
    scene_manager_init();
    done(6);

    announce(7, "enter main loop");
    g_boot_stage = 7;
    pspDebugScreenPrintf("\n  ALL STAGES PASSED - starting game\n");
    sceKernelDelayThread(1000000);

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
