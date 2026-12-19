/* ============================================================================
 * battle_grid.h — сетка рисования 8x6 (La Toile).
 *
 * ЧТО ТУТ:
 *   48 клеток: пигмент, владелец, срок жизни в ходах. Общая валюта Chroma.
 *   Верхние 3 ряда — зона врага, нижние 3 ряда — зона партии.
 *   Три пигмента: OCHRE (лечение), INDIGO (слом), VERMILION (ожог).
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   battle_grid_init() в начале боя.
 *   battle_grid_paint(x, y, pigment, owner) — тратит Chroma.
 *   battle_grid_render(...) — рисует сетку поверх поля боя.
 * ==========================================================================*/

#ifndef CO_BATTLE_GRID_H
#define CO_BATTLE_GRID_H

#define GRID_W          8
#define GRID_H          6
#define GRID_CELLS      (GRID_W * GRID_H)
#define GRID_ORIGIN_X   144
#define GRID_ORIGIN_Y   84
#define GRID_CELL_W     24
#define GRID_CELL_H     16
#define GRID_CHROMA_MAX 6

#define PIG_NONE       0
#define PIG_OCHRE      1
#define PIG_INDIGO     2
#define PIG_VERMILION  3
#define PIG_COUNT      4

#define GRID_OWNER_ALLY   0
#define GRID_OWNER_ENEMY  1

typedef struct {
    unsigned char pigment;
    unsigned char owner;
    unsigned char turns;
    unsigned char intensity;
} GridCell;

void battle_grid_init(void);
void battle_grid_clear(void);
int  battle_grid_paint(int x, int y, int pigment, int owner);
int  battle_grid_erase(int x, int y);
void battle_grid_tick(void);

int battle_grid_pigment(int x, int y);
int battle_grid_owner(int x, int y);
int battle_grid_turns(int x, int y);
int battle_grid_count(int pigment, int owner);
int battle_grid_line(int x, int y, int pigment);

int  battle_grid_chroma(void);
void battle_grid_gain(int amount);
int  battle_grid_spend(int amount);

void battle_grid_cell_center(int x, int y, int *sx, int *sy);
void battle_grid_render(int cursor_x, int cursor_y, int pigment, int active);
const char *battle_grid_pigment_name(int pigment);
unsigned int battle_grid_pigment_color(int pigment);

#endif