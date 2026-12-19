/* ============================================================================
 * save_system.h — сохранения на Memory Stick (3 слота).
 *
 * ЧТО ТУТ:
 *   Формат бинарного сейва с магией, версией и контрольной суммой.
 *   Хранит главу, золото, флаги сюжета, посещённые узлы, инвентарь,
 *   состояние партии и текущий узел мира.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   save_system_init() один раз при старте (до game_state_init — безопасно).
 *   save_system_save(slot) / save_system_load(slot) из меню.
 *   save_system_slot_label(slot) — готовая строка превью для меню.
 * ==========================================================================*/

#ifndef CO_SAVE_SYSTEM_H
#define CO_SAVE_SYSTEM_H

#define SAVE_SLOT_COUNT   3
#define SAVE_MAGIC        0x434F3333u
#define SAVE_VERSION      1u
#define SAVE_LABEL_LEN    56
#define SAVE_STATUS_LEN   56

void save_system_init(void);
int  save_system_save(int slot);
int  save_system_load(int slot);
int  save_system_delete(int slot);
int  save_system_exists(int slot);
void save_system_refresh(void);

const char *save_system_slot_label(int slot);
const char *save_system_status(void);
int  save_system_last_slot(void);
unsigned int save_system_data_size(void);

#endif