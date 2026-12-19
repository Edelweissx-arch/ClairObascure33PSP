/* ============================================================================
 * combatant.c — данные и логика участников боя.
 *
 * ЧТО ДЕЛАЕТ:
 *   Собирает героя по индексу персонажа и уровню, собирает неврона по шаблону.
 *   Считает урон с учётом защиты, щита и стойки, лечит, копит AP / Gradient /
 *   Rupture, тикает статусы (ожог, замедление, щит, метка, усиление).
 *   Хранит ритмические паттерны атак: количество ударов и паузы между ними.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/battle/. Зависит только от sprite.h и стандартных
 *   библиотек. Все имена и названия — на английском.
 * ==========================================================================*/

#include <string.h>
#include "combatant.h"

typedef struct {
    int hp;
    int might;
    int defense;
    int agility;
    int luck;
} AllyBase;

static const AllyBase ALLY_BASE[CHAR_COUNT] = {
    {  92, 16,  8, 17, 12 },   /* MAELLE  */
    { 118, 19, 12, 11,  8 },   /* GUSTAVE */
    {  84, 21,  7, 13, 14 },   /* LUNE    */
    { 100, 17, 10, 12, 16 },   /* SCIEL   */
    { 108, 20, 11, 18, 10 },   /* VERSO   */
    { 126, 18, 14,  9,  9 }    /* MONOCO  */
};

static const SkillDef SKILLS[CHAR_COUNT * COMBATANT_SKILLS] = {
    { "SWIFT STRIDE",    1,  16, 0, 1 },
    { "SPARK",           2,  11, 3, 3 },
    { "VIRTUOSO STANCE", 2,   0, 2, 1 },
    { "RAIN OF FIRE",    4,  38, 0, 1 },
    { "OVERCHARGE",      3,  34, 0, 1 },
    { "PISTOL SHOT",     1,  15, 0, 1 },
    { "REPAIR TINT",     2,  30, 1, 1 },
    { "FULL BURST",      5,  13, 3, 4 },
    { "IMMOLATION",      2,  24, 0, 1 },
    { "FROST SHARD",     2,  22, 0, 1 },
    { "CHROMA MEND",     3,  36, 1, 1 },
    { "ELEMENTAL STORM", 5,  16, 3, 3 },
    { "REAP",            2,  25, 0, 1 },
    { "FORETELL",        1,   0, 2, 1 },
    { "TWILIGHT",        3,  33, 0, 1 },
    { "HARVEST",         4,  15, 3, 3 },
    { "SABRE CUT",       1,  17, 0, 1 },
    { "PERFECT EDGE",    2,  26, 0, 1 },
    { "STEADY GUARD",    1,   0, 2, 1 },
    { "SIROCCO",         4,  14, 3, 4 },
    { "MASK STRIKE",     1,  18, 0, 1 },
    { "NEVRON ROAR",     3,  31, 0, 1 },
    { "WOODEN WARD",     2,   0, 2, 1 },
    { "BESTIAL RUSH",    5,  12, 3, 5 }
};

static const EnemyTemplate ENEMIES[ENEMY_TEMPLATE_COUNT] = {
    { "PAINTED HOUND", 48, 12, 4, 15, 60, 0xFF3A5A8Cu, 0,
      { { "LUNGE", 0, 2, 10, { 16, 12, 0, 0, 0 } },
        { "LOW SWEEP", 2, 1, 13, { 0, 0, 0, 0, 0 } } } },
    { "CANDLE WISP", 38, 14, 3, 18, 45, 0xFF27A2C9u, 0,
      { { "FLICKER", 0, 3, 8, { 12, 10, 14, 0, 0 } },
        { "FLARE", 1, 1, 16, { 0, 0, 0, 0, 0 } } } },
    { "BRUSH GOBLIN", 56, 13, 6, 12, 70, 0xFF456B3Au, 0,
      { { "DOUBLE DAUB", 0, 2, 11, { 14, 14, 0, 0, 0 } },
        { "SPLASH", 2, 1, 14, { 0, 0, 0, 0, 0 } } } },
    { "MASKED MIME", 72, 16, 8, 14, 85, 0xFFBCD6E0u, 1,
      { { "MIRROR CHAIN", 0, 3, 12, { 12, 12, 12, 0, 0 } },
        { "SILENT PUSH", 1, 1, 20, { 0, 0, 0, 0, 0 } } } },
    { "STONE WEEP", 104, 18, 14, 7, 110, 0xFF6B6F78u, 1,
      { { "HEAVY FALL", 1, 1, 26, { 0, 0, 0, 0, 0 } },
        { "GRAVEL BEAT", 0, 2, 15, { 18, 14, 0, 0, 0 } } } },
    { "PAPER KNIGHT", 88, 20, 10, 13, 95, 0xFF9AB7C9u, 1,
      { { "FOLD SLASH", 0, 3, 13, { 11, 11, 13, 0, 0 } },
        { "CREASE WAVE", 2, 1, 18, { 0, 0, 0, 0, 0 } } } },
    { "GESTRAL DRUMMER", 80, 17, 9, 16, 90, 0xFF36628Au, 1,
      { { "ROLLING BEAT", 0, 4, 10, { 10, 10, 10, 10, 0 } },
        { "CYMBAL CRASH", 1, 1, 22, { 0, 0, 0, 0, 0 } } } },
    { "CHROMATIC SHADE", 96, 22, 9, 19, 100, 0xFF6B45C2u, 1,
      { { "PRISM CHAIN", 0, 4, 12, { 9, 9, 11, 13, 0 } },
        { "HUE SHIFT", 2, 1, 19, { 0, 0, 0, 0, 0 } } } },
    { "LAMP SENTINEL", 140, 24, 15, 10, 130, 0xFFC9A227u, 2,
      { { "LANTERN VOLLEY", 0, 5, 13, { 10, 9, 9, 11, 12 } },
        { "DARK PULSE", 1, 1, 30, { 0, 0, 0, 0, 0 } } } },
    { "THE DUELLIST", 260, 28, 16, 20, 180, 0xFF2F33A8u, 2,
      { { "TANGO SEVEN", 0, 5, 15, { 12, 8, 12, 8, 14 } },
        { "FINAL BOW", 2, 1, 34, { 0, 0, 0, 0, 0 } } } }
};

static const char *REACTION_NAMES[3] = { "PARRY", "DODGE", "JUMP" };

void combatant_system_init(void)
{
    /* Таблицы статические, инициализация не требуется. */
}

static void combatant_blank(Combatant *c)
{
    memset(c, 0, sizeof(Combatant));
    c->alive = 1;
    c->status = CS_ALIVE;
    c->ap_max = 9;
    c->ap = 3;
    c->tint = 0xFFFFFFFFu;
    c->character = -1;
    c->template_id = -1;
}

void combatant_make_ally(Combatant *c, int character, int level)
{
    const AllyBase *b;
    int i;

    if (c == NULL) {
        return;
    }
    if (character < 0) { character = 0; }
    if (character >= CHAR_COUNT) { character = CHAR_COUNT - 1; }
    if (level < 1) { level = 1; }
    if (level > 99) { level = 99; }

    combatant_blank(c);
    b = &ALLY_BASE[character];

    c->side = CT_ALLY;
    c->character = character;
    c->level = level;
    strncpy(c->name, sprite_character_name(character), COMBATANT_NAME_LEN - 1);
    c->name[COMBATANT_NAME_LEN - 1] = '\0';

    c->hp_max = b->hp + level * 6;
    c->hp = c->hp_max;
    c->might = b->might + level * 2;
    c->defense = b->defense + level;
    c->agility = b->agility + level / 2;
    c->luck = b->luck;
    c->rupture_max = 0;
    c->size = 1;

    for (i = 0; i < COMBATANT_SKILLS; i++) {
        c->skill_id[i] = character * COMBATANT_SKILLS + i;
    }
}

void combatant_make_enemy(Combatant *c, int template_id, int level)
{
    const EnemyTemplate *t;

    if (c == NULL) {
        return;
    }
    if (template_id < 0) { template_id = 0; }
    if (template_id >= ENEMY_TEMPLATE_COUNT) {
        template_id = ENEMY_TEMPLATE_COUNT - 1;
    }
    if (level < 1) { level = 1; }
    if (level > 99) { level = 99; }

    combatant_blank(c);
    t = &ENEMIES[template_id];

    c->side = CT_ENEMY;
    c->template_id = template_id;
    c->level = level;
    strncpy(c->name, t->name, COMBATANT_NAME_LEN - 1);
    c->name[COMBATANT_NAME_LEN - 1] = '\0';

    c->hp_max = t->hp + level * 5;
    c->hp = c->hp_max;
    c->might = t->might + level;
    c->defense = t->defense + level / 2;
    c->agility = t->agility + level / 3;
    c->luck = 6;
    c->rupture_max = t->rupture;
    c->rupture = 0;
    c->ap = 0;
    c->ap_max = 0;
    c->tint = t->tint;
    c->size = t->size;
}

int combatant_is_alive(const Combatant *c)
{
    if (c == NULL) {
        return 0;
    }
    return (c->alive && c->hp > 0) ? 1 : 0;
}

int combatant_damage(Combatant *c, int amount)
{
    int dealt;
    if (c == NULL || !combatant_is_alive(c)) {
        return 0;
    }
    if (amount < 1) { amount = 1; }
    if (c->guard) { amount = amount / 2; }
    if (c->shell > 0) { amount = (amount * 70) / 100; }
    if (c->mark > 0) { amount = (amount * 125) / 100; }
    dealt = amount;
    if (dealt > c->hp) { dealt = c->hp; }
    c->hp -= dealt;
    if (c->hp <= 0) {
        c->hp = 0;
        c->alive = 0;
        c->status = CS_DOWN;
    }
    return dealt;
}

int combatant_heal(Combatant *c, int amount)
{
    int healed;
    if (c == NULL || !combatant_is_alive(c)) {
        return 0;
    }
    if (amount < 1) { amount = 1; }
    healed = amount;
    if (c->hp + healed > c->hp_max) {
        healed = c->hp_max - c->hp;
    }
    c->hp += healed;
    return healed;
}

void combatant_add_ap(Combatant *c, int amount)
{
    if (c == NULL) { return; }
    c->ap += amount;
    if (c->ap < 0) { c->ap = 0; }
    if (c->ap > c->ap_max) { c->ap = c->ap_max; }
}

void combatant_add_gradient(Combatant *c, int amount)
{
    if (c == NULL) { return; }
    c->gradient += amount;
    if (c->gradient < 0) { c->gradient = 0; }
    if (c->gradient > 300) { c->gradient = 300; }
}

void combatant_add_rupture(Combatant *c, int amount)
{
    if (c == NULL || c->rupture_max <= 0) { return; }
    c->rupture += amount;
    if (c->rupture >= c->rupture_max) {
        c->rupture = 0;
        c->slow = 2;
        c->mark = 2;
    }
    if (c->rupture < 0) { c->rupture = 0; }
}

int combatant_tick_status(Combatant *c)
{
    int burn_damage = 0;
    if (c == NULL) { return 0; }
    if (c->burn > 0) {
        burn_damage = c->hp_max / 20;
        if (burn_damage < 1) { burn_damage = 1; }
        c->hp -= burn_damage;
        if (c->hp <= 0) {
            c->hp = 0;
            c->alive = 0;
            c->status = CS_DOWN;
        }
        c->burn--;
    }
    if (c->slow > 0) { c->slow--; }
    if (c->shell > 0) { c->shell--; }
    if (c->mark > 0) { c->mark--; }
    if (c->power > 0) { c->power--; }
    return burn_damage;
}

void combatant_clear_guard(Combatant *c)
{
    if (c == NULL) { return; }
    c->guard = 0;
}

const EnemyTemplate *combatant_enemy_template(int id)
{
    if (id < 0 || id >= ENEMY_TEMPLATE_COUNT) {
        return &ENEMIES[0];
    }
    return &ENEMIES[id];
}

const CombatAttack *combatant_attack(const Combatant *c, int index)
{
    const EnemyTemplate *t;
    if (c == NULL) { return NULL; }
    if (c->side != CT_ENEMY) { return NULL; }
    t = combatant_enemy_template(c->template_id);
    if (index < 0) { index = 0; }
    if (index > 1) { index = 1; }
    return &t->attack[index];
}

const SkillDef *combatant_skill(int skill_id)
{
    if (skill_id < 0 || skill_id >= CHAR_COUNT * COMBATANT_SKILLS) {
        return &SKILLS[0];
    }
    return &SKILLS[skill_id];
}

int combatant_skill_count(void)
{
    return CHAR_COUNT * COMBATANT_SKILLS;
}

const char *combatant_reaction_name(int kind)
{
    if (kind < 0 || kind > 2) {
        return "PARRY";
    }
    return REACTION_NAMES[kind];
}