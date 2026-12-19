/* ============================================================================
 * combatant.h — участники боя: герои и невроны.
 *
 * ЧТО ТУТ:
 *   Структура Combatant (HP, AP, атрибуты, статусы, Gradient, навыки),
 *   шаблоны врагов с ритмическими паттернами атак, таблица навыков.
 *   Теперь есть боссы La Peintre (id 10) и Renoir (id 11).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   combatant_make_ally(&c, CHAR_MAELLE, 5);
 *   combatant_make_enemy(&c, 10, 5);   /* Художница */
 *   combatant_make_enemy(&c, 11, 5);   /* Ренуар */
 * ==========================================================================*/

#ifndef CO_COMBATANT_H
#define CO_COMBATANT_H

#include "../graphics/sprite.h"

#define COMBATANT_NAME_LEN    24
#define COMBATANT_SKILLS      4
#define PARTY_SLOTS           3
#define ENEMY_SLOTS           4
#define ENEMY_TEMPLATE_COUNT  12
#define COMBAT_ATTACK_HITS    5

#define CT_ALLY   0
#define CT_ENEMY  1

#define CS_ALIVE  0
#define CS_DOWN   1

#define REACT_PARRY  0
#define REACT_DODGE  1
#define REACT_JUMP   2

#define ENEMY_LAMPMASTER   8
#define ENEMY_DUELLIST     9
#define ENEMY_PAINTRESS   10
#define ENEMY_RENOIR      11

typedef struct {
    const char *name;
    int         kind;
    int         hits;
    int         power;
    int         gap[COMBAT_ATTACK_HITS];
} CombatAttack;

typedef struct {
    const char  *name;
    int          hp;
    int          might;
    int          defense;
    int          agility;
    int          rupture;
    unsigned int tint;
    int          size;          /* 0 малый, 1 средний, 2 босс */
    CombatAttack attack[2];
} EnemyTemplate;

typedef struct {
    const char *name;
    int         cost;
    int         power;
    int         kind;           /* 0 урон, 1 лечение, 2 бафф, 3 серия */
    int         hits;
} SkillDef;

typedef struct {
    int          side;
    int          character;
    int          template_id;
    char         name[COMBATANT_NAME_LEN];
    int          level;
    int          hp;
    int          hp_max;
    int          ap;
    int          ap_max;
    int          might;
    int          defense;
    int          agility;
    int          luck;
    int          rupture;
    int          rupture_max;
    int          gradient;
    int          alive;
    int          status;
    int          guard;
    int          burn;
    int          slow;
    int          shell;
    int          mark;
    int          power;
    int          skill_id[COMBATANT_SKILLS];
    unsigned int tint;
    int          size;
} Combatant;

void combatant_system_init(void);
void combatant_make_ally(Combatant *c, int character, int level);
void combatant_make_enemy(Combatant *c, int template_id, int level);

int  combatant_is_alive(const Combatant *c);
int  combatant_damage(Combatant *c, int amount);
int  combatant_heal(Combatant *c, int amount);
void combatant_add_ap(Combatant *c, int amount);
void combatant_add_gradient(Combatant *c, int amount);
void combatant_add_rupture(Combatant *c, int amount);
int  combatant_tick_status(Combatant *c);
void combatant_clear_guard(Combatant *c);

const EnemyTemplate *combatant_enemy_template(int id);
const CombatAttack  *combatant_attack(const Combatant *c, int index);
const SkillDef      *combatant_skill(int skill_id);
int   combatant_skill_count(void);
const char *combatant_reaction_name(int kind);

#endif