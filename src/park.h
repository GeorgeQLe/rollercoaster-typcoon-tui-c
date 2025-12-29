#ifndef PARK_H
#define PARK_H

#include <stdbool.h>
#include "game.h"

typedef enum {
    TILE_EMPTY = 0,
    TILE_GRASS,
    TILE_PATH,
    TILE_QUEUE,
    TILE_WATER,
    TILE_RIDE,
    TILE_ENTRANCE,
    TILE_EXIT,
    TILE_COASTER_TRACK,
    TILE_SCENERY,
    TILE_FENCE
} TileType;

typedef struct {
    TileType type;
    int height;
    int ride_id;        // -1 if no ride
    int track_piece_id; // For coaster tracks
    bool path_north;
    bool path_south;
    bool path_east;
    bool path_west;
    int scenery_type;
} Tile;

typedef struct Park {
    Tile tiles[PARK_HEIGHT][PARK_WIDTH];
    int entrance_x;
    int entrance_y;
    char name[64];
    int entrance_fee;
} Park;

// Park functions
Park* park_create(void);
void park_destroy(Park *park);
void park_init(Park *park);
void park_set_tile(Park *park, int x, int y, TileType type);
Tile* park_get_tile(Park *park, int x, int y);
bool park_can_build(Park *park, int x, int y);
bool park_place_path(Park *park, int x, int y);
bool park_remove_path(Park *park, int x, int y);
void park_auto_connect_paths(Park *park, int x, int y);
bool park_is_path_connected_to_entrance(Park *park, int x, int y);
int park_path_distance_to_entrance(Park *park, int x, int y);

#endif // PARK_H
