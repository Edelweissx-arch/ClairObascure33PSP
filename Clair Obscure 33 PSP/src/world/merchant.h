/* ============================================================================
 * merchant.h — торговцы, лавки и инвентарь партии.
 *
 * ЧТО ТУТ:
 *   14 предметов с ценами и описаниями, 4 торговца по узлам, инвентарь
 *   на 14 слотов. Лавка — отдельная сцена GS_SHOP с покупкой и продажей.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   merchant_system_init() один раз (регистрирует сцену GS_SHOP).
 *   merchant_find_near() ищет прилавок рядом с героем.
 *   merchant_open(index) переводит игру в лавку.
 * ==========================================================================*/

#ifndef CO_MERCHANT_H
#define CO_MERCHANT_H

#include "../graphics/tilemap.h"

#define MERCHANT_COUNT      4
#define SHOP_ITEM_COUNT     14
#define SHOP_LIST_VISIBLE   7

typedef struct {
    int         node;
    int         x;
    int         y;
    const char *name;
    const char *greeting;
} MerchantDef;

typedef struct {
    const char *name;
    int         price;
    int         kind;      /* 0 расходник, 1 пигмент, 2 материал, 3 реликвия */
    const char *desc;
} ShopItem;

void merchant_system_init(void);
int  merchant_find_near(int node, int x, int y);
const char *merchant_name(int index);
void merchant_open(int index);
void merchant_render_world(const TileMap *map, int node, int cam_x, int cam_y);

int  merchant_inventory_count(int item);
void merchant_inventory_add(int item, int amount);
int  merchant_inventory_consume(int item, int amount);
void merchant_inventory_reset(void);

const char *merchant_item_name(int item);
const char *merchant_item_desc(int item);
int  merchant_item_price(int item);
int  merchant_item_kind(int item);

void merchant_scene_enter(void);
void merchant_scene_update(void);
void merchant_scene_render(void);

#endif