/* ============================================================================
 * battle_system.h — боевая система: Active Time, парирование, Gradient.
 *
 * ЧТО ТУТ:
 *   Фазы боя, команды меню, состояние боя и публичное API.
 *   Реализация разбита на три файла: battle_system.c (ядро и действия),
 *   battle_system_part2.c (ввод и отрисовка), battle_system_part3.c
 *   (реакция и главный цикл). Рисование боссов — battle_boss_render.c.
 *   Всплывающие числа урона/лечения — FloatingNumber.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   battle_system_init() один раз.
 *   battle_system_start(ENEMY_PAINTRESS, 1) — бой с Художницей.
 * ==========================================================================*/

#ifndef CO_BATTLE_SYSTEM_H
#define CO_BATTLE_SYSTEM_H

#include "combatant.h"
#include "battle_grid.h"
#include "../graphics/renderer.h"

#define BATTLE_ORDER_MAX        8
#define BATTLE_MSG_LEN          64
#define BATTLE_REACTION_WINDOW  18
#define BATTLE_TELEGRAPH        40
#define BATTLE_ENEMY_OFFSET     4
#define FLOATING_NUM_MAX        10

typedef enum {
    BP_NONE = 0,
    BP_INTRO,
    BP_TURN_START,
    BP_COMMAND,
    BP_TARGET,
    BP_SKILL,
    BP_PAINT,
    BP_RESOLVE,
    BP_ENEMY_TELEGRAPH,
    BP_REACTION,
    BP_ENEMY_RESOLVE,
    BP_GRADIENT,
    BP_VICTORY,
    BP_DEFEAT
} BattlePhase;

typedef enum {
    BCMD_ATTACK = 0,
    BCMD_SKILL,
    BCMD_PAINT,
    BCMD_GUARD,
    BCMD_GRADIENT,
    BCMD_FLEE,
    BCMD_COUNT
} BattleCommand;

typedef struct {
    float x, y;
    int   value;
    unsigned int color;
    int   life;
    float vy;
} FloatingNumber;

typedef struct {
    int       active;
    int       phase;
    int       timer;
    int       round;
    int       is_boss;
    int       encounter_id;
    Combatant party[PARTY_SLOTS];
    Combatant enemy[ENEMY_SLOTS];
    int       party_count;
    int       enemy_count;
    int       order[BATTLE_ORDER_MAX];
    int       order_count;
    int       order_pos;
    int       current;
    int       command;
    int       skill_slot;
    int       target;
    int       cursor_x;
    int       cursor_y;
    int       pigment;
    int       pending_skill;
    int       react_kind;
    int       react_hits;
    int       react_index;
    int       react_timer;
    int       react_gap;
    int       react_perfect;
    int       react_good;
    int       react_miss;
    int       react_damage;
    int       react_power;
    int       react_target;
    int       react_enemy;
    char      react_name[24];
    int       last_result;
    int       result_timer;
    int       exp_reward;
    int       gold_reward;
    int       message_timer;
    char      message[BATTLE_MSG_LEN];
    FloatingNumber numbers[FLOATING_NUM_MAX];
} BattleState;

void battle_system_init(void);
void battle_system_start(int encounter_id, int is_boss);
void battle_system_update(void);
int  battle_system_active(void);

BattleState *battle_state(void);
Combatant   *battle_get(int index);
Combatant   *battle_current(void);
void         battle_message(const char *text);

void battle_build_order(void);
void battle_next_turn(void);
void battle_apply_grid(void);
int  battle_check_end(void);
void battle_begin_enemy_attack(void);
void battle_update_reaction(void);
void battle_player_command(int command);
void battle_execute_attack(int target);
void battle_execute_skill(int skill_slot, int target);
void battle_execute_gradient(int target);

void battle_spawn_number(float x, float y, int value, unsigned int color);
void battle_update_numbers(void);
void battle_draw_numbers(void);

const char *battle_command_name(int command);
const char *battle_phase_name(int phase);
unsigned int battle_reaction_mask(int kind);

/* Реализовано в battle_system_part2.c */
void battle_handle_input(void);
void battle_render(void);
void battle_scene_enter(void);
void battle_scene_update(void);
void battle_scene_render(void);

/* Реализовано в battle_boss_render.c */
void battle_draw_enemy(const Combatant *c, int x, int y);

#endif
