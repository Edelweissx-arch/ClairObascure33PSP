/* ============================================================================
 * game_state.h — публичный интерфейс состояния игры.
 *
 * ЧТО ТУТ:
 *   Перечень состояний (загрузка, титул, мир, бой, диалог, меню, лавка,
 *   катсцена, поражение, финал), структура кампании (глава, золото, флаги,
 *   посещённые хабы) и стек состояний для наложений (диалог поверх мира).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Подключай #include "game_state.h" из любого модуля.
 *   Вызывай game_state_init() один раз при старте.
 *   game_state_update() вызывается менеджером сцен каждый кадр.
 * ==========================================================================*/

#ifndef CO_GAME_STATE_H
#define CO_GAME_STATE_H

#define GS_FLAG_COUNT     128
#define GS_STACK_DEPTH    8
#define GS_HUB_COUNT      32

/* Идентификаторы состояний игры. Порядок менять нельзя. */
typedef enum {
    GS_BOOT = 0,
    GS_TITLE,
    GS_WORLD,
    GS_BATTLE,
    GS_DIALOG,
    GS_MENU,
    GS_SHOP,
    GS_CUTSCENE,
    GS_GAMEOVER,
    GS_ENDING,
    GS_COUNT
} GameStateId;

/* Режимы затемнения экрана. */
typedef enum {
    GS_FADE_NONE = 0,
    GS_FADE_OUT,
    GS_FADE_IN
} GameFadeMode;

/* Полное состояние игры. Читается напрямую через game_state_get(). */
typedef struct {
    int           current;
    int           previous;
    int           stack[GS_STACK_DEPTH];
    int           stack_top;
    unsigned int  frame;
    unsigned int  playtime_frames;
    float         dt;
    int           paused;
    int           fade_mode;
    int           fade_timer;
    int           fade_length;
    int           requested;
    int           chapter;
    int           gold;
    int           difficulty;
    int           battle_result;
    int           hommage_seen;
    unsigned int  visited;
    unsigned int  rng_state;
    unsigned char flags[GS_FLAG_COUNT];
} GameState;

void        game_state_init(void);
void        game_state_update(void);
GameState  *game_state_get(void);

int         game_state_current(void);
int         game_state_previous(void);
void        game_state_set(int id);
void        game_state_push(int id);
int         game_state_pop(void);
const char *game_state_name(int id);

void        game_state_request(int id);
int         game_state_take_request(void);

void        game_state_fade_out(int frames);
void        game_state_fade_in(int frames);
int         game_state_fade_done(void);
float       game_state_fade_amount(void);

void        game_state_flag_set(int index);
void        game_state_flag_clear(int index);
int         game_state_flag_get(int index);

void        game_state_visit(int hub);
int         game_state_visited(int hub);

void        game_state_add_gold(int amount);
int         game_state_gold(void);
void        game_state_set_chapter(int chapter);
int         game_state_chapter(void);

void        game_state_reset_campaign(void);

void         game_srand(unsigned int seed);
unsigned int game_rand(void);
int          game_rand_range(int lo, int hi);

#endif