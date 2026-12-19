/* ============================================================================
 * input_handler.h — интерфейс обработки кнопок PSP.
 *
 * ЧТО ТУТ:
 *   Состояние всех кнопок: удержание, нажатие, отпускание, автоповтор для меню,
 *   аналоговый стик с мёртвой зоной, метки времени нажатий для окон парирования.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   input_handler_init() один раз при старте.
 *   input_handler_update() ровно один раз в начале каждого кадра.
 *   Дальше в любом модуле: input_pressed(PSP_CTRL_CROSS), input_repeat(...).
 *   Для парирования: input_pressed_within(PSP_CTRL_CIRCLE, 0.3f).
 * ==========================================================================*/

#ifndef CO_INPUT_HANDLER_H
#define CO_INPUT_HANDLER_H

#include <pspctrl.h>

#define INPUT_BIT_COUNT      32
#define INPUT_DEADZONE_DEF   40
#define INPUT_REPEAT_DELAY   18
#define INPUT_REPEAT_STEP    6

/* Направления. Числовые значения совпадают с DIR_* из sprite.h. */
typedef enum {
    INPUT_DIR_NONE  = -1,
    INPUT_DIR_DOWN  = 0,
    INPUT_DIR_LEFT  = 1,
    INPUT_DIR_RIGHT = 2,
    INPUT_DIR_UP    = 3
} InputDirection;

typedef struct {
    unsigned int buttons;
    unsigned int pressed;
    unsigned int released;
    int          analog_x;
    int          analog_y;
    int          confirm_circle;
    int          repeat_delay;
    int          repeat_step;
    int          deadzone;
} InputState;

void input_handler_init(void);
void input_handler_update(void);
void input_handler_shutdown(void);
void input_clear(void);

unsigned int input_buttons(void);
unsigned int input_pressed_bits(void);
unsigned int input_released_bits(void);

int input_held(unsigned int mask);
int input_pressed(unsigned int mask);
int input_released(unsigned int mask);
int input_repeat(unsigned int mask);
int input_any_pressed(void);

int input_analog_x(void);
int input_analog_y(void);
int input_direction(void);

void input_set_repeat(int delay, int step);
void input_set_deadzone(int value);
void input_set_confirm_circle(int enable);

unsigned int input_confirm_mask(void);
unsigned int input_cancel_mask(void);
int input_confirm_pressed(void);
int input_cancel_pressed(void);

float input_time_since(unsigned int mask);
int   input_pressed_within(unsigned int mask, float seconds);
const char *input_button_name(unsigned int mask);

const InputState *input_state(void);

#endif