#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ncurses.h>
#include "rides.h"
#include "park.h"
#include "finance.h"

const RideDefinition RIDE_DEFS[] = {
    [RIDE_TYPE_NONE] = {"None", RIDE_TYPE_NONE, 0, 0, 0, 0, 0, 0, 0, 0, ' ', 0, false},
    // Gentle rides
    [RIDE_TYPE_CAROUSEL] = {"Carousel", RIDE_TYPE_CAROUSEL, 2800, 50, 3, 3, 16, 40, 10, 5, 'C', COLOR_CYAN, false},
    [RIDE_TYPE_FERRIS_WHEEL] = {"Ferris Wheel", RIDE_TYPE_FERRIS_WHEEL, 4500, 60, 4, 4, 24, 50, 15, 5, 'F', COLOR_YELLOW, false},
    [RIDE_TYPE_OBSERVATION_TOWER] = {"Observation Tower", RIDE_TYPE_OBSERVATION_TOWER, 5000, 70, 2, 2, 20, 45, 20, 10, 'T', COLOR_WHITE, false},
    [RIDE_TYPE_MINI_TRAIN] = {"Mini Train", RIDE_TYPE_MINI_TRAIN, 3500, 55, 2, 6, 30, 50, 10, 5, 't', COLOR_GREEN, false},
    [RIDE_TYPE_MONORAIL] = {"Monorail", RIDE_TYPE_MONORAIL, 8000, 100, 2, 8, 40, 55, 15, 5, 'M', COLOR_BLUE, false},
    // Thrill rides
    [RIDE_TYPE_BUMPER_CARS] = {"Bumper Cars", RIDE_TYPE_BUMPER_CARS, 3500, 60, 4, 4, 12, 55, 40, 10, 'B', COLOR_MAGENTA, false},
    [RIDE_TYPE_SWINGING_SHIP] = {"Swinging Ship", RIDE_TYPE_SWINGING_SHIP, 4000, 65, 3, 5, 20, 60, 50, 25, 'S', COLOR_RED, false},
    [RIDE_TYPE_SCRAMBLER] = {"Scrambler", RIDE_TYPE_SCRAMBLER, 3200, 55, 3, 3, 16, 55, 45, 20, 's', COLOR_CYAN, false},
    [RIDE_TYPE_DROP_TOWER] = {"Drop Tower", RIDE_TYPE_DROP_TOWER, 6500, 80, 2, 2, 12, 70, 80, 30, 'D', COLOR_RED, false},
    [RIDE_TYPE_LAUNCHED_FREEFALL] = {"Launched Freefall", RIDE_TYPE_LAUNCHED_FREEFALL, 7000, 85, 2, 2, 8, 75, 90, 35, 'L', COLOR_RED, false},
    // Water rides
    [RIDE_TYPE_LOG_FLUME] = {"Log Flume", RIDE_TYPE_LOG_FLUME, 5500, 75, 3, 8, 20, 65, 40, 15, 'l', COLOR_BLUE, false},
    [RIDE_TYPE_RIVER_RAPIDS] = {"River Rapids", RIDE_TYPE_RIVER_RAPIDS, 6000, 80, 4, 10, 24, 70, 45, 20, 'r', COLOR_BLUE, false},
    [RIDE_TYPE_SPLASH_BOATS] = {"Splash Boats", RIDE_TYPE_SPLASH_BOATS, 5000, 70, 3, 7, 16, 60, 35, 15, 'b', COLOR_BLUE, false},
    // Coaster placeholder
    [RIDE_TYPE_COASTER] = {"Roller Coaster", RIDE_TYPE_COASTER, 0, 0, 0, 0, 0, 0, 0, 0, 'R', COLOR_RED, false},
    // Stalls
    [RIDE_TYPE_FOOD_STALL] = {"Food Stall", RIDE_TYPE_FOOD_STALL, 800, 20, 1, 1, 0, 0, 0, 0, 'f', COLOR_YELLOW, true},
    [RIDE_TYPE_DRINK_STALL] = {"Drink Stall", RIDE_TYPE_DRINK_STALL, 700, 15, 1, 1, 0, 0, 0, 0, 'd', COLOR_CYAN, true},
    [RIDE_TYPE_ICE_CREAM_STALL] = {"Ice Cream", RIDE_TYPE_ICE_CREAM_STALL, 600, 20, 1, 1, 0, 0, 0, 0, 'i', COLOR_WHITE, true},
    [RIDE_TYPE_SOUVENIR_STALL] = {"Souvenir Stall", RIDE_TYPE_SOUVENIR_STALL, 900, 25, 1, 1, 0, 0, 0, 0, '$', COLOR_MAGENTA, true},
    [RIDE_TYPE_RESTROOM] = {"Restroom", RIDE_TYPE_RESTROOM, 500, 30, 1, 1, 0, 0, 0, 0, 'W', COLOR_WHITE, true},
    [RIDE_TYPE_FIRST_AID] = {"First Aid", RIDE_TYPE_FIRST_AID, 1000, 40, 1, 1, 0, 0, 0, 0, '+', COLOR_RED, true},
    [RIDE_TYPE_INFO_KIOSK] = {"Info Kiosk", RIDE_TYPE_INFO_KIOSK, 400, 10, 1, 1, 0, 0, 0, 0, '?', COLOR_BLUE, true},
    [RIDE_TYPE_ATM] = {"ATM", RIDE_TYPE_ATM, 600, 5, 1, 1, 0, 0, 0, 0, 'A', COLOR_GREEN, true},
};

void rides_init(Game *game) {
    for (int i = 0; i < MAX_RIDES; i++) {
        game->rides[i].id = -1;
    }
    game->ride_count = 0;
}

Ride* ride_create(Game *game, RideType type, int x, int y) {
    if (!ride_can_place(game, type, x, y)) return NULL;

    const RideDefinition *def = &RIDE_DEFS[type];

    // Check if we can afford it
    if (!finance_can_afford(game, def->build_cost)) {
        game_show_message(game, "Not enough cash!");
        return NULL;
    }

    // Find free slot
    int slot = -1;
    for (int i = 0; i < MAX_RIDES; i++) {
        if (game->rides[i].id < 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        game_show_message(game, "Maximum rides reached!");
        return NULL;
    }

    Ride *ride = &game->rides[slot];
    ride->id = slot;
    ride->type = type;
    snprintf(ride->name, sizeof(ride->name), "%s %d", def->name, slot + 1);
    ride->x = x;
    ride->y = y;
    ride->width = def->width;
    ride->height = def->height;
    ride->status = RIDE_STATUS_CLOSED;
    ride->price = def->is_stall ? 20 : 30;  // Default price
    ride->excitement = def->base_excitement;
    ride->intensity = def->base_intensity;
    ride->nausea = def->base_nausea;
    ride->customers_today = 0;
    ride->customers_total = 0;
    ride->income_today = 0;
    ride->income_total = 0;
    ride->queue_length = 0;
    ride->breakdown_chance = 5;
    ride->time_since_inspection = 0;
    ride->has_entrance = false;
    ride->has_exit = false;
    ride->coaster_id = -1;

    // Place ride on map
    for (int dy = 0; dy < ride->height; dy++) {
        for (int dx = 0; dx < ride->width; dx++) {
            Tile *tile = park_get_tile(game->park, x + dx, y + dy);
            if (tile) {
                tile->type = TILE_RIDE;
                tile->ride_id = slot;
            }
        }
    }

    // Deduct cost
    finance_spend(game, def->build_cost);

    game->ride_count++;
    game_show_message(game, "Ride built!");

    return ride;
}

void ride_destroy(Game *game, int ride_id) {
    if (ride_id < 0 || ride_id >= MAX_RIDES) return;

    Ride *ride = &game->rides[ride_id];
    if (ride->id < 0) return;

    // Remove from map
    for (int dy = 0; dy < ride->height; dy++) {
        for (int dx = 0; dx < ride->width; dx++) {
            Tile *tile = park_get_tile(game->park, ride->x + dx, ride->y + dy);
            if (tile && tile->ride_id == ride_id) {
                tile->type = TILE_GRASS;
                tile->ride_id = -1;
            }
        }
    }

    ride->id = -1;
    game->ride_count--;
}

void ride_update(Game *game, Ride *ride) {
    if (ride->id < 0) return;

    const RideDefinition *def = &RIDE_DEFS[ride->type];

    // Deduct running costs (per tick, scaled)
    if (ride->status == RIDE_STATUS_OPEN) {
        // Running cost is per month, we tick ~4320 times per month
        // So divide by 4320 and apply occasionally
        if (game->tick_count % 100 == 0) {
            int cost = def->running_cost / 43;  // Rough approximation
            finance_add_expense(game, cost, "ride_running");
        }
    }

    // Random breakdown chance
    if (ride->status == RIDE_STATUS_OPEN && !def->is_stall) {
        ride->time_since_inspection++;
        if (ride->time_since_inspection > 1000) {
            if (rand() % 1000 < ride->breakdown_chance) {
                ride->status = RIDE_STATUS_BROKEN;
                game_show_message(game, "Ride has broken down!");
            }
        }
    }

    // Auto-repair after some time
    if (ride->status == RIDE_STATUS_BROKEN) {
        if (rand() % 100 < 5) {
            ride->status = RIDE_STATUS_OPEN;
            ride->time_since_inspection = 0;
            game_show_message(game, "Ride repaired!");
        }
    }
}

void ride_open(Ride *ride) {
    if (ride->status == RIDE_STATUS_BROKEN) return;
    ride->status = RIDE_STATUS_OPEN;
}

void ride_close(Ride *ride) {
    ride->status = RIDE_STATUS_CLOSED;
}

void ride_set_price(Ride *ride, int price) {
    if (price < 0) price = 0;
    if (price > 200) price = 200;
    ride->price = price;
}

const char* ride_get_status_string(RideStatus status) {
    switch (status) {
        case RIDE_STATUS_CLOSED: return "Closed";
        case RIDE_STATUS_OPEN: return "Open";
        case RIDE_STATUS_TESTING: return "Testing";
        case RIDE_STATUS_BROKEN: return "Broken!";
        default: return "Unknown";
    }
}

const RideDefinition* ride_get_definition(RideType type) {
    if (type < 0 || type >= RIDE_TYPE_COUNT) return NULL;
    return &RIDE_DEFS[type];
}

int ride_calculate_excitement(Ride *ride) {
    int base = RIDE_DEFS[ride->type].base_excitement;
    // Add bonuses for scenery, etc.
    return base;
}

int ride_calculate_intensity(Ride *ride) {
    int base = RIDE_DEFS[ride->type].base_intensity;
    return base;
}

int ride_calculate_nausea(Ride *ride) {
    int base = RIDE_DEFS[ride->type].base_nausea;
    return base;
}

bool ride_can_place(Game *game, RideType type, int x, int y) {
    const RideDefinition *def = &RIDE_DEFS[type];

    for (int dy = 0; dy < def->height; dy++) {
        for (int dx = 0; dx < def->width; dx++) {
            if (!park_can_build(game->park, x + dx, y + dy)) {
                return false;
            }
        }
    }

    return true;
}
