#ifndef UI_H
#define UI_H

#include "game.h"
#include "rides.h"

typedef enum {
    MENU_MAIN = 0,
    MENU_BUILD,
    MENU_BUILD_RIDES,
    MENU_BUILD_STALLS,
    MENU_BUILD_COASTER,
    MENU_BUILD_PATH,
    MENU_BUILD_SCENERY,
    MENU_RIDES,
    MENU_GUESTS,
    MENU_FINANCES,
    MENU_OPTIONS,
    MENU_SAVE,
    MENU_LOAD
} MenuType;

typedef struct {
    const char *label;
    int value;
    bool enabled;
} MenuItem;

typedef struct {
    MenuType type;
    const char *title;
    MenuItem *items;
    int item_count;
    int selected;
    int scroll_offset;
} Menu;

// Menu definitions
extern Menu BUILD_MENU;
extern Menu RIDES_MENU;
extern Menu MAIN_MENU;

// UI functions
void ui_init(void);
void ui_cleanup(void);
void ui_open_menu(Game *game, MenuType type);
void ui_close_menu(Game *game);
void ui_navigate_menu(Game *game, int direction);
void ui_select_menu_item(Game *game);
const char* ui_get_build_category_name(int category);
int ui_get_build_items_in_category(int category);
RideType ui_get_ride_type_for_menu_item(int category, int item);

#endif // UI_H
