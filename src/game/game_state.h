/* ============================================================================
 * game_state.h — глобальное состояние игры, сцены, флаги, рандом, фейды.
 *
 * СЦЕНЫ: GS_BOOT -> GS_TITLE -> GS_WORLD / GS_BATTLE / GS_MENU / GS_SHOP.
 * ФЛАГИ: 0..15 메인-квест, 40..47 сайд-квесты жестралов.
 *
 * API ДЛЯ scene_manager / merchant / title:
 *   game_state_name(id), game_state_set(id), game_state_take_request(),
 *   game_state_reset_campaign(), game_state_set_chapter(n),
 *   game_state_fade_out/in/done/amount, game_state_update().
 * ==========================================================================*/

#ifndef CO_GAME_STATE_H
#define CO_GAME_STATE_H

#define GS_FLAG_COUNT   64
#define GS_VISIT_MAX    32

enum {
    GS_BOOT = 0,
    GS_TITLE,
    GS_WORLD,
    GS_BATTLE,
    GS_MENU,
    GS_DIALOG,
    GS_SHOP,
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

const char *game_state_name(int id);
void        game_state_set(int id);
void        game_state_request(int id);
int         game_state_take_request(void);

void        game_state_reset_campaign(void);
void        game_state_set_chapter(int chapter);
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
int         game_state_fade_done(void);
float       game_state_fade_amount(void);

#endif
