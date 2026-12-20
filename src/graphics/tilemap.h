/* ============================================================================
 * tilemap.h — изометрическая карта: ромбы 32x16 + слой объектов.
 *
 * ГЕОМЕТРИЯ БЕЗ ШВОВ:
 *   8 строк по 2 px. Строка r: d = (r<4)? r : 7-r;  half = 4*d+2.
 *   Сумма площадей = 256 = площадь ромба 32x16 -> идеальная стыковка.
 *   Все координаты целые, узор считается от (x,y) тайла.
 *
 * ОБЪЕКТЫ (prop) — плейсхолдеры под будущий арт: дерево, куст, камень,
 *   цветы, дом, сундук, указатель, ворота, камыш, пень.
 * ==========================================================================*/

#ifndef CO_TILEMAP_H
#define CO_TILEMAP_H

#define TILEMAP_MAX_W   64
#define TILEMAP_MAX_H   64
#define TILEMAP_CELLS   (TILEMAP_MAX_W * TILEMAP_MAX_H)

#define TILE_W          32
#define TILE_H          16

enum {
    TILE_VOID = 0, TILE_GRASS, TILE_STONE, TILE_WATER, TILE_SAND, TILE_WOOD,
    TILE_PAINT_OCHRE, TILE_PAINT_INDIGO, TILE_PAINT_VERMILION,
    TILE_FLOWER, TILE_PATH, TILE_WALL, TILE_COUNT
};

enum {
    PROP_NONE = 0, PROP_TREE, PROP_BUSH, PROP_ROCK, PROP_FLOWERS, PROP_HOUSE,
    PROP_CHEST, PROP_SIGN, PROP_GATE, PROP_REEDS, PROP_STUMP, PROP_COUNT
};

#define TILE_FLAG_WALK       1
#define TILE_FLAG_ENCOUNTER  2
#define TILE_FLAG_BLOCK      4

typedef struct {
    int w, h;
    int origin_x, origin_y;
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

const char *tilemap_tile_name(int tile);
const char *tilemap_prop_name(int prop);

/* Реализовано в tilemap_part2.c */
void tilemap_generate_hub(TileMap *map, int variant);

#endif
