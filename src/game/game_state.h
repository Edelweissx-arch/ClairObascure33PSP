/* ============================================================================
 * game_state.h — глобальное состояние игры и генератор случайных чисел.
 *
 * ЧТО ТУТ:
 *   Текущая и запрошенная сцена, глава, золото, сложность, счётчик кадров,
 *   маска посещённых узлов (0..31), флаги сюжета/квестов (0..63),
 *   состояние затемнения переходов.
 *
 * ХРАНЕНИЕ:
 *   Всё, кроме fade и frame, сериализуется save_system.c.
 *   Флаги 0..15  — 메인-квест (quest.c)
 *   Флаги 40..47 — сайд-квесты жестралов (npc.c)
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   game_state_init() один раз при старте. game_state_update() каждый кадр
 *   (вызывается из scene_manager_update).
 * ==========================================================================*/

#ifndef CO_GAME_STATE_H
#define CO_GAME_STATE_H

#define GS_FLAG_COUNT   64
#define GS_VISIT_MAX    32

enum {
    GS_TITLE = 0,
    GS_WORLD,
    GS_BATTLE,
    GS_MENU,
    GS_DIALOG,
    GS_COUNT
};

typedef struct {
    int          current;
    int          requested;
    int          chapter;
    int          gold;
    int          difficulty;
    unsigned int playtime_frames;
    unsigned int visited;
    unsigned int rng_state;
    unsigned int frame;
    int          hommage_seen;
    int          fade_mode;
    int          fade_timer;
    int          fade_frames;
    unsigned char flags[GS_FLAG_COUNT];
} GameState;

void        game_state_init(void);
GameState  *game_state_get(void);
void        game_state_update(void);

void        game_state_request(int state);
int         game_state_chapter(void);
int         game_state_gold(void);
void        game_state_add_gold(int amount);

void        game_state_visit(int node);
int         game_state_visited(int node);

int         game_state_flag_get(int index);
void        game_state_flag_set(int index);
void        game_state_flag_set_off(int index);

unsigned int game_rand(void);
int          game_rand_range(int lo, int hi);

void        game_state_fade_out(int frames);
void        game_state_fade_in(int frames);
float       game_state_fade_amount(void);

#endif
