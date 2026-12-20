/* ============================================================================
 * tilemap.h — изометрическая карта: тайлы-ромбы 32x16 + слой объектов.
 *
 * ГЕОМЕТРИЯ:
 *   Строка r (0..15): d = (r<8)? r : 15-r;  half = 2*d+1;  ширина = 2*half.
 *   Сумма ширин = 256 = площадь ромба 32x16 -> тайлы стыкуются идеально,
 *   без щелей и без нахлёста. Никаких дробных координат.
 *
 * СЛОЙ PROP:
 *   Плейсхолдеры под будущие текстуры (дерево, куст, дом...). Каждый
 *   рисуется силуэтом и помечается буквой. Заменяется на арт без изменения
 *   логики карты.
 *
 * ТЕКСТУРЫ:
 *   tilemap_set_texture_mode(1) переключает отрисовку на атлас 256x256
 *   (ячейки 32x16, 8 в ряд). Пока атласа нет — режим выключен.
 * ==========================================================================*/

#ifndef CO_TILEMAP_H
#define CO_TILEMAP_H

#define TILEMAP_MAX_W   64
#define TILEMAP_MAX_H   64
#define TILEMAP_CELLS   (TILEMAP_MAX_W * TILEMAP_MAX_H)

#define TILE_W          32
#define TILE_H          16

enum {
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
};

enum {
    PROP_NONE = 0,
    PROP_TREE,
    PROP_BUSH,
    PROP_ROCK,
    PROP_FLOWERS,
    PROP_HOUSE,
    PROP_CHEST,
    PROP_SIGN,
    PROP_GATE,
    PROP_REEDS,
    PROP_STUMP,
    PROP_COUNT
};

#define TILE_FLAG_WALK       1
#define TILE_FLAG_ENCOUNTER  2
#define TILE_FLAG_BLOCK      4

typedef struct {
    int w;
    int h;
    int origin_x;
    int origin_y;
    unsigned char tiles[TILEMAP_CELLS];
    unsigned char flags[TILEMAP_CELLS];
    unsigned char prop[TILEMAP_CELLS];
} TileMap;

void tilemap_system_init(void);
int  tilemap_system_ready(void);

void tilemap_init(TileMap *map, int w, int h);
void tilemap_set(TileMap *map, int x, int y, int tile, int variant, int flags);
int  tilemap_get(const TileMap *map, int x, int y);
int  tilemap_flags_at(const TileMap *map, int x, int y);
int  tilemap_walkable(const TileMap *map, int x, int y);

void tilemap_prop_set(TileMap *map, int x, int y, int prop);
int  tilemap_prop_get(const TileMap *map, int x, int y);

void tilemap_world_to_screen(const TileMap *map, float wx, float wy,
                             float wz, int *sx, int *sy);
void tilemap_screen_to_world(const TileMap *map, int sx, int sy,
                             float *wx, float *wy);

void tilemap_render(const TileMap *map, int cam_x, int cam_y);

int  tilemap_markers(void);
void tilemap_set_markers(int on);

int  tilemap_texture_mode(void);
void tilemap_set_texture_mode(int on);
void tilemap_tile_uv(int tile, float *u0, float *v0, float *u1, float *v1);

const char *tilemap_tile_name(int tile);
const char *tilemap_prop_name(int prop);

/* Реализовано в tilemap_part2.c */
void tilemap_generate_hub(TileMap *map, int variant);

#endif
