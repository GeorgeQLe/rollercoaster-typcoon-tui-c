#include <stdlib.h>
#include <string.h>
#include "park.h"

Park* park_create(void) {
    Park *park = calloc(1, sizeof(Park));
    return park;
}

void park_destroy(Park *park) {
    free(park);
}

void park_init(Park *park) {
    strcpy(park->name, "My Theme Park");
    park->entrance_fee = 10;

    // Initialize all tiles to grass
    for (int y = 0; y < PARK_HEIGHT; y++) {
        for (int x = 0; x < PARK_WIDTH; x++) {
            park->tiles[y][x].type = TILE_GRASS;
            park->tiles[y][x].height = 0;
            park->tiles[y][x].ride_id = -1;
            park->tiles[y][x].track_piece_id = -1;
            park->tiles[y][x].path_north = false;
            park->tiles[y][x].path_south = false;
            park->tiles[y][x].path_east = false;
            park->tiles[y][x].path_west = false;
            park->tiles[y][x].scenery_type = 0;
        }
    }

    // Place entrance at bottom center
    park->entrance_x = PARK_WIDTH / 2;
    park->entrance_y = PARK_HEIGHT - 1;
    park->tiles[park->entrance_y][park->entrance_x].type = TILE_ENTRANCE;

    // Create initial path from entrance
    for (int y = park->entrance_y - 1; y > park->entrance_y - 6; y--) {
        park_place_path(park, park->entrance_x, y);
    }

    // Add some water features
    for (int i = 0; i < 3; i++) {
        int wx = 10 + rand() % 20;
        int wy = 5 + rand() % 15;
        for (int dy = 0; dy < 3; dy++) {
            for (int dx = 0; dx < 4; dx++) {
                if (wx + dx < PARK_WIDTH && wy + dy < PARK_HEIGHT) {
                    park->tiles[wy + dy][wx + dx].type = TILE_WATER;
                }
            }
        }
    }
}

void park_set_tile(Park *park, int x, int y, TileType type) {
    if (x < 0 || x >= PARK_WIDTH || y < 0 || y >= PARK_HEIGHT) return;
    park->tiles[y][x].type = type;
}

Tile* park_get_tile(Park *park, int x, int y) {
    if (x < 0 || x >= PARK_WIDTH || y < 0 || y >= PARK_HEIGHT) return NULL;
    return &park->tiles[y][x];
}

bool park_can_build(Park *park, int x, int y) {
    if (x < 0 || x >= PARK_WIDTH || y < 0 || y >= PARK_HEIGHT) return false;

    Tile *tile = &park->tiles[y][x];

    // Can't build on water, entrance, or existing rides
    if (tile->type == TILE_WATER) return false;
    if (tile->type == TILE_ENTRANCE) return false;
    if (tile->type == TILE_RIDE) return false;
    if (tile->type == TILE_COASTER_TRACK) return false;

    return true;
}

bool park_place_path(Park *park, int x, int y) {
    if (!park_can_build(park, x, y)) return false;

    Tile *tile = &park->tiles[y][x];
    tile->type = TILE_PATH;

    park_auto_connect_paths(park, x, y);

    return true;
}

bool park_remove_path(Park *park, int x, int y) {
    if (x < 0 || x >= PARK_WIDTH || y < 0 || y >= PARK_HEIGHT) return false;

    Tile *tile = &park->tiles[y][x];
    if (tile->type != TILE_PATH && tile->type != TILE_QUEUE) return false;

    tile->type = TILE_GRASS;
    tile->path_north = false;
    tile->path_south = false;
    tile->path_east = false;
    tile->path_west = false;

    // Update adjacent paths
    Tile *north = park_get_tile(park, x, y - 1);
    Tile *south = park_get_tile(park, x, y + 1);
    Tile *east = park_get_tile(park, x + 1, y);
    Tile *west = park_get_tile(park, x - 1, y);

    if (north && (north->type == TILE_PATH || north->type == TILE_QUEUE)) {
        north->path_south = false;
    }
    if (south && (south->type == TILE_PATH || south->type == TILE_QUEUE)) {
        south->path_north = false;
    }
    if (east && (east->type == TILE_PATH || east->type == TILE_QUEUE)) {
        east->path_west = false;
    }
    if (west && (west->type == TILE_PATH || west->type == TILE_QUEUE)) {
        west->path_east = false;
    }

    return true;
}

void park_auto_connect_paths(Park *park, int x, int y) {
    Tile *tile = park_get_tile(park, x, y);
    if (!tile) return;
    if (tile->type != TILE_PATH && tile->type != TILE_QUEUE && tile->type != TILE_ENTRANCE) return;

    // Check each direction and connect
    Tile *north = park_get_tile(park, x, y - 1);
    Tile *south = park_get_tile(park, x, y + 1);
    Tile *east = park_get_tile(park, x + 1, y);
    Tile *west = park_get_tile(park, x - 1, y);

    if (north && (north->type == TILE_PATH || north->type == TILE_QUEUE || north->type == TILE_ENTRANCE)) {
        tile->path_north = true;
        north->path_south = true;
    }
    if (south && (south->type == TILE_PATH || south->type == TILE_QUEUE || south->type == TILE_ENTRANCE)) {
        tile->path_south = true;
        south->path_north = true;
    }
    if (east && (east->type == TILE_PATH || east->type == TILE_QUEUE || east->type == TILE_ENTRANCE)) {
        tile->path_east = true;
        east->path_west = true;
    }
    if (west && (west->type == TILE_PATH || west->type == TILE_QUEUE || west->type == TILE_ENTRANCE)) {
        tile->path_west = true;
        west->path_east = true;
    }
}

// Simple BFS to check path connectivity
bool park_is_path_connected_to_entrance(Park *park, int x, int y) {
    if (x == park->entrance_x && y == park->entrance_y) return true;

    bool visited[PARK_HEIGHT][PARK_WIDTH] = {{false}};
    int queue[PARK_WIDTH * PARK_HEIGHT][2];
    int front = 0, back = 0;

    queue[back][0] = x;
    queue[back][1] = y;
    back++;
    visited[y][x] = true;

    while (front < back) {
        int cx = queue[front][0];
        int cy = queue[front][1];
        front++;

        Tile *tile = park_get_tile(park, cx, cy);
        if (!tile) continue;

        // Check if we reached entrance
        if (cx == park->entrance_x && cy == park->entrance_y) {
            return true;
        }

        // Check adjacent paths
        int dx[] = {0, 0, 1, -1};
        int dy[] = {-1, 1, 0, 0};
        bool *connections[] = {&tile->path_north, &tile->path_south, &tile->path_east, &tile->path_west};

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (nx < 0 || nx >= PARK_WIDTH || ny < 0 || ny >= PARK_HEIGHT) continue;
            if (visited[ny][nx]) continue;

            Tile *next = park_get_tile(park, nx, ny);
            if (!next) continue;
            if (next->type != TILE_PATH && next->type != TILE_QUEUE && next->type != TILE_ENTRANCE) continue;

            // Check if paths are connected
            if (!*connections[i]) continue;

            visited[ny][nx] = true;
            queue[back][0] = nx;
            queue[back][1] = ny;
            back++;
        }
    }

    return false;
}

int park_path_distance_to_entrance(Park *park, int x, int y) {
    if (x == park->entrance_x && y == park->entrance_y) return 0;

    int dist[PARK_HEIGHT][PARK_WIDTH];
    for (int py = 0; py < PARK_HEIGHT; py++) {
        for (int px = 0; px < PARK_WIDTH; px++) {
            dist[py][px] = -1;
        }
    }

    int queue[PARK_WIDTH * PARK_HEIGHT][2];
    int front = 0, back = 0;

    queue[back][0] = park->entrance_x;
    queue[back][1] = park->entrance_y;
    back++;
    dist[park->entrance_y][park->entrance_x] = 0;

    while (front < back) {
        int cx = queue[front][0];
        int cy = queue[front][1];
        front++;

        if (cx == x && cy == y) {
            return dist[cy][cx];
        }

        Tile *tile = park_get_tile(park, cx, cy);
        if (!tile) continue;

        int dx[] = {0, 0, 1, -1};
        int dy[] = {-1, 1, 0, 0};

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (nx < 0 || nx >= PARK_WIDTH || ny < 0 || ny >= PARK_HEIGHT) continue;
            if (dist[ny][nx] >= 0) continue;

            Tile *next = park_get_tile(park, nx, ny);
            if (!next) continue;
            if (next->type != TILE_PATH && next->type != TILE_QUEUE && next->type != TILE_ENTRANCE) continue;

            dist[ny][nx] = dist[cy][cx] + 1;
            queue[back][0] = nx;
            queue[back][1] = ny;
            back++;
        }
    }

    return -1;  // Not reachable
}
