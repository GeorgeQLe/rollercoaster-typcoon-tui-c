#ifndef COASTER_H
#define COASTER_H

#include <stdbool.h>
#include "game.h"

typedef enum {
    TRACK_NONE = 0,
    TRACK_STATION,
    TRACK_STRAIGHT,
    TRACK_STRAIGHT_UP,
    TRACK_STRAIGHT_DOWN,
    TRACK_TURN_LEFT,
    TRACK_TURN_RIGHT,
    TRACK_SLOPE_UP,
    TRACK_SLOPE_DOWN,
    TRACK_SMALL_LOOP,
    TRACK_LARGE_LOOP,
    TRACK_CORKSCREW_LEFT,
    TRACK_CORKSCREW_RIGHT,
    TRACK_HELIX_LEFT,
    TRACK_HELIX_RIGHT,
    TRACK_BARREL_ROLL,
    TRACK_HALF_LOOP,
    TRACK_BRAKES,
    TRACK_BLOCK_BRAKES,
    TRACK_BOOSTER,
    TRACK_COUNT
} TrackPieceType;

typedef enum {
    DIR_NORTH = 0,
    DIR_EAST,
    DIR_SOUTH,
    DIR_WEST
} Direction;

typedef enum {
    COASTER_TYPE_WOODEN,
    COASTER_TYPE_STEEL,
    COASTER_TYPE_INVERTED,
    COASTER_TYPE_SUSPENDED,
    COASTER_TYPE_MINE_TRAIN,
    COASTER_TYPE_LAUNCHED,
    COASTER_TYPE_COUNT
} CoasterType;

typedef struct {
    TrackPieceType type;
    int x, y;
    int height;
    Direction direction;
    int speed_modifier;
} TrackPiece;

typedef struct {
    int x, y;
    int height;
    int speed;
    int segment;
    bool at_station;
} Train;

typedef struct Coaster {
    int id;
    int ride_id;
    CoasterType type;
    char name[32];

    TrackPiece track[MAX_TRACK_PIECES];
    int track_count;

    Train trains[4];
    int train_count;
    int cars_per_train;

    int station_x, station_y;
    Direction station_dir;

    bool complete;
    bool testing;

    // Stats from testing
    int max_speed;
    int max_height;
    int drops;
    int inversions;
    int ride_length;
    int ride_time;
    float excitement;
    float intensity;
    float nausea;

    // Building state
    int build_x, build_y;
    int build_height;
    Direction build_dir;
} Coaster;

typedef struct {
    const char *name;
    char ascii_char;
    int cost;
    int height_change;
    bool inverts;
    int length;
} TrackDefinition;

typedef struct {
    const char *name;
    int base_cost;
    int train_cost;
    int max_height;
    bool can_invert;
    bool can_launch;
} CoasterTypeDefinition;

// Track and coaster type tables
extern const TrackDefinition TRACK_DEFS[];
extern const CoasterTypeDefinition COASTER_TYPE_DEFS[];

// Coaster functions
Coaster* coaster_create(Game *game, CoasterType type, int x, int y, Direction dir);
void coaster_destroy(Game *game, int coaster_id);
bool coaster_add_track(Coaster *coaster, TrackPieceType type);
bool coaster_remove_last_track(Coaster *coaster);
bool coaster_complete(Coaster *coaster);
void coaster_test(Game *game, Coaster *coaster);
void coaster_update(Game *game, Coaster *coaster);
void coaster_calculate_stats(Coaster *coaster);
bool coaster_can_add_track(Coaster *coaster, TrackPieceType type);
void coaster_get_next_position(Coaster *coaster, TrackPieceType type, int *x, int *y, int *height, Direction *dir);
const char* coaster_get_track_ascii(TrackPieceType type, Direction dir);

#endif // COASTER_H
