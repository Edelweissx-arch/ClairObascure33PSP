/* ============================================================================
 * input_handler.c — обработка всех кнопок и стика PSP.
 *
 * ЧТО ДЕЛАЕТ:
 *   Читает контроллер через sceCtrlReadBufferPositive в аналоговом режиме.
 *   Вычисляет фронты нажатия и отпускания, ведёт счётчик удержания для
 *   автоповтора в меню, хранит точное время нажатия каждой кнопки в тиках RTC.
 *   Метки времени нужны боевой системе: окно парирования 0.3 секунды.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/input/. Зависимостей от других модулей проекта нет.
 *   input_handler_update() вызывается один раз за кадр до всей логики.
 * ==========================================================================*/

#include <pspkernel.h>
#include <pspctrl.h>
#include <psprtc.h>
#include <string.h>
#include "input_handler.h"

static InputState g_input;
static unsigned char g_hold[INPUT_BIT_COUNT];
static u64 g_press_tick[INPUT_BIT_COUNT];
static u64 g_tick_res = 1000000u;
static int g_ready = 0;

typedef struct {
    unsigned int mask;
    const char  *name;
} InputName;

static const InputName BUTTON_NAMES[] = {
    { PSP_CTRL_SELECT,   "SELECT" },
    { PSP_CTRL_START,    "START" },
    { PSP_CTRL_UP,       "UP" },
    { PSP_CTRL_RIGHT,    "RIGHT" },
    { PSP_CTRL_DOWN,     "DOWN" },
    { PSP_CTRL_LEFT,     "LEFT" },
    { PSP_CTRL_LTRIGGER, "L" },
    { PSP_CTRL_RTRIGGER, "R" },
    { PSP_CTRL_TRIANGLE, "TRIANGLE" },
    { PSP_CTRL_CIRCLE,   "CIRCLE" },
    { PSP_CTRL_CROSS,    "CROSS" },
    { PSP_CTRL_SQUARE,   "SQUARE" },
    { PSP_CTRL_HOME,     "HOME" },
    { PSP_CTRL_HOLD,     "HOLD" },
    { PSP_CTRL_NOTE,     "NOTE" },
    { PSP_CTRL_SCREEN,   "SCREEN" },
    { PSP_CTRL_VOLUP,    "VOLUME UP" },
    { PSP_CTRL_VOLDOWN,  "VOLUME DOWN" }
};

#define BUTTON_NAME_COUNT ((int)(sizeof(BUTTON_NAMES) / sizeof(InputName)))

static int input_first_bit(unsigned int mask)
{
    int i;
    for (i = 0; i < INPUT_BIT_COUNT; i++) {
        if (mask & (1u << i)) {
            return i;
        }
    }
    return -1;
}

void input_handler_init(void)
{
    int i;
    u64 res;

    memset(&g_input, 0, sizeof(g_input));
    for (i = 0; i < INPUT_BIT_COUNT; i++) {
        g_hold[i] = 0;
        g_press_tick[i] = 0u;
    }
    g_input.confirm_circle = 0;
    g_input.repeat_delay = INPUT_REPEAT_DELAY;
    g_input.repeat_step = INPUT_REPEAT_STEP;
    g_input.deadzone = INPUT_DEADZONE_DEF;

    res = sceRtcGetTickResolution();
    if (res > 0u) {
        g_tick_res = res;
    } else {
        g_tick_res = 1000000u;
    }

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    g_ready = 1;
}

void input_handler_shutdown(void)
{
    g_ready = 0;
}

void input_clear(void)
{
    int i;
    g_input.buttons = 0u;
    g_input.pressed = 0u;
    g_input.released = 0u;
    g_input.analog_x = 0;
    g_input.analog_y = 0;
    for (i = 0; i < INPUT_BIT_COUNT; i++) {
        g_hold[i] = 0;
    }
}

void input_handler_update(void)
{
    SceCtrlData pad;
    unsigned int now;
    unsigned int prev;
    unsigned int down;
    unsigned int up;
    u64 tick;
    int i;
    int ax;
    int ay;

    if (!g_ready) {
        return;
    }

    memset(&pad, 0, sizeof(pad));
    sceCtrlReadBufferPositive(&pad, 1);

    prev = g_input.buttons;
    now = pad.Buttons;
    down = now & ~prev;
    up = prev & ~now;

    g_input.buttons = now;
    g_input.pressed = down;
    g_input.released = up;

    if (down != 0u) {
        sceRtcGetCurrentTick(&tick);
    } else {
        tick = 0u;
    }

    for (i = 0; i < INPUT_BIT_COUNT; i++) {
        unsigned int bit = (1u << i);
        if (now & bit) {
            if (g_hold[i] < 255) {
                g_hold[i]++;
            }
        } else {
            g_hold[i] = 0;
        }
        if (down & bit) {
            g_press_tick[i] = tick;
        }
    }

    ax = (int)pad.Lx - 128;
    ay = (int)pad.Ly - 128;
    if (ax > -g_input.deadzone && ax < g_input.deadzone) {
        ax = 0;
    }
    if (ay > -g_input.deadzone && ay < g_input.deadzone) {
        ay = 0;
    }
    if (ax > 127) { ax = 127; }
    if (ax < -128) { ax = -128; }
    if (ay > 127) { ay = 127; }
    if (ay < -128) { ay = -128; }
    g_input.analog_x = ax;
    g_input.analog_y = ay;
}

unsigned int input_buttons(void)
{
    return g_input.buttons;
}

unsigned int input_pressed_bits(void)
{
    return g_input.pressed;
}

unsigned int input_released_bits(void)
{
    return g_input.released;
}

int input_held(unsigned int mask)
{
    return ((g_input.buttons & mask) != 0u) ? 1 : 0;
}

int input_pressed(unsigned int mask)
{
    return ((g_input.pressed & mask) != 0u) ? 1 : 0;
}

int input_released(unsigned int mask)
{
    return ((g_input.released & mask) != 0u) ? 1 : 0;
}

int input_repeat(unsigned int mask)
{
    int i;
    int delay = g_input.repeat_delay;
    int step = g_input.repeat_step;

    if (step < 1) {
        step = 1;
    }
    if (delay < 1) {
        delay = 1;
    }
    for (i = 0; i < INPUT_BIT_COUNT; i++) {
        unsigned int bit = (1u << i);
        if (!(mask & bit)) {
            continue;
        }
        if (g_input.pressed & bit) {
            return 1;
        }
        if ((int)g_hold[i] >= delay) {
            int over = (int)g_hold[i] - delay;
            if ((over % step) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

int input_any_pressed(void)
{
    return (g_input.pressed != 0u) ? 1 : 0;
}

int input_analog_x(void)
{
    return g_input.analog_x;
}

int input_analog_y(void)
{
    return g_input.analog_y;
}

int input_direction(void)
{
    if (input_held(PSP_CTRL_UP) || g_input.analog_y < -60) {
        return INPUT_DIR_UP;
    }
    if (input_held(PSP_CTRL_DOWN) || g_input.analog_y > 60) {
        return INPUT_DIR_DOWN;
    }
    if (input_held(PSP_CTRL_LEFT) || g_input.analog_x < -60) {
        return INPUT_DIR_LEFT;
    }
    if (input_held(PSP_CTRL_RIGHT) || g_input.analog_x > 60) {
        return INPUT_DIR_RIGHT;
    }
    return INPUT_DIR_NONE;
}

void input_set_repeat(int delay, int step)
{
    if (delay < 1) { delay = 1; }
    if (step < 1) { step = 1; }
    if (delay > 120) { delay = 120; }
    if (step > 60) { step = 60; }
    g_input.repeat_delay = delay;
    g_input.repeat_step = step;
}

void input_set_deadzone(int value)
{
    if (value < 0) { value = 0; }
    if (value > 100) { value = 100; }
    g_input.deadzone = value;
}

void input_set_confirm_circle(int enable)
{
    g_input.confirm_circle = enable ? 1 : 0;
}

unsigned int input_confirm_mask(void)
{
    return g_input.confirm_circle ? PSP_CTRL_CIRCLE : PSP_CTRL_CROSS;
}

unsigned int input_cancel_mask(void)
{
    return g_input.confirm_circle ? PSP_CTRL_CROSS : PSP_CTRL_CIRCLE;
}

int input_confirm_pressed(void)
{
    return input_pressed(input_confirm_mask());
}

int input_cancel_pressed(void)
{
    return input_pressed(input_cancel_mask());
}

float input_time_since(unsigned int mask)
{
    int bit;
    u64 now;
    u64 then;
    u64 delta;

    bit = input_first_bit(mask);
    if (bit < 0) {
        return 9999.0f;
    }
    then = g_press_tick[bit];
    if (then == 0u) {
        return 9999.0f;
    }
    if (sceRtcGetCurrentTick(&now) < 0) {
        return 9999.0f;
    }
    if (now < then) {
        return 0.0f;
    }
    delta = now - then;
    return (float)((double)delta / (double)g_tick_res);
}

int input_pressed_within(unsigned int mask, float seconds)
{
    if (seconds <= 0.0f) {
        return 0;
    }
    if (input_time_since(mask) <= seconds) {
        return 1;
    }
    return 0;
}

const char *input_button_name(unsigned int mask)
{
    int i;
    for (i = 0; i < BUTTON_NAME_COUNT; i++) {
        if (BUTTON_NAMES[i].mask == mask) {
            return BUTTON_NAMES[i].name;
        }
    }
    return "BUTTON";
}

const InputState *input_state(void)
{
    return &g_input;
}