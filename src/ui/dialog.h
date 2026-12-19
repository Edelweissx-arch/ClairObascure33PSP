/* ============================================================================
 * dialog.h — диалоговый движок с портретами и скриптами.
 *
 * ЧТО ТУТ:
 *   Таблица скриптов, структура строки (спикер, персонаж, текст),
 *   состояние текущего разговора. Диалог — отдельная сцена GS_DIALOG,
 *   открывается через dialog_begin() и возвращает в исходную сцену.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   dialog_system_init() один раз.
 *   dialog_begin(script_id, return_state) запускает сцену.
 *   В сцене: CROSS далее, CIRCLE пропустить, автоматический возврат.
 * ==========================================================================*/

#ifndef CO_DIALOG_H
#define CO_DIALOG_H

#define DIALOG_SCRIPT_COUNT   3
#define DIALOG_MAX_LINES      12
#define DIALOG_LINE_LEN       120

typedef struct {
    int         speaker;     /* -1 рассказчик, иначе имя персонажа */
    int         character;   /* CharacterId для портрета, -1 без портрета */
    const char *text;
} DialogLine;

typedef struct {
    const char *title;
    DialogLine  lines[DIALOG_MAX_LINES];
    int         count;
} DialogScript;

void dialog_system_init(void);
void dialog_begin(int script_id, int return_state);
int  dialog_active(void);
void dialog_scene_enter(void);
void dialog_scene_update(void);
void dialog_scene_render(void);
const char *dialog_script_title(int script_id);

#endif