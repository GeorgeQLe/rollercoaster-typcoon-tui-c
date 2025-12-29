#ifndef RIDES_H
#define RIDES_H

#include <stdbool.h>
#include "game.h"

typedef enum {
    RIDE_TYPE_NONE = 0,
    // Gentle rides
    RIDE_TYPE_CAROUSEL,
    RIDE_TYPE_FERRIS_WHEEL,
    RIDE_TYPE_OBSERVATION_TOWER,
    RIDE_TYPE_MINI_TRAIN,
    RIDE_TYPE_MONORAIL,
    // Thrill rides
    RIDE_TYPE_BUMPER_CARS,
    RIDE_TYPE_SWINGING_SHIP,
    RIDE_TYPE_SCRAMBLER,
    RIDE_TYPE_DROP_TOWER,
    RIDE_TYPE_LAUNCHED_FREEFALL,
    // Water rides
    RIDE_TYPE_LOG_FLUME,
    RIDE_TYPE_RIVER_RAPIDS,
    RIDE_TYPE_SPLASH_BOATS,
    // Roller coasters (handled separately in coaster.h)
    RIDE_TYPE_COASTER,
    // Stalls
    RIDE_TYPE_FOOD_STALL,
    RIDE_TYPE_DRINK_STALL,
    RIDE_TYPE_ICE_CREAM_STALL,
    RIDE_TYPE_SOUVENIR_STALL,
    RIDE_TYPE_RESTROOM,
    RIDE_TYPE_FIRST_AID,
    RIDE_TYPE_INFO_KIOSK,
    RIDE_TYPE_ATM,
    RIDE_TYPE_COUNT
} RideType;

typedef enum {
    RIDE_STATUS_CLOSED = 0,
    RIDE_STATUS_OPEN,
    RIDE_STATUS_TESTING,
    RIDE_STATUS_BROKEN
} RideStatus;

typedef struct {
    const char *name;
    RideType type;
    int build_cost;
    int running_cost;
    int width;
    int height;
    int capacity;
    int base_excitement;
    int base_intensity;
    int base_nausea;
    char ascii_char;
    int color;
    bool is_stall;
} RideDefinition;

typedef struct Ride {
    int id;
    RideType type;
    char name[32];
    int x, y;
    int width, height;
    RideStatus status;
    int price;
    int excitement;  // 0-100
    int intensity;   // 0-100
    int nausea;      // 0-100
    int customers_today;
    int customers_total;
    int income_today;
    int income_total;
    int queue_length;
    int breakdown_chance;
    int time_since_inspection;
    bool has_entrance;
    bool has_exit;
    int entrance_x, entrance_y;
    int exit_x, exit_y;
    int coaster_id;  // -1 if not a coaster
} Ride;

// Ride definition table
extern const RideDefinition RIDE_DEFS[];

// Ride functions
void rides_init(Game *game);
Ride* ride_create(Game *game, RideType type, int x, int y);
void ride_destroy(Game *game, int ride_id);
void ride_update(Game *game, Ride *ride);
void ride_open(Ride *ride);
void ride_close(Ride *ride);
void ride_set_price(Ride *ride, int price);
const char* ride_get_status_string(RideStatus status);
const RideDefinition* ride_get_definition(RideType type);
int ride_calculate_excitement(Ride *ride);
int ride_calculate_intensity(Ride *ride);
int ride_calculate_nausea(Ride *ride);
bool ride_can_place(Game *game, RideType type, int x, int y);

#endif // RIDES_H
