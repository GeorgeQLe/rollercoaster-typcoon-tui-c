#include <string.h>
#include <stdio.h>
#include "scenarios.h"
#include "guests.h"
#include "finance.h"
#include "rides.h"
#include "coaster.h"

const ScenarioDefinition SCENARIO_DEFS[] = {
    [SCENARIO_SANDBOX] = {
        .name = "Sandbox",
        .description = "Build your dream park with unlimited resources!",
        .goal_guests = 0,
        .goal_rating = 0,
        .goal_profit = 0,
        .time_limit_years = 0,
        .starting_cash = 100000,
        .max_loan = 100000,
        .sandbox = true
    },
    [SCENARIO_FOREST_FRONTIERS] = {
        .name = "Forest Frontiers",
        .description = "A beautiful forest setting. Attract 250 guests.",
        .goal_guests = 250,
        .goal_rating = 600,
        .goal_profit = 0,
        .time_limit_years = 3,
        .starting_cash = 10000,
        .max_loan = 10000,
        .sandbox = false
    },
    [SCENARIO_DYNAMITE_DUNES] = {
        .name = "Dynamite Dunes",
        .description = "A desert canyon awaits. Reach 500 guests!",
        .goal_guests = 500,
        .goal_rating = 650,
        .goal_profit = 0,
        .time_limit_years = 4,
        .starting_cash = 15000,
        .max_loan = 15000,
        .sandbox = false
    },
    [SCENARIO_LEAFY_LAKE] = {
        .name = "Leafy Lake",
        .description = "Build around a scenic lake. 400 guests and $10000 profit.",
        .goal_guests = 400,
        .goal_rating = 600,
        .goal_profit = 10000,
        .time_limit_years = 3,
        .starting_cash = 12000,
        .max_loan = 12000,
        .sandbox = false
    },
    [SCENARIO_DIAMOND_HEIGHTS] = {
        .name = "Diamond Heights",
        .description = "A mountainous challenge. Achieve 700 park rating!",
        .goal_guests = 300,
        .goal_rating = 700,
        .goal_profit = 0,
        .time_limit_years = 4,
        .starting_cash = 20000,
        .max_loan = 20000,
        .sandbox = false
    },
    [SCENARIO_EVERGREEN_GARDENS] = {
        .name = "Evergreen Gardens",
        .description = "Transform gardens into a theme park. 600 guests!",
        .goal_guests = 600,
        .goal_rating = 600,
        .goal_profit = 0,
        .time_limit_years = 4,
        .starting_cash = 18000,
        .max_loan = 18000,
        .sandbox = false
    },
    [SCENARIO_BUMBLY_BEACH] = {
        .name = "Bumbly Beach",
        .description = "A beachfront park! Water rides are key.",
        .goal_guests = 450,
        .goal_rating = 650,
        .goal_profit = 15000,
        .time_limit_years = 4,
        .starting_cash = 14000,
        .max_loan = 14000,
        .sandbox = false
    },
    [SCENARIO_TRINITY_ISLANDS] = {
        .name = "Trinity Islands",
        .description = "Three islands, one epic park. 800 guests!",
        .goal_guests = 800,
        .goal_rating = 700,
        .goal_profit = 20000,
        .time_limit_years = 5,
        .starting_cash = 25000,
        .max_loan = 25000,
        .sandbox = false
    },
};

// Achievement definitions
static const char *ACHIEVEMENT_NAMES[] = {
    "First Steps",
    "Crowd Pleaser",
    "Popular Destination",
    "Theme Park Mogul",
    "Quality Matters",
    "Five Star Park",
    "Making Money",
    "Big Business",
    "Ride Collector",
    "Thrill Seeker",
    "Coaster Master",
    "Tycoon"
};

static const char *ACHIEVEMENT_DESCRIPTIONS[] = {
    "Build your first roller coaster",
    "Have 100 guests in your park",
    "Have 500 guests in your park",
    "Have 1000 guests in your park",
    "Achieve a park rating of 700",
    "Achieve a park rating of 900",
    "Make $10,000 profit",
    "Make $50,000 profit",
    "Build 10 different rides",
    "Build a thrill ride with intensity > 80",
    "Build a coaster with excitement > 80",
    "Complete all other achievements"
};

void scenario_init(Game *game, ScenarioType type) {
    const ScenarioDefinition *def = &SCENARIO_DEFS[type];

    strncpy(game->scenario.name, def->name, sizeof(game->scenario.name) - 1);
    strncpy(game->scenario.description, def->description, sizeof(game->scenario.description) - 1);
    game->scenario.goal_guests = def->goal_guests;
    game->scenario.goal_rating = def->goal_rating;
    game->scenario.goal_profit = def->goal_profit;
    game->scenario.time_limit_years = def->time_limit_years;
    game->scenario.starting_cash = def->starting_cash;
    game->scenario.max_loan = def->max_loan;
    game->scenario.sandbox_mode = def->sandbox;
    game->scenario.completed = false;

    // Initialize finances with scenario values
    finance_init(&game->finances, def->starting_cash, def->max_loan);
}

void scenario_load(Game *game, const char *filename) {
    // TODO: Load scenario from file
    (void)game;
    (void)filename;
}

void scenario_save(Game *game, const char *filename) {
    // TODO: Save scenario to file
    (void)game;
    (void)filename;
}

bool scenario_check_win(Game *game) {
    if (game->scenario.sandbox_mode) return false;
    if (game->scenario.completed) return false;

    // Check time limit
    if (game->scenario.time_limit_years > 0 &&
        game->date.year > game->scenario.time_limit_years) {
        return false;  // Out of time - check lose instead
    }

    // Check guest goal
    int guests = guest_count_in_park(game);
    if (game->scenario.goal_guests > 0 && guests < game->scenario.goal_guests) {
        return false;
    }

    // Check rating goal
    if (game->scenario.goal_rating > 0 && game->park_rating < game->scenario.goal_rating) {
        return false;
    }

    // Check profit goal
    if (game->scenario.goal_profit > 0) {
        int profit = finance_get_yearly_profit(game);
        if (profit < game->scenario.goal_profit) {
            return false;
        }
    }

    return true;
}

bool scenario_check_lose(Game *game) {
    if (game->scenario.sandbox_mode) return false;

    // Check time limit
    if (game->scenario.time_limit_years > 0 &&
        game->date.year > game->scenario.time_limit_years) {
        return true;  // Ran out of time
    }

    // Check bankruptcy
    if (game->finances.cash < -10000 && game->finances.loan >= 10000) {
        return true;  // Bankrupt
    }

    return false;
}

const char* scenario_get_objective_string(Game *game) {
    static char buf[256];

    if (game->scenario.sandbox_mode) {
        return "Sandbox Mode - Have fun!";
    }

    int offset = 0;
    offset += snprintf(buf + offset, sizeof(buf) - offset, "Goals: ");

    if (game->scenario.goal_guests > 0) {
        offset += snprintf(buf + offset, sizeof(buf) - offset,
                          "%d guests ", game->scenario.goal_guests);
    }
    if (game->scenario.goal_rating > 0) {
        offset += snprintf(buf + offset, sizeof(buf) - offset,
                          "Rating %d ", game->scenario.goal_rating);
    }
    if (game->scenario.goal_profit > 0) {
        offset += snprintf(buf + offset, sizeof(buf) - offset,
                          "$%d profit ", game->scenario.goal_profit);
    }
    if (game->scenario.time_limit_years > 0) {
        offset += snprintf(buf + offset, sizeof(buf) - offset,
                          "(by Year %d)", game->scenario.time_limit_years);
    }

    return buf;
}

float scenario_get_progress(Game *game) {
    if (game->scenario.sandbox_mode) return 1.0f;

    float progress = 0.0f;
    int goals = 0;

    if (game->scenario.goal_guests > 0) {
        int guests = guest_count_in_park(game);
        progress += (float)guests / game->scenario.goal_guests;
        goals++;
    }

    if (game->scenario.goal_rating > 0) {
        progress += (float)game->park_rating / game->scenario.goal_rating;
        goals++;
    }

    if (game->scenario.goal_profit > 0) {
        int profit = finance_get_yearly_profit(game);
        if (profit > 0) {
            progress += (float)profit / game->scenario.goal_profit;
        }
        goals++;
    }

    return goals > 0 ? progress / goals : 0.0f;
}

void achievements_init(Game *game) {
    game->achievement_count = 12;
    for (int i = 0; i < MAX_ACHIEVEMENTS && i < 12; i++) {
        strncpy(game->achievements[i].name, ACHIEVEMENT_NAMES[i],
                sizeof(game->achievements[i].name) - 1);
        strncpy(game->achievements[i].description, ACHIEVEMENT_DESCRIPTIONS[i],
                sizeof(game->achievements[i].description) - 1);
        game->achievements[i].unlocked = false;
    }
}

void achievements_check(Game *game) {
    int guests = guest_count_in_park(game);
    int profit = finance_get_yearly_profit(game);

    // First coaster
    if (game->coaster_count > 0) {
        achievements_unlock(game, ACH_FIRST_COASTER);
    }

    // Guest milestones
    if (guests >= 100) achievements_unlock(game, ACH_100_GUESTS);
    if (guests >= 500) achievements_unlock(game, ACH_500_GUESTS);
    if (guests >= 1000) achievements_unlock(game, ACH_1000_GUESTS);

    // Rating milestones
    if (game->park_rating >= 700) achievements_unlock(game, ACH_RATING_700);
    if (game->park_rating >= 900) achievements_unlock(game, ACH_RATING_900);

    // Profit milestones
    if (profit >= 10000) achievements_unlock(game, ACH_PROFIT_10K);
    if (profit >= 50000) achievements_unlock(game, ACH_PROFIT_50K);

    // Ride count
    if (game->ride_count >= 10) achievements_unlock(game, ACH_10_RIDES);

    // Check for high intensity rides
    for (int i = 0; i < game->ride_count; i++) {
        if (game->rides[i].id >= 0 && game->rides[i].intensity > 80) {
            achievements_unlock(game, ACH_THRILL_SEEKER);
            break;
        }
    }

    // Check for high excitement coasters
    for (int i = 0; i < game->coaster_count; i++) {
        if (game->coasters[i].id >= 0 && game->coasters[i].excitement > 80) {
            achievements_unlock(game, ACH_COASTER_MASTER);
            break;
        }
    }

    // Tycoon - all other achievements
    bool all_unlocked = true;
    for (int i = 0; i < ACH_TYCOON; i++) {
        if (!achievements_is_unlocked(game, i)) {
            all_unlocked = false;
            break;
        }
    }
    if (all_unlocked) {
        achievements_unlock(game, ACH_TYCOON);
    }
}

void achievements_unlock(Game *game, int achievement_id) {
    if (achievement_id < 0 || achievement_id >= game->achievement_count) return;
    if (game->achievements[achievement_id].unlocked) return;

    game->achievements[achievement_id].unlocked = true;

    // Show message
    char msg[128];
    snprintf(msg, sizeof(msg), "Achievement: %s!", game->achievements[achievement_id].name);
    game_show_message(game, msg);
}

bool achievements_is_unlocked(Game *game, int achievement_id) {
    if (achievement_id < 0 || achievement_id >= game->achievement_count) return false;
    return game->achievements[achievement_id].unlocked;
}

const char* achievements_get_name(int achievement_id) {
    if (achievement_id < 0 || achievement_id >= 12) return "";
    return ACHIEVEMENT_NAMES[achievement_id];
}

const char* achievements_get_description(int achievement_id) {
    if (achievement_id < 0 || achievement_id >= 12) return "";
    return ACHIEVEMENT_DESCRIPTIONS[achievement_id];
}
