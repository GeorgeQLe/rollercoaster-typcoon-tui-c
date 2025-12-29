#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "game.h"
#include "park.h"
#include "rides.h"
#include "coaster.h"
#include "guests.h"
#include "finance.h"
#include "render.h"
#include "input.h"
#include "ui.h"
#include "scenarios.h"
#include "save.h"

#define TARGET_FPS 30
#define FRAME_DELAY_US (1000000 / TARGET_FPS)

static uint64_t get_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    // Seed random number generator
    srand((unsigned int)time(NULL));

    // Create game
    Game *game = game_create();
    if (!game) {
        fprintf(stderr, "Failed to create game!\n");
        return 1;
    }

    // Initialize game
    game_init(game);

    // Load sandbox scenario by default
    scenario_init(game, SCENARIO_SANDBOX);

    // Initialize systems
    render_init();
    input_init();
    ui_init();
    rides_init(game);
    guests_init(game);

    // Open all rides by default
    for (int i = 0; i < game->ride_count; i++) {
        if (game->rides[i].id >= 0) {
            ride_open(&game->rides[i]);
        }
    }

    // Main game loop
    uint64_t last_frame_time = get_time_us();
    uint64_t last_autosave = last_frame_time;
    const uint64_t autosave_interval = 300000000;  // 5 minutes in microseconds

    while (game->running) {
        uint64_t frame_start = get_time_us();

        // Handle input
        InputAction action = input_get();
        input_handle(game, action);

        // Update game
        game_update(game);

        // Render
        if (game->needs_redraw) {
            render_frame(game);
            game->needs_redraw = false;
        }

        // Auto-save periodically
        if (frame_start - last_autosave > autosave_interval) {
            save_auto(game);
            last_autosave = frame_start;
        }

        // Frame rate limiting
        uint64_t frame_end = get_time_us();
        uint64_t frame_time = frame_end - frame_start;
        if (frame_time < FRAME_DELAY_US) {
            usleep((unsigned int)(FRAME_DELAY_US - frame_time));
        }

        last_frame_time = frame_start;
    }

    // Cleanup
    ui_cleanup();
    render_cleanup();
    game_destroy(game);

    printf("\nThanks for playing Roller Coaster Tycoon - Terminal Edition!\n");
    return 0;
}
