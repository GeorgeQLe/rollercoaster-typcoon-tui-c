#ifndef SCENARIOS_H
#define SCENARIOS_H

#include "game.h"

typedef enum {
    SCENARIO_SANDBOX = 0,
    SCENARIO_FOREST_FRONTIERS,
    SCENARIO_DYNAMITE_DUNES,
    SCENARIO_LEAFY_LAKE,
    SCENARIO_DIAMOND_HEIGHTS,
    SCENARIO_EVERGREEN_GARDENS,
    SCENARIO_BUMBLY_BEACH,
    SCENARIO_TRINITY_ISLANDS,
    SCENARIO_CUSTOM,
    SCENARIO_COUNT
} ScenarioType;

typedef struct {
    const char *name;
    const char *description;
    int goal_guests;
    int goal_rating;
    int goal_profit;
    int time_limit_years;
    int starting_cash;
    int max_loan;
    bool sandbox;
} ScenarioDefinition;

extern const ScenarioDefinition SCENARIO_DEFS[];

// Scenario functions
void scenario_init(Game *game, ScenarioType type);
void scenario_load(Game *game, const char *filename);
void scenario_save(Game *game, const char *filename);
bool scenario_check_win(Game *game);
bool scenario_check_lose(Game *game);
const char* scenario_get_objective_string(Game *game);
float scenario_get_progress(Game *game);

// Achievement functions
void achievements_init(Game *game);
void achievements_check(Game *game);
void achievements_unlock(Game *game, int achievement_id);
bool achievements_is_unlocked(Game *game, int achievement_id);
const char* achievements_get_name(int achievement_id);
const char* achievements_get_description(int achievement_id);

// Achievement IDs
#define ACH_FIRST_COASTER   0
#define ACH_100_GUESTS      1
#define ACH_500_GUESTS      2
#define ACH_1000_GUESTS     3
#define ACH_RATING_700      4
#define ACH_RATING_900      5
#define ACH_PROFIT_10K      6
#define ACH_PROFIT_50K      7
#define ACH_10_RIDES        8
#define ACH_THRILL_SEEKER   9
#define ACH_COASTER_MASTER  10
#define ACH_TYCOON          11

#endif // SCENARIOS_H
