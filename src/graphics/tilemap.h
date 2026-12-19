/* ============================================================================
 * tilemap.h — интерфейс изометрических тайловых карт 2.5D.
 *
 * ЧТО ТУТ:
 *   Карта до 64x64 клеток. Три массива: тип тайла, высота, флаги.
 *   Проекция "как в Tactics Ogre": ромб 32x16, шаг высоты 8 пикселей.
 *   Атлас тайлов 256x256 в VRAM, 12 типов, генерируются процедурно.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   tilemap_system_init() один раз после renderer_init().
 *   tilemap_init(&map, 32, 32); tilemap_generate_hub(&map, 0);
 *   Каждый кадр: tilemap_render(&map, cam_x, cam_y);
 * ==========================================================================*/

#ifndef CO_TILEMAP_H
#define CO_TILEMAP_H

#define TILE_W              32
#define TILE_H              16
#define TILE_Z_STEP         8
#define TILEMAP_MAX_W       64
#define TILEMAP_MAX_H       64
#define TILEMAP_MAX_CELLS   (TILEMAP_MAX_W * TILEMAP_MAX_H)
#define TILE_ATLAS_COLS     8
#define TILE_ATLAS_ROWS     16

#define TILE_FLAG_WALK       1
#define TILE_FLAG_ENCOUNTER  2
#define TILE_FLAG_TRIGGER    4
#define TILE_FLAG_SECRET     8

typedef enum {
    TILE_VOID = 0,
    TILE_GRASS,
    TILE_STONE,
    TILE_WATER,
    TILE_SAND,
    TILE_WOOD,
    TILE_PAINT_OCHRE,
    TILE_PAINT_INDIGO,
    TILE_PAINT_VERMILION,
    TILE_FLOWER,
    TILE_PATH,
    TILE_WALL,
    TILE_COUNT
} TileId;

typedef struct {
    int           w, h;
    int           origin_x, origin_y;
    unsigned char tiles[TILEMAP_MAX_CELLS];
    unsigned char height[TILEMAP_MAX_CELLS];
    unsigned char flags[TILEMAP_MAX_CELLS];
} TileMap;

void tilemap_system_init(void);
int  tilemap_system_ready(void);

void tilemap_init(TileMap *m, int w, int h);
void tilemap_set(TileMap *m, int x, int y, int tile, int height, int flags);
int  tilemap_get(const TileMap *m, int x, int y);
int  tilemap_height_at(const TileMap *m, int x, int y);
int  tilemap_flags_at(const TileMap *m, int x, int y);
int  tilemap_walkable(const TileMap *m, int x, int y);
int  tilemap_in_bounds(const TileMap *m, int x, int y);

void tilemap_world_to_screen(const TileMap *m, float wx, float wy, float wz,
                             int *sx, int *sy);
void tilemap_screen_to_world(const TileMap *m, int sx, int sy,
                             float *wx, float *wy);
void tilemap_render(const TileMap *m, int cam_x, int cam_y);
void tilemap_generate_hub(TileMap *m, int variant);
const char *tilemap_tile_name(int tile);

/* Генерация атласа и отрисовка реализованы в tilemap_part2.c. */
void tilemap_generate_atlas(void);
void tilemap_draw_tile(int tile, int sx, int sy, int height, unsigned int tint);

#endif