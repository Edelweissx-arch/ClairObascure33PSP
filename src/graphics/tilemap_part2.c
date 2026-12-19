/* ============================================================================
 * tilemap_part2.c — генерация хабов и загрузка тайлов в VRAM (часть 2 из 2).
 *
 * ЧТО ДЕЛАЕТ:
 *   Генерирует изометрические карты хабов (Spring Meadows и т.д.) и загружает
 *   12 типов тайлов в VRAM. НЕ содержит tilemap_render — он в tilemap.c.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/graphics/ рядом с tilemap.c. Оба обязательны.
 * ==========================================================================*/

#include <string.h>
#include "tilemap.h"
#include "renderer.h"

void tilemap_generate_hub(TileMap *map, int variant)
{
    int x;
    int y;
    int idx;
    int tile;
    int flags;

    if (map == NULL) { return; }
    tilemap_init(map, 32, 32);

    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            idx = y * 32 + x;
            flags = TILE_FLAG_WALK;

            if (x < 2 || x > 29 || y < 2 || y > 29) {
                tile = TILE_WALL;
                flags = 0;
            } else if ((x + y) % 7 == 0) {
                tile = TILE_PATH;
            } else if ((x * 3 + y * 5) % 11 == 0) {
                tile = TILE_FLOWER;
            } else if (variant == 1 && (x + y) % 9 == 0) {
                tile = TILE_WATER;
                flags = 0;
            } else if (variant == 2 && x > 20 && y > 20) {
                tile = TILE_STONE;
            } else {
                tile = TILE_GRASS;
            }

            map->tiles[idx] = tile;
            map->flags[idx] = flags;
        }
    }
}
