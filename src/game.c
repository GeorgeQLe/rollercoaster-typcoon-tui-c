#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "park.h"
#include "rides.h"
#include "coaster.h"
#include "guests.h"
#include "finance.h"
#include "scenarios.h"

Game* game_create(void) {
    Game *game = calloc(1, sizeof(Game));
    if (!game) return NULL;

    game->park = park_create();
    game->rides = calloc(MAX_RIDES, sizeof(Ride));
    game->guests = calloc(MAX_GUESTS, sizeof(Guest));
    game->coasters = calloc(MAX_COASTERS, sizeof(Coaster));

    if (!game->park || !game->rides || !game->guests || !game->coasters) {
        game_destroy(game);
        return NULL;
    }

    return game;
}

void game_destroy(Game *game) {
    if (!game) return;
    if (game->park) park_destroy(game->park);
    if (game->rides) free(game->rides);
    if (game->guests) free(game->guests);
    if (game->coasters) free(game->coasters);
    free(game);
}

void game_init(Game *game) {
    game->state = GAME_STATE_MENU;
    game->speed = GAME_SPEED_NORMAL;
    game->running = true;
    game->needs_redraw = true;

    // Initialize date
    game->date.year = 1;
    game->date.month = 3;  // March
    game->date.day = 1;
    game->date.hour = 8;

    // Initialize cursor
    game->cursor_x = PARK_WIDTH / 2;
    game->cursor_y = PARK_HEIGHT / 2;

    // Initialize park
    park_init(game->park);

    // Initialize finances with default scenario values
    finance_init(&game->finances, 10000, 10000);

    // Initialize counters
    game->ride_count = 0;
    game->guest_count = 0;
    game->coaster_count = 0;
    game->park_rating = 500;
    game->total_guests_ever = 0;
    game->tick_count = 0;

    // UI state
    game->show_paths = true;
    game->show_guests = true;
    game->show_ride_names = false;
    game->selected_ride = -1;
    game->selected_guest = -1;
    game->selected_build_item = 0;
    game->selected_menu_item = 0;

    // Message
    game->message[0] = '\0';
    game->message_timer = 0;

    // Initialize achievements
    achievements_init(game);
}

void game_update(Game *game) {
    if (game->state != GAME_STATE_PLAYING) return;
    if (game->speed == GAME_SPEED_PAUSED) return;

    // Update based on game speed
    int ticks = (game->speed == GAME_SPEED_FASTEST) ? 4 :
                (game->speed == GAME_SPEED_FAST) ? 2 : 1;

    for (int i = 0; i < ticks; i++) {
        game_tick(game);
    }
}

void game_tick(Game *game) {
    game->tick_count++;

    // Every 10 ticks = 1 game minute
    if (game->tick_count % 10 == 0) {
        game_advance_date(game);
    }

    // Update all rides
    for (int i = 0; i < game->ride_count; i++) {
        if (game->rides[i].id >= 0) {
            ride_update(game, &game->rides[i]);
        }
    }

    // Update all coasters
    for (int i = 0; i < game->coaster_count; i++) {
        if (game->coasters[i].id >= 0) {
            coaster_update(game, &game->coasters[i]);
        }
    }

    // Update all guests
    for (int i = 0; i < game->guest_count; i++) {
        if (game->guests[i].id >= 0) {
            guest_update(game, &game->guests[i]);
        }
    }

    // Spawn new guests based on park rating
    if (game->tick_count % 50 == 0) {
        int spawn_chance = game->park_rating / 100;
        if (rand() % 10 < spawn_chance && game->guest_count < MAX_GUESTS) {
            guest_spawn(game);
        }
    }

    // Update park rating
    if (game->tick_count % 100 == 0) {
        game->park_rating = game_calculate_park_rating(game);
    }

    // Check achievements
    if (game->tick_count % 200 == 0) {
        game_check_achievements(game);
    }

    // Update message timer
    if (game->message_timer > 0) {
        game->message_timer--;
        if (game->message_timer == 0) {
            game->message[0] = '\0';
        }
    }

    game->needs_redraw = true;
}

void game_set_speed(Game *game, GameSpeed speed) {
    game->speed = speed;
    const char *speed_names[] = {"Paused", "Normal", "Fast", "Fastest"};
    game_show_message(game, speed_names[speed]);
}

void game_advance_date(Game *game) {
    game->date.hour++;
    if (game->date.hour >= 24) {
        game->date.hour = 0;
        game->date.day++;

        // Update finances daily
        finance_update(game);

        // Days per month (simplified - all months have 30 days)
        if (game->date.day > 30) {
            game->date.day = 1;
            game->date.month++;
            finance_monthly_update(game);

            if (game->date.month > 12) {
                game->date.month = 1;
                game->date.year++;
                finance_yearly_update(game);

                // Check scenario time limit
                game_check_scenario(game);
            }
        }
    }
}

void game_show_message(Game *game, const char *msg) {
    strncpy(game->message, msg, sizeof(game->message) - 1);
    game->message[sizeof(game->message) - 1] = '\0';
    game->message_timer = 100;  // Show for ~100 ticks
}

void game_check_achievements(Game *game) {
    achievements_check(game);
}

void game_check_scenario(Game *game) {
    if (game->scenario.sandbox_mode) return;

    if (scenario_check_win(game)) {
        game->state = GAME_STATE_SCENARIO_WIN;
        game->scenario.completed = true;
    } else if (scenario_check_lose(game)) {
        game->state = GAME_STATE_SCENARIO_LOSE;
    }
}

int game_calculate_park_rating(Game *game) {
    int rating = 500;  // Base rating

    // Bonus for guests
    int guests = guest_count_in_park(game);
    rating += guests / 2;

    // Bonus for average happiness
    int avg_happiness = guest_average_happiness(game);
    rating += (avg_happiness - 128) / 2;

    // Bonus for ride variety
    int ride_types[RIDE_TYPE_COUNT] = {0};
    for (int i = 0; i < game->ride_count; i++) {
        if (game->rides[i].id >= 0 && game->rides[i].status == RIDE_STATUS_OPEN) {
            ride_types[game->rides[i].type]++;
        }
    }
    int variety = 0;
    for (int i = 0; i < RIDE_TYPE_COUNT; i++) {
        if (ride_types[i] > 0) variety++;
    }
    rating += variety * 10;

    // Bonus for coasters
    rating += game->coaster_count * 20;

    // Clamp rating
    if (rating < 0) rating = 0;
    if (rating > 999) rating = 999;

    return rating;
}
