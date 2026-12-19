/* ============================================================================
 * battle_system.h — боевая система: Active Time, парирование, Gradient.
 *
 * ЧТО ТУТ:
 *   Фазы боя, команды меню, полное состояние боя (партия, враги, очередь
 *   ходов, реакция, награды) и публичное API.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   battle_system_init() один раз (регистрирует сцену GS_BATTLE).
 *   battle_system_start(encounter_id, is_boss) — запускает бой и просит
 *   менеджер сцен переключиться на GS_BATTLE.
 * ==========================================================================*/

#ifndef CO_BATTLE_SYSTEM_H
#define CO_BATTLE_SYSTEM_H

#include "combatant.h"
#include "battle_grid.h"

#define BATTLE_ORDER_MAX        8
#define BATTLE_MSG_LEN          64
#define BATTLE_REACTION_WINDOW  18      /* 18 кадров при 60 fps = 0.30 сек */
#define BATTLE_TELEGRAPH        40
#define BATTLE_ENEMY_OFFSET     4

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
    int       last_result;      /* 0 ожидание, 1 идеал, 2 хорошо, 3 промах */
    int       result_timer;
    int       exp_reward;
    int       gold_reward;
    int       message_timer;
    char      message[BATTLE_MSG_LEN];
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

const char *battle_command_name(int command);
const char *battle_phase_name(int phase);
unsigned int battle_reaction_mask(int kind);

/* Реализовано в battle_system_part2.c: ввод и отрисовка. */
void battle_handle_input(void);
void battle_render(void);
void battle_scene_enter(void);
void battle_scene_update(void);
void battle_scene_render(void);

#endif