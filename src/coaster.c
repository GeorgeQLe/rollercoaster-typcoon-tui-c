#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "coaster.h"
#include "rides.h"
#include "park.h"
#include "finance.h"

const TrackDefinition TRACK_DEFS[] = {
    [TRACK_NONE] = {"None", ' ', 0, 0, false, 0},
    [TRACK_STATION] = {"Station", '=', 500, 0, false, 1},
    [TRACK_STRAIGHT] = {"Straight", '-', 100, 0, false, 1},
    [TRACK_STRAIGHT_UP] = {"Straight Up", '|', 150, 1, false, 1},
    [TRACK_STRAIGHT_DOWN] = {"Straight Down", '|', 150, -1, false, 1},
    [TRACK_TURN_LEFT] = {"Turn Left", '/', 120, 0, false, 1},
    [TRACK_TURN_RIGHT] = {"Turn Right", '\\', 120, 0, false, 1},
    [TRACK_SLOPE_UP] = {"Slope Up", '/', 180, 1, false, 2},
    [TRACK_SLOPE_DOWN] = {"Slope Down", '\\', 180, -1, false, 2},
    [TRACK_SMALL_LOOP] = {"Small Loop", 'O', 800, 0, true, 4},
    [TRACK_LARGE_LOOP] = {"Large Loop", 'O', 1200, 0, true, 6},
    [TRACK_CORKSCREW_LEFT] = {"Corkscrew L", '@', 600, 0, true, 3},
    [TRACK_CORKSCREW_RIGHT] = {"Corkscrew R", '@', 600, 0, true, 3},
    [TRACK_HELIX_LEFT] = {"Helix Left", 'H', 400, -1, false, 4},
    [TRACK_HELIX_RIGHT] = {"Helix Right", 'H', 400, -1, false, 4},
    [TRACK_BARREL_ROLL] = {"Barrel Roll", '*', 700, 0, true, 2},
    [TRACK_HALF_LOOP] = {"Half Loop", 'U', 500, 2, true, 3},
    [TRACK_BRAKES] = {"Brakes", '#', 200, 0, false, 1},
    [TRACK_BLOCK_BRAKES] = {"Block Brakes", '#', 400, 0, false, 1},
    [TRACK_BOOSTER] = {"Booster", '>', 600, 0, false, 1},
};

const CoasterTypeDefinition COASTER_TYPE_DEFS[] = {
    [COASTER_TYPE_WOODEN] = {"Wooden Coaster", 8000, 1500, 40, false, false},
    [COASTER_TYPE_STEEL] = {"Steel Coaster", 10000, 2000, 60, true, false},
    [COASTER_TYPE_INVERTED] = {"Inverted Coaster", 12000, 2500, 50, true, false},
    [COASTER_TYPE_SUSPENDED] = {"Suspended Coaster", 11000, 2200, 45, false, false},
    [COASTER_TYPE_MINE_TRAIN] = {"Mine Train", 7000, 1200, 30, false, false},
    [COASTER_TYPE_LAUNCHED] = {"Launched Coaster", 15000, 3000, 80, true, true},
};

Coaster* coaster_create(Game *game, CoasterType type, int x, int y, Direction dir) {
    const CoasterTypeDefinition *def = &COASTER_TYPE_DEFS[type];

    if (!finance_can_afford(game, def->base_cost)) {
        game_show_message(game, "Not enough cash!");
        return NULL;
    }

    // Find free slot
    int slot = -1;
    for (int i = 0; i < MAX_COASTERS; i++) {
        if (game->coasters[i].id < 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        game_show_message(game, "Maximum coasters reached!");
        return NULL;
    }

    // Check if we can place here
    if (!park_can_build(game->park, x, y)) {
        game_show_message(game, "Can't build here!");
        return NULL;
    }

    Coaster *coaster = &game->coasters[slot];
    memset(coaster, 0, sizeof(Coaster));

    coaster->id = slot;
    coaster->type = type;
    snprintf(coaster->name, sizeof(coaster->name), "%s %d", def->name, slot + 1);

    coaster->track_count = 0;
    coaster->train_count = 1;
    coaster->cars_per_train = 4;

    coaster->station_x = x;
    coaster->station_y = y;
    coaster->station_dir = dir;

    coaster->build_x = x;
    coaster->build_y = y;
    coaster->build_height = 0;
    coaster->build_dir = dir;

    coaster->complete = false;
    coaster->testing = false;

    // Add initial station piece
    coaster_add_track(coaster, TRACK_STATION);

    // Create associated ride
    Ride *ride = &game->rides[game->ride_count];
    ride->id = game->ride_count;
    ride->type = RIDE_TYPE_COASTER;
    strcpy(ride->name, coaster->name);
    ride->x = x;
    ride->y = y;
    ride->width = 1;
    ride->height = 1;
    ride->status = RIDE_STATUS_CLOSED;
    ride->price = 50;
    ride->coaster_id = slot;
    coaster->ride_id = ride->id;
    game->ride_count++;

    // Deduct cost
    finance_spend(game, def->base_cost);

    game->coaster_count++;
    game_show_message(game, "Started building coaster!");

    return coaster;
}

void coaster_destroy(Game *game, int coaster_id) {
    if (coaster_id < 0 || coaster_id >= MAX_COASTERS) return;

    Coaster *coaster = &game->coasters[coaster_id];
    if (coaster->id < 0) return;

    // Remove track from map
    for (int i = 0; i < coaster->track_count; i++) {
        TrackPiece *piece = &coaster->track[i];
        Tile *tile = park_get_tile(game->park, piece->x, piece->y);
        if (tile && tile->track_piece_id == i) {
            tile->type = TILE_GRASS;
            tile->track_piece_id = -1;
        }
    }

    // Remove associated ride
    if (coaster->ride_id >= 0) {
        ride_destroy(game, coaster->ride_id);
    }

    coaster->id = -1;
    game->coaster_count--;
}

bool coaster_add_track(Coaster *coaster, TrackPieceType type) {
    if (coaster->track_count >= MAX_TRACK_PIECES) return false;
    if (coaster->complete) return false;

    (void)TRACK_DEFS[type];  // Validate type is valid

    TrackPiece *piece = &coaster->track[coaster->track_count];
    piece->type = type;
    piece->x = coaster->build_x;
    piece->y = coaster->build_y;
    piece->height = coaster->build_height;
    piece->direction = coaster->build_dir;
    piece->speed_modifier = 0;

    // Update build position
    coaster_get_next_position(coaster, type,
        &coaster->build_x, &coaster->build_y,
        &coaster->build_height, &coaster->build_dir);

    coaster->track_count++;

    // Check if we completed a circuit (back to station)
    if (coaster->track_count > 10) {
        TrackPiece *first = &coaster->track[0];
        if (coaster->build_x == first->x &&
            coaster->build_y == first->y &&
            coaster->build_height == first->height) {
            // Can complete the coaster
        }
    }

    return true;
}

bool coaster_remove_last_track(Coaster *coaster) {
    if (coaster->track_count <= 1) return false;  // Keep station
    if (coaster->complete) return false;

    coaster->track_count--;

    // Recalculate build position
    if (coaster->track_count > 0) {
        TrackPiece *last = &coaster->track[coaster->track_count - 1];
        coaster->build_x = last->x;
        coaster->build_y = last->y;
        coaster->build_height = last->height;
        coaster->build_dir = last->direction;

        coaster_get_next_position(coaster, last->type,
            &coaster->build_x, &coaster->build_y,
            &coaster->build_height, &coaster->build_dir);
    }

    return true;
}

bool coaster_complete(Coaster *coaster) {
    if (coaster->track_count < 10) return false;

    // Check if track forms a circuit
    TrackPiece *first = &coaster->track[0];
    if (coaster->build_x != first->x ||
        coaster->build_y != first->y ||
        coaster->build_height != first->height) {
        return false;
    }

    coaster->complete = true;
    coaster_calculate_stats(coaster);

    return true;
}

void coaster_test(Game *game, Coaster *coaster) {
    if (!coaster->complete) {
        game_show_message(game, "Complete the track first!");
        return;
    }

    coaster->testing = true;

    // Initialize trains at station
    for (int i = 0; i < coaster->train_count; i++) {
        coaster->trains[i].x = coaster->station_x;
        coaster->trains[i].y = coaster->station_y;
        coaster->trains[i].height = 0;
        coaster->trains[i].speed = 0;
        coaster->trains[i].segment = 0;
        coaster->trains[i].at_station = true;
    }

    game_show_message(game, "Testing coaster...");
}

void coaster_update(Game *game, Coaster *coaster) {
    if (coaster->id < 0) return;
    if (!coaster->testing && !coaster->complete) return;

    // Update train positions
    for (int i = 0; i < coaster->train_count; i++) {
        Train *train = &coaster->trains[i];

        if (train->at_station) {
            // Wait at station then launch
            if (rand() % 100 < 5) {
                train->at_station = false;
                train->speed = 5;
            }
        } else {
            // Move train along track
            train->segment++;
            if (train->segment >= coaster->track_count) {
                train->segment = 0;
                train->at_station = true;
            }

            // Update position
            TrackPiece *piece = &coaster->track[train->segment];
            train->x = piece->x;
            train->y = piece->y;
            train->height = piece->height;

            // Adjust speed based on track
            if (piece->type == TRACK_SLOPE_UP || piece->type == TRACK_STRAIGHT_UP) {
                train->speed -= 2;
                if (train->speed < 1) train->speed = 1;
            } else if (piece->type == TRACK_SLOPE_DOWN || piece->type == TRACK_STRAIGHT_DOWN) {
                train->speed += 3;
            } else if (piece->type == TRACK_BRAKES) {
                train->speed = 5;
            } else if (piece->type == TRACK_BOOSTER) {
                train->speed += 10;
            }

            // Track max speed
            if (train->speed > coaster->max_speed) {
                coaster->max_speed = train->speed;
            }
        }
    }

    (void)game;  // Suppress unused warning
}

void coaster_calculate_stats(Coaster *coaster) {
    // Calculate stats based on track layout
    int inversions = 0;
    int drops = 0;
    int max_height = 0;
    int length = 0;
    int prev_height = 0;

    for (int i = 0; i < coaster->track_count; i++) {
        TrackPiece *piece = &coaster->track[i];
        const TrackDefinition *def = &TRACK_DEFS[piece->type];

        length += def->length;

        if (def->inverts) {
            inversions++;
        }

        if (piece->height > max_height) {
            max_height = piece->height;
        }

        if (piece->height < prev_height && prev_height - piece->height >= 2) {
            drops++;
        }
        prev_height = piece->height;
    }

    coaster->inversions = inversions;
    coaster->drops = drops;
    coaster->max_height = max_height;
    coaster->ride_length = length;
    coaster->ride_time = length * 2;  // Rough estimate

    // Calculate ratings
    float base_excitement = 30.0f;
    float base_intensity = 20.0f;
    float base_nausea = 10.0f;

    base_excitement += drops * 8.0f;
    base_excitement += inversions * 12.0f;
    base_excitement += max_height * 2.0f;
    base_excitement += length * 0.5f;

    base_intensity += drops * 10.0f;
    base_intensity += inversions * 15.0f;
    base_intensity += max_height * 3.0f;

    base_nausea += inversions * 8.0f;
    base_nausea += drops * 3.0f;

    // Clamp values
    if (base_excitement > 100) base_excitement = 100;
    if (base_intensity > 100) base_intensity = 100;
    if (base_nausea > 100) base_nausea = 100;

    coaster->excitement = base_excitement;
    coaster->intensity = base_intensity;
    coaster->nausea = base_nausea;
}

bool coaster_can_add_track(Coaster *coaster, TrackPieceType type) {
    if (coaster->track_count >= MAX_TRACK_PIECES) return false;
    if (coaster->complete) return false;

    const TrackDefinition *def = &TRACK_DEFS[type];
    const CoasterTypeDefinition *cdef = &COASTER_TYPE_DEFS[coaster->type];

    // Check height limits
    int new_height = coaster->build_height + def->height_change;
    if (new_height < 0 || new_height > cdef->max_height) return false;

    // Check if coaster type supports inversions
    if (def->inverts && !cdef->can_invert) return false;

    return true;
}

void coaster_get_next_position(Coaster *coaster, TrackPieceType type,
                               int *x, int *y, int *height, Direction *dir) {
    const TrackDefinition *def = &TRACK_DEFS[type];

    // Update height
    *height += def->height_change;

    // Update position based on direction
    switch (*dir) {
        case DIR_NORTH:
            (*y)--;
            break;
        case DIR_SOUTH:
            (*y)++;
            break;
        case DIR_EAST:
            (*x)++;
            break;
        case DIR_WEST:
            (*x)--;
            break;
    }

    // Update direction for turns
    if (type == TRACK_TURN_LEFT) {
        *dir = (*dir + 3) % 4;  // Turn left
    } else if (type == TRACK_TURN_RIGHT) {
        *dir = (*dir + 1) % 4;  // Turn right
    }

    (void)coaster;  // Suppress unused warning
}

const char* coaster_get_track_ascii(TrackPieceType type, Direction dir) {
    static char buf[4];

    switch (type) {
        case TRACK_STATION:
            strcpy(buf, "===");
            break;
        case TRACK_STRAIGHT:
            if (dir == DIR_NORTH || dir == DIR_SOUTH) {
                strcpy(buf, " | ");
            } else {
                strcpy(buf, "---");
            }
            break;
        case TRACK_TURN_LEFT:
        case TRACK_SLOPE_UP:
            strcpy(buf, " / ");
            break;
        case TRACK_TURN_RIGHT:
        case TRACK_SLOPE_DOWN:
            strcpy(buf, " \\ ");
            break;
        case TRACK_SMALL_LOOP:
        case TRACK_LARGE_LOOP:
            strcpy(buf, "(O)");
            break;
        case TRACK_CORKSCREW_LEFT:
        case TRACK_CORKSCREW_RIGHT:
            strcpy(buf, "(@)");
            break;
        case TRACK_BRAKES:
        case TRACK_BLOCK_BRAKES:
            strcpy(buf, "[#]");
            break;
        case TRACK_BOOSTER:
            strcpy(buf, ">>>");
            break;
        default:
            strcpy(buf, " ? ");
            break;
    }

    return buf;
}
