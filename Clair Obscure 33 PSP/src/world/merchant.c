/* ============================================================================
 * merchant.c — лавка, покупка, продажа, инвентарь.
 *
 * ЧТО ДЕЛАЕТ:
 *   Регистрирует сцену GS_SHOP. Показывает список товаров с ценами и
 *   описаниями, покупает за золото, продаёт за половину цены, ведёт
 *   инвентарь партии. Инвентарь нужен квестам жестралов и бою.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/world/. Управление в лавке: вверх/вниз выбор,
 *   L/R переключение покупка-продажа, CROSS сделка, CIRCLE выход.
 * ==========================================================================*/

#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "merchant.h"
#include "../game/game_state.h"
#include "../game/scene_manager.h"
#include "../input/input_handler.h"
#include "../audio/audio_manager.h"
#include "../graphics/renderer.h"
#include "../graphics/sprite.h"

static const MerchantDef MERCHANTS[MERCHANT_COUNT] = {
    { 0, 10,  6, "MADAME ROUX",  "COLOUR FOR COURAGE, MONSIEUR." },
    { 3, 14,  8, "GESTRAL PEDLAR", "TRADE! TRADE IS A GAME TOO!" },
    { 5, 12, 12, "NEST KEEPER",  "STONES, TINTS, AND QUIET." },
    { 7, 12,  8, "OLD LUMIERE HAG", "I SELL WHAT THE PAINT SPARED." }
};

static const ShopItem ITEMS[SHOP_ITEM_COUNT] = {
    { "HEALING TINT",      40, 0, "RESTORES 60 HP TO ONE ALLY" },
    { "ENERGY TINT",       60, 0, "RESTORES 3 AP IN BATTLE" },
    { "REVIVE TINT",      150, 0, "RETURNS A FALLEN ALLY" },
    { "OCHRE PIGMENT",     30, 1, "PAINTS MERCY ON THE CANVAS" },
    { "INDIGO PIGMENT",    30, 1, "PAINTS SLEEP AND RUPTURE" },
    { "VERMILION PIGMENT", 45, 1, "PAINTS ANGER THAT BURNS" },
    { "CHROMA CATALYST",  120, 2, "UPGRADES A WEAPON ONE STEP" },
    { "POLISHED CATALYST",300, 2, "UPGRADES A WEAPON FAR" },
    { "EXPEDITION JOURNAL",90, 3, "WORDS LEFT BY THE THIRTY" },
    { "MUSIC RECORD",      75, 3, "A WALTZ FROM THE OLD CITY" },
    { "RAPIER EDGE",      220, 2, "KEEN STEEL FOR MAELLE" },
    { "BRASS ARM",        260, 2, "HEAVY PLATING FOR GUSTAVE" },
    { "FOCUS CHARM",      240, 2, "STEADIES THE HAND OF LUNE" },
    { "SCYTHE HAFT",      250, 2, "BALANCED WOOD FOR SCIEL" }
};

static const char *KIND_NAMES[4] = {
    "CONSUMABLE", "PIGMENT", "MATERIAL", "RELIC"
};

static int g_inventory[SHOP_ITEM_COUNT];
static int g_shop = 0;
static int g_index = 0;
static int g_top = 0;
static int g_selling = 0;
static char g_msg[64];
static int g_msg_timer = 0;
static int g_registered = 0;

static void shop_message(const char *text)
{
    strncpy(g_msg, text, sizeof(g_msg) - 1);
    g_msg[sizeof(g_msg) - 1] = '\0';
    g_msg_timer = 120;
}

void merchant_inventory_reset(void)
{
    int i;
    for (i = 0; i < SHOP_ITEM_COUNT; i++) {
        g_inventory[i] = 0;
    }
    g_inventory[0] = 3;
    g_inventory[1] = 1;
}

int merchant_inventory_count(int item)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return 0; }
    return g_inventory[item];
}

void merchant_inventory_add(int item, int amount)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return; }
    if (amount < 0) { amount = 0; }
    g_inventory[item] += amount;
    if (g_inventory[item] > 99) { g_inventory[item] = 99; }
}

int merchant_inventory_consume(int item, int amount)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return 0; }
    if (amount < 1) { amount = 1; }
    if (g_inventory[item] < amount) { return 0; }
    g_inventory[item] -= amount;
    return 1;
}

const char *merchant_item_name(int item)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return "UNKNOWN"; }
    return ITEMS[item].name;
}

const char *merchant_item_desc(int item)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return "NO DESCRIPTION"; }
    return ITEMS[item].desc;
}

int merchant_item_price(int item)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return 0; }
    return ITEMS[item].price;
}

int merchant_item_kind(int item)
{
    if (item < 0 || item >= SHOP_ITEM_COUNT) { return 0; }
    return ITEMS[item].kind;
}

const char *merchant_name(int index)
{
    if (index < 0 || index >= MERCHANT_COUNT) { return "PEDLAR"; }
    return MERCHANTS[index].name;
}

int merchant_find_near(int node, int x, int y)
{
    int i;
    int dx;
    int dy;
    for (i = 0; i < MERCHANT_COUNT; i++) {
        if (MERCHANTS[i].node != node) { continue; }
        dx = MERCHANTS[i].x - x;
        dy = MERCHANTS[i].y - y;
        if (dx < 0) { dx = -dx; }
        if (dy < 0) { dy = -dy; }
        if (dx <= 1 && dy <= 1) { return i; }
    }
    return -1;
}

void merchant_system_init(void)
{
    if (g_registered) { return; }
    merchant_inventory_reset();
    scene_manager_register(GS_SHOP, "SHOP",
                           merchant_scene_enter, NULL,
                           merchant_scene_update, merchant_scene_render);
    g_registered = 1;
}

void merchant_open(int index)
{
    if (index < 0 || index >= MERCHANT_COUNT) { return; }
    merchant_system_init();
    g_shop = index;
    g_index = 0;
    g_top = 0;
    g_selling = 0;
    g_msg[0] = '\0';
    g_msg_timer = 0;
    audio_play_sfx(SFX_CONFIRM);
    game_state_request(GS_SHOP);
}

void merchant_render_world(const TileMap *map, int node, int cam_x, int cam_y)
{
    int i;
    int sx;
    int sy;
    if (map == NULL) { return; }
    for (i = 0; i < MERCHANT_COUNT; i++) {
        if (MERCHANTS[i].node != node) { continue; }
        tilemap_world_to_screen(map, (float)MERCHANTS[i].x,
                                (float)MERCHANTS[i].y, 0.0f, &sx, &sy);
        sx += cam_x;
        sy += cam_y;
        if (sx < -40 || sx > 520 || sy < -60 || sy > 320) { continue; }
        renderer_rect((float)(sx - 14), (float)(sy - 6), 28.0f, 18.0f,
                      0xFF6B4A2Fu);
        renderer_rect((float)(sx - 14), (float)(sy - 10), 28.0f, 5.0f,
                      0xFFC9A227u);
        renderer_rect((float)(sx - 10), (float)(sy + 2), 6.0f, 6.0f,
                      0xFF27A2C9u);
        renderer_rect((float)(sx + 2), (float)(sy + 2), 6.0f, 6.0f,
                      0xFF2F33A8u);
        renderer_text(sx - 4, sy - 24, 1, 0xFFC9A227u, "$");
    }
}

void merchant_scene_enter(void)
{
    renderer_petals_reset();
    audio_play_music(MUSIC_LUMIERE);
    input_clear();
}

static void shop_trade(void)
{
    int price = ITEMS[g_index].price;
    if (!g_selling) {
        if (game_state_gold() < price) {
            shop_message("NOT ENOUGH GOLD");
            audio_play_sfx(SFX_CANCEL);
            return;
        }
        game_state_add_gold(-price);
        merchant_inventory_add(g_index, 1);
        shop_message("PURCHASED");
        audio_play_sfx(SFX_CHEST);
    } else {
        if (!merchant_inventory_consume(g_index, 1)) {
            shop_message("YOU HAVE NONE");
            audio_play_sfx(SFX_CANCEL);
            return;
        }
        game_state_add_gold(price / 2);
        shop_message("SOLD");
        audio_play_sfx(SFX_CONFIRM);
    }
}

void merchant_scene_update(void)
{
    renderer_petals_update();
    if (g_msg_timer > 0) { g_msg_timer--; }

    if (input_repeat(PSP_CTRL_UP)) {
        g_index = (g_index + SHOP_ITEM_COUNT - 1) % SHOP_ITEM_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_repeat(PSP_CTRL_DOWN)) {
        g_index = (g_index + 1) % SHOP_ITEM_COUNT;
        audio_play_sfx(SFX_CURSOR);
    }
    if (g_index < g_top) { g_top = g_index; }
    if (g_index >= g_top + SHOP_LIST_VISIBLE) {
        g_top = g_index - SHOP_LIST_VISIBLE + 1;
    }
    if (input_pressed(PSP_CTRL_LTRIGGER) || input_pressed(PSP_CTRL_RTRIGGER)) {
        g_selling = g_selling ? 0 : 1;
        audio_play_sfx(SFX_CURSOR);
    }
    if (input_pressed(PSP_CTRL_CROSS)) { shop_trade(); }
    if (input_pressed(PSP_CTRL_CIRCLE)) {
        audio_play_sfx(SFX_CANCEL);
        game_state_request(GS_WORLD);
    }
}

void merchant_scene_render(void)
{
    char line[80];
    int i;
    int row;
    int item;
    int y;

    renderer_gradient_v(0.0f, 0.0f, 480.0f, 272.0f, 0xFF2A2038u, 0xFF08070Cu);
    renderer_petals_draw();

    renderer_rect(0.0f, 0.0f, 480.0f, 22.0f, 0xE0080A10u);
    renderer_rect(0.0f, 21.0f, 480.0f, 1.0f, 0xFFC9A227u);
    renderer_text(6, 7, 1, 0xFFE8E4D8u, MERCHANTS[g_shop].name);
    snprintf(line, sizeof(line), "GOLD %d", game_state_gold());
    renderer_text_right(474, 7, 1, 0xFFC9A227u, line);

    renderer_text(6, 28, 1, 0xFF8C97A3u, MERCHANTS[g_shop].greeting);
    renderer_text(6, 44, 2, g_selling ? 0xFFA8332Fu : 0xFF3CA85Au,
                  g_selling ? "SELL" : "BUY");

    for (row = 0; row < SHOP_LIST_VISIBLE; row++) {
        item = g_top + row;
        if (item >= SHOP_ITEM_COUNT) { break; }
        y = 68 + row * 20;
        if (item == g_index) {
            renderer_rect(4.0f, (float)(y - 4), 472.0f, 16.0f, 0x5027A2C9u);
            renderer_rect_outline(4.0f, (float)(y - 4), 472.0f, 16.0f,
                                  1.0f, 0xFFC9A227u);
        }
        snprintf(line, sizeof(line), "%-19s x%-2d %4d G",
                 ITEMS[item].name, g_inventory[item],
                 g_selling ? (ITEMS[item].price / 2) : ITEMS[item].price);
        renderer_text(10, y, 1,
                      (item == g_index) ? 0xFFE8E4D8u : 0xFF8C97A3u, line);
        renderer_text_right(470, y, 1, 0xFF5A6068u,
                            KIND_NAMES[ITEMS[item].kind]);
    }

    renderer_rect(0.0f, 214.0f, 480.0f, 58.0f, 0xE0080A10u);
    renderer_rect(0.0f, 214.0f, 480.0f, 1.0f, 0xFFC9A227u);
    renderer_text(6, 222, 1, 0xFFE8E4D8u, merchant_item_desc(g_index));
    renderer_text(6, 238, 1, 0xFF5A6068u,
                  "UP DOWN SELECT   L R MODE   CROSS TRADE   CIRCLE LEAVE");
    if (g_msg_timer > 0 && g_msg[0] != '\0') {
        renderer_text(6, 254, 1, 0xFFC9A227u, g_msg);
    }
}