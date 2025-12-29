#include <stdlib.h>
#include "ui.h"
#include "rides.h"

// Build menu items
static MenuItem build_items[] = {
    {"Paths & Scenery", 0, true},
    {"Gentle Rides", 1, true},
    {"Thrill Rides", 2, true},
    {"Water Rides", 3, true},
    {"Roller Coasters", 4, true},
    {"Shops & Stalls", 5, true},
};

Menu BUILD_MENU = {
    .type = MENU_BUILD,
    .title = "Build",
    .items = build_items,
    .item_count = 6,
    .selected = 0,
    .scroll_offset = 0
};

// Main menu items
static MenuItem main_items[] = {
    {"New Game", 0, true},
    {"Load Game", 1, true},
    {"Options", 2, true},
    {"Quit", 3, true},
};

Menu MAIN_MENU = {
    .type = MENU_MAIN,
    .title = "Main Menu",
    .items = main_items,
    .item_count = 4,
    .selected = 0,
    .scroll_offset = 0
};

void ui_init(void) {
    // Initialize UI state
}

void ui_cleanup(void) {
    // Cleanup UI resources
}

void ui_open_menu(Game *game, MenuType type) {
    switch (type) {
        case MENU_BUILD:
            game->state = GAME_STATE_BUILD_MENU;
            break;
        case MENU_FINANCES:
            game->state = GAME_STATE_FINANCES;
            break;
        default:
            break;
    }
}

void ui_close_menu(Game *game) {
    game->state = GAME_STATE_PLAYING;
}

void ui_navigate_menu(Game *game, int direction) {
    Menu *menu = NULL;

    switch (game->state) {
        case GAME_STATE_BUILD_MENU:
            menu = &BUILD_MENU;
            break;
        case GAME_STATE_MENU:
            menu = &MAIN_MENU;
            break;
        default:
            return;
    }

    if (!menu) return;

    menu->selected += direction;
    if (menu->selected < 0) {
        menu->selected = menu->item_count - 1;
    } else if (menu->selected >= menu->item_count) {
        menu->selected = 0;
    }

    game->selected_menu_item = menu->selected;
}

void ui_select_menu_item(Game *game) {
    // Handle menu selection based on current state
    switch (game->state) {
        case GAME_STATE_MENU:
            switch (MAIN_MENU.selected) {
                case 0:  // New Game
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 3:  // Quit
                    game->running = false;
                    break;
                default:
                    break;
            }
            break;

        case GAME_STATE_BUILD_MENU:
            // Handle build menu selection
            game->selected_build_item = BUILD_MENU.selected;
            break;

        default:
            break;
    }
}

const char* ui_get_build_category_name(int category) {
    switch (category) {
        case 0: return "Paths & Scenery";
        case 1: return "Gentle Rides";
        case 2: return "Thrill Rides";
        case 3: return "Water Rides";
        case 4: return "Roller Coasters";
        case 5: return "Shops & Stalls";
        default: return "Unknown";
    }
}

int ui_get_build_items_in_category(int category) {
    switch (category) {
        case 0: return 3;   // Path, Scenery, Fence
        case 1: return 5;   // Carousel, Ferris Wheel, etc.
        case 2: return 5;   // Bumper Cars, etc.
        case 3: return 3;   // Log Flume, etc.
        case 4: return 6;   // Different coaster types
        case 5: return 8;   // All stalls
        default: return 0;
    }
}

RideType ui_get_ride_type_for_menu_item(int category, int item) {
    switch (category) {
        case 1:  // Gentle rides
            switch (item) {
                case 0: return RIDE_TYPE_CAROUSEL;
                case 1: return RIDE_TYPE_FERRIS_WHEEL;
                case 2: return RIDE_TYPE_OBSERVATION_TOWER;
                case 3: return RIDE_TYPE_MINI_TRAIN;
                case 4: return RIDE_TYPE_MONORAIL;
                default: return RIDE_TYPE_NONE;
            }

        case 2:  // Thrill rides
            switch (item) {
                case 0: return RIDE_TYPE_BUMPER_CARS;
                case 1: return RIDE_TYPE_SWINGING_SHIP;
                case 2: return RIDE_TYPE_SCRAMBLER;
                case 3: return RIDE_TYPE_DROP_TOWER;
                case 4: return RIDE_TYPE_LAUNCHED_FREEFALL;
                default: return RIDE_TYPE_NONE;
            }

        case 3:  // Water rides
            switch (item) {
                case 0: return RIDE_TYPE_LOG_FLUME;
                case 1: return RIDE_TYPE_RIVER_RAPIDS;
                case 2: return RIDE_TYPE_SPLASH_BOATS;
                default: return RIDE_TYPE_NONE;
            }

        case 5:  // Stalls
            switch (item) {
                case 0: return RIDE_TYPE_FOOD_STALL;
                case 1: return RIDE_TYPE_DRINK_STALL;
                case 2: return RIDE_TYPE_ICE_CREAM_STALL;
                case 3: return RIDE_TYPE_SOUVENIR_STALL;
                case 4: return RIDE_TYPE_RESTROOM;
                case 5: return RIDE_TYPE_FIRST_AID;
                case 6: return RIDE_TYPE_INFO_KIOSK;
                case 7: return RIDE_TYPE_ATM;
                default: return RIDE_TYPE_NONE;
            }

        default:
            return RIDE_TYPE_NONE;
    }
}
