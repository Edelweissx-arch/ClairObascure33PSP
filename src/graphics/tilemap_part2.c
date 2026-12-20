/* ============================================================================
 * tilemap_part2.c — генерация локаций по биомам.
 *
 * ИСПРАВЛЕНО:
 *   - Город (BIO_CITY) и гавань: НЕТ случайных домов/указателей/пней,
 *     которые перегораживали улицы и не давали выйти из Люмьера.
 *   - Городские тайлы без TILE_FLAG_ENCOUNTER: в городе нет случайных боёв.
 *   - Сундук, указатель и ворота ставятся ПОСЛЕ расчистки площади.
 * ==========================================================================*/

#include <stddef.h>
#include "tilemap.h"

static unsigned int hh(int x, int y, int v)
{
    unsigned int h = (unsigned int)x * 73856093u;
    h ^= (unsigned int)y * 19349663u;
    h ^= (unsigned int)v * 83492791u;
    h ^= h >> 13;
    h *= 1274126177u;
    h ^= h >> 16;
    return h;
}

static int plaza(int x, int y)
{
    return (x >= 5 && x <= 15 && y >= 5 && y <= 14) ? 1 : 0;
}

void tilemap_generate_hub(TileMap *map, int variant)
{
    int x, y, tile, flags, prop;
    unsigned int h;
    int ground = TILE_GRASS;
    int hard = TILE_PATH;
    int liquid = TILE_WATER;
    int rough = TILE_STONE;
    int tree = PROP_TREE;
    int small = PROP_BUSH;
    int city = (variant == 0 || variant == 1) ? 1 : 0;

    if (map == NULL) { return; }

    switch (variant) {
        case 0:  ground = TILE_WOOD;  hard = TILE_STONE; break;
        case 1:  ground = TILE_WOOD;  hard = TILE_STONE; break;
        case 2:  ground = TILE_SAND;  tree = PROP_REEDS; small = PROP_ROCK; break;
        case 3:  ground = TILE_STONE; tree = PROP_ROCK;  small = PROP_BUSH; break;
        case 4:  ground = TILE_GRASS; hard = TILE_WOOD;  tree = PROP_HOUSE; small = PROP_BUSH; break;
        case 5:  ground = TILE_STONE; tree = PROP_ROCK;  small = PROP_STUMP; break;
        case 6:  ground = TILE_GRASS; hard = TILE_SAND;  break;
        case 7:  ground = TILE_STONE; tree = PROP_ROCK;  small = PROP_STUMP; break;
        case 9:  ground = TILE_STONE; liquid = TILE_WATER; tree = PROP_ROCK; small = PROP_STUMP; break;
        case 10: ground = TILE_SAND;  tree = PROP_REEDS; small = PROP_FLOWERS; break;
        case 11: ground = TILE_STONE; tree = PROP_ROCK;  small = PROP_STUMP; break;
        case 12: ground = TILE_STONE; tree = PROP_HOUSE; small = PROP_SIGN; break;
        case 13: ground = TILE_SAND;  tree = PROP_STUMP; small = PROP_FLOWERS; break;
        case 14: ground = TILE_STONE; tree = PROP_ROCK;  small = PROP_STUMP; break;
        default: break;
    }

    tilemap_init(map, 32, 32);

    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            h = hh(x, y, variant);
            tile = ground;
            flags = TILE_FLAG_WALK | (city ? 0 : TILE_FLAG_ENCOUNTER);
            prop = PROP_NONE;

            if (x < 2 || x > 29 || y < 2 || y > 29) {
                tile = TILE_WALL; flags = 0;
            } else if (x == 16 || y == 16 || (x + y) % 11 == 0) {
                tile = hard;
            } else if (!city && (variant == 2 || variant == 10) &&
                       x > 19 && y < 12) {
                tile = liquid; flags = 0;
                if ((h & 3u) == 0u) { prop = PROP_REEDS; }
            } else if (!city && (variant == 5 || variant == 11 || variant == 14) &&
                       x > 18 && y > 18) {
                tile = rough;
                if ((h & 7u) == 0u) { prop = PROP_ROCK; }
            } else if ((h % 17u) == 0u) {
                tile = TILE_FLOWER; prop = PROP_FLOWERS;
            }

            /* В городе никаких случайных блокеров: улицы проходимы. */
            if (!city && tile == ground && !plaza(x, y)) {
                if ((h % 23u) == 0u) { prop = tree; }
                else if ((h % 19u) == 0u) { prop = small; }
                else if ((h % 97u) == 0u) { prop = PROP_STUMP; }
            }
            if (!city && (variant == 4 || variant == 12) && !plaza(x, y) &&
                (h % 61u) == 0u && tile == ground) {
                tile = TILE_WOOD; prop = PROP_HOUSE;
            }

            tilemap_set(map, x, y, tile, 0, flags);
            if (prop != PROP_NONE) { tilemap_prop_set(map, x, y, prop); }
        }
    }

    for (y = 6; y <= 13; y++) {
        for (x = 6; x <= 14; x++) {
            tilemap_set(map, x, y, ground, 0,
                        city ? TILE_FLAG_WALK
                             : (TILE_FLAG_WALK | TILE_FLAG_ENCOUNTER));
            tilemap_prop_set(map, x, y, PROP_NONE);
        }
    }
    tilemap_set(map, 10, 10, hard, 0, TILE_FLAG_WALK);
    tilemap_set(map, 11, 10, hard, 0, TILE_FLAG_WALK);
    tilemap_set(map, 10, 11, hard, 0, TILE_FLAG_WALK);
    tilemap_set(map, 11, 11, hard, 0, TILE_FLAG_WALK);

    tilemap_set(map, 3, 16, hard, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 3, 16, PROP_GATE);
    tilemap_set(map, 28, 16, hard, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 28, 16, PROP_GATE);
    tilemap_set(map, 16, 3, hard, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 16, 3, PROP_GATE);
    tilemap_set(map, 16, 28, hard, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 16, 28, PROP_GATE);

    tilemap_set(map, 13, 7, ground, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 13, 7, PROP_CHEST);
    tilemap_set(map, 7, 12, ground, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 7, 12, PROP_SIGN);

    tilemap_set(map, 8, 8, ground, 0, TILE_FLAG_WALK);
    tilemap_prop_set(map, 8, 8, PROP_NONE);
}
