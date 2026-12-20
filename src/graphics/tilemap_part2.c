/* ============================================================================
 * tilemap_part2.c — генерация хабов и расстановка плейсхолдеров.
 *
 * ЧТО ДЕЛАЕТ:
 *   Строит карту 32x32: рамка стен, дороги, вода/камень по варианту узла.
 *   Расставляет объекты (деревья, кусты, дома, ворота...) детерминированно
 *   от (x,y,variant) — при повторном входе в узел layout тот же самый.
 *   Центральная площадь оставлена пустой под NPC, прилавки и героя.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/ рядом с tilemap.c.
 * ==========================================================================*/

#include <stddef.h>
#include "tilemap.h"

static unsigned int hub_hash(int x, int y, int v)
{
    unsigned int h = (unsigned int)(x * 73856093);
    h ^= (unsigned int)(y * 19349663);
    h ^= (unsigned int)(v * 83492791);
    h ^= h >> 13;
    h *= 1274126177u;
    h ^= h >> 16;
    return h;
}

static int in_plaza(int x, int y)
{
    return (x >= 5 && x <= 15 && y >= 5 && y <= 14) ? 1 : 0;
}

void tilemap_generate_hub(TileMap *map, int variant)
{
    int x;
    int y;
    int tile;
    int flags;
    int prop;
    unsigned int h;

    if (map == NULL) { return; }
    tilemap_init(map, 32, 32);

    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            h = hub_hash(x, y, variant);
            tile = TILE_GRASS;
            flags = TILE_FLAG_WALK | TILE_FLAG_ENCOUNTER;
            prop = PROP_NONE;

            if (x < 2 || x > 29 || y < 2 || y > 29) {
                tile = TILE_WALL;
                flags = 0;
            } else if (x == 16 || y == 16) {
                tile = TILE_PATH;
            } else if ((x + y) % 11 == 0) {
                tile = TILE_PATH;
            } else if (variant == 1 && x > 19 && y < 12) {
                tile = TILE_WATER;
                flags = 0;
                if ((h & 3u) == 0u) { prop = PROP_REEDS; }
            } else if (variant == 2 && x > 18 && y > 18) {
                tile = TILE_STONE;
                if ((h & 7u) == 0u) { prop = PROP_ROCK; }
            } else if (variant >= 7 && (x * 3 + y * 5) % 13 == 0) {
                tile = TILE_STONE;
                if ((h & 7u) == 0u) { prop = PROP_ROCK; }
            } else if ((h % 17u) == 0u) {
                tile = TILE_FLOWER;
                prop = PROP_FLOWERS;
            }

            if (tile == TILE_GRASS && !in_plaza(x, y)) {
                if ((h % 23u) == 0u) { prop = PROP_TREE; }
                else if ((h % 19u) == 0u) { prop = PROP_BUSH; }
                else if ((h % 97u) == 0u) { prop = PROP_STUMP; }
            }

            if (variant == 3 && !in_plaza(x, y) && (h % 61u) == 0u &&
                tile == TILE_GRASS) {
                tile = TILE_WOOD;
                prop = PROP_HOUSE;
            }

            tilemap_set(map, x, y, tile, 0, flags);
            if (prop != PROP_NONE) { tilemap_prop_set(map, x, y, prop); }
        }
    }

    /* Площадь: чисто, проходимо, без случайных боёв под ногами NPC. */
    for (y = 6; y <= 13; y++) {
        for (x = 6; x <= 14; x++) {
            tilemap_set(map, x, y, TILE_GRASS, 0, TILE_FLAG_WALK);
            tilemap_prop_set(map, x, y, PROP_NONE);
        }
    }
    tilemap_set(map, 10, 10, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_set(map, 11, 10, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_set(map, 10, 11, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_set(map, 11, 11, TILE_PATH, 0, TILE_FLAG_WALK);

    /* Ворота-плейсхолдеры на четырёх выходах. */
    tilemap_set(map, 3, 16, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 3, 16, PROP_GATE);
    tilemap_set(map, 28, 16, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 28, 16, PROP_GATE);
    tilemap_set(map, 16, 3, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 16, 3, PROP_GATE);
    tilemap_set(map, 16, 28, TILE_PATH, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 16, 28, PROP_GATE);

    /* Сундук и указатель рядом со стартом. */
    tilemap_set(map, 13, 7, TILE_GRASS, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 13, 7, PROP_CHEST);
    tilemap_set(map, 7, 12, TILE_GRASS, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 7, 12, PROP_SIGN);

    /* Стартовая точка героя всегда свободна. */
    tilemap_set(map, 8, 8, TILE_GRASS, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 8, 8, PROP_NONE);
}
