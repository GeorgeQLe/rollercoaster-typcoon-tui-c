#ifndef GUESTS_H
#define GUESTS_H

#include <stdbool.h>
#include "game.h"

typedef enum {
    GUEST_STATE_WALKING,
    GUEST_STATE_QUEUING,
    GUEST_STATE_ON_RIDE,
    GUEST_STATE_LEAVING,
    GUEST_STATE_SITTING,
    GUEST_STATE_WATCHING
} GuestState;

typedef enum {
    THOUGHT_NONE = 0,
    THOUGHT_WANT_RIDE,
    THOUGHT_HUNGRY,
    THOUGHT_THIRSTY,
    THOUGHT_BATHROOM,
    THOUGHT_TIRED,
    THOUGHT_HAPPY,
    THOUGHT_SICK,
    THOUGHT_LOST,
    THOUGHT_CROWDED,
    THOUGHT_TOO_EXPENSIVE,
    THOUGHT_GREAT_RIDE,
    THOUGHT_GOOD_VALUE,
    THOUGHT_BAD_VALUE,
    THOUGHT_SCARED,
    THOUGHT_COUNT
} ThoughtType;

typedef struct {
    ThoughtType type;
    int ride_id;  // -1 if not ride-related
    int time;
} Thought;

typedef struct Guest {
    int id;
    char name[24];
    int x, y;
    GuestState state;

    // Needs (0-255)
    int hunger;
    int thirst;
    int bathroom;
    int energy;
    int happiness;
    int nausea;

    // Stats
    int cash;
    int cash_spent;
    int rides_ridden;
    int time_in_park;

    // Preferences
    int intensity_tolerance;  // Max intensity they'll tolerate
    int nausea_tolerance;
    int preferred_ride_type;

    // Current activity
    int target_x, target_y;
    int current_ride;
    int queue_position;
    int ride_time_remaining;

    // Pathfinding
    int path[100];
    int path_length;
    int path_index;

    // Thoughts
    Thought thoughts[8];
    int thought_count;

    // Flags
    bool has_map;
    bool has_umbrella;
    bool has_balloon;
    bool is_vip;
    int color;
} Guest;

// Guest name generator
extern const char *GUEST_FIRST_NAMES[];
extern const char *GUEST_LAST_NAMES[];
extern const int GUEST_FIRST_NAME_COUNT;
extern const int GUEST_LAST_NAME_COUNT;

// Thought strings
extern const char *THOUGHT_STRINGS[];

// Guest functions
void guests_init(Game *game);
Guest* guest_spawn(Game *game);
void guest_destroy(Game *game, int guest_id);
void guest_update(Game *game, Guest *guest);
void guest_update_needs(Guest *guest);
void guest_pathfind(Game *game, Guest *guest, int target_x, int target_y);
void guest_decide_action(Game *game, Guest *guest);
void guest_enter_queue(Game *game, Guest *guest, int ride_id);
void guest_ride_complete(Game *game, Guest *guest);
void guest_add_thought(Guest *guest, ThoughtType type, int ride_id);
void guest_generate_name(Guest *guest);
const char* guest_get_thought_string(Guest *guest);
int guest_count_in_park(Game *game);
int guest_average_happiness(Game *game);

#endif // GUESTS_H
