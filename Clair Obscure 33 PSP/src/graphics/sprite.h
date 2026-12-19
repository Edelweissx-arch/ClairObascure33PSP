/* ============================================================================
 * sprite.h — интерфейс спрайтовой системы.
 *
 * ЧТО ТУТ:
 *   Раскладка атласа 512x256 в VRAM: 6 персонажей x 4 направления x 2 кадра
 *   = 48 ячеек по 32x44 пикселя (чиби, пропорция 1:2.5).
 *   Структура SpriteInstance для анимации ходьбы в мире.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   sprite_system_init() один раз после renderer_init().
 *   Рисование: sprite_draw_character(...) внутри кадра.
 * ==========================================================================*/

#ifndef CO_SPRITE_H
#define CO_SPRITE_H

#define SPRITE_CELL_W   32
#define SPRITE_CELL_H   44
#define SPRITE_COLS     16
#define SPRITE_ROWS     5
#define SPRITE_FRAMES   2
#define CHAR_COUNT      6

#define DIR_DOWN        0
#define DIR_LEFT        1
#define DIR_RIGHT       2
#define DIR_UP          3
#define DIR_COUNT       4

typedef enum {
    CHAR_MAELLE = 0,
    CHAR_GUSTAVE,
    CHAR_LUNE,
    CHAR_SCIEL,
    CHAR_VERSO,
    CHAR_MONOCO
} CharacterId;

typedef struct {
    int          character;
    int          dir;
    int          frame;
    float        x, y;
    float        scale;
    int          flip;
    unsigned int tint;
    int          anim_timer;
    int          visible;
} SpriteInstance;

void        sprite_system_init(void);
int         sprite_system_ready(void);
int         sprite_cell_index(int character, int dir, int frame);
void        sprite_cell_uv(int cell, float *u0, float *v0, float *u1, float *v1);
void        sprite_draw_cell(int cell, float x, float y, float scale,
                             int flip, unsigned int tint);
void        sprite_draw_character(int character, int dir, int frame,
                                  float x, float y, float scale,
                                  int flip, unsigned int tint);
void        sprite_instance_init(SpriteInstance *s, int character,
                                 float x, float y);
void        sprite_instance_update(SpriteInstance *s, int moving);
void        sprite_instance_draw(const SpriteInstance *s);
const char *sprite_character_name(int character);

/* Генерация атласа реализована в sprite_part2.c. */
void sprite_generate_all(void);

#endif