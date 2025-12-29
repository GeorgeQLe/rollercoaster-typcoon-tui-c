#include <ncurses.h>
#include "input.h"
#include "game.h"
#include "park.h"
#include "rides.h"
#include "coaster.h"
#include "guests.h"
#include "finance.h"

void input_init(void) {
    // Input is initialized in render_init via ncurses
}

InputAction input_get(void) {
    int ch = getch();

    switch (ch) {
        case KEY_UP:
        case 'w':
        case 'W':
            return INPUT_UP;

        case KEY_DOWN:
        case 's':
        case 'S':
            return INPUT_DOWN;

        case KEY_LEFT:
        case 'a':
        case 'A':
            return INPUT_LEFT;

        case KEY_RIGHT:
        case 'd':
        case 'D':
            return INPUT_RIGHT;

        case '\n':
        case ' ':
            return INPUT_SELECT;

        case 27:  // ESC
            return INPUT_CANCEL;

        case 'b':
        case 'B':
            return INPUT_BUILD;

        case 'r':
        case 'R':
            return INPUT_RIDES;

        case 'f':
        case 'F':
            return INPUT_FINANCES;

        case 'g':
        case 'G':
            return INPUT_GUESTS;

        case 'p':
        case 'P':
            return INPUT_PAUSE;

        case '1':
            return INPUT_SPEED1;

        case '2':
            return INPUT_SPEED2;

        case '3':
            return INPUT_SPEED3;

        case 'x':
        case 'X':
        case KEY_DC:
            return INPUT_DELETE;

        case 'i':
        case 'I':
            return INPUT_INFO;

        case 'q':
        case 'Q':
            return INPUT_QUIT;

        case 'h':
        case 'H':
        case '?':
            return INPUT_HELP;

        case 'n':
        case 'N':
        case KEY_NPAGE:
            return INPUT_NEXT;

        case KEY_PPAGE:
            return INPUT_PREV;

        case '+':
        case '=':
            return INPUT_ZOOM_IN;

        case '-':
        case '_':
            return INPUT_ZOOM_OUT;

        case 'o':
        case 'O':
            return INPUT_OPEN;

        default:
            return INPUT_NONE;
    }
}

void input_handle(Game *game, InputAction action) {
    if (action == INPUT_NONE) return;

    switch (game->state) {
        case GAME_STATE_MENU:
            input_handle_menu(game, action);
            break;

        case GAME_STATE_PLAYING:
            input_handle_playing(game, action);
            break;

        case GAME_STATE_BUILD_MENU:
            input_handle_build_menu(game, action);
            break;

        case GAME_STATE_BUILDING_PATH:
        case GAME_STATE_BUILDING_RIDE:
            input_handle_building(game, action);
            break;

        case GAME_STATE_BUILDING_COASTER:
            input_handle_coaster_builder(game, action);
            break;

        case GAME_STATE_PAUSED:
            if (action == INPUT_PAUSE || action == INPUT_CANCEL) {
                game->state = GAME_STATE_PLAYING;
            } else if (action == INPUT_QUIT) {
                game->running = false;
            }
            break;

        case GAME_STATE_RIDE_INFO:
            if (action == INPUT_CANCEL) {
                game->state = GAME_STATE_PLAYING;
                game->selected_ride = -1;
            } else if (action == INPUT_ZOOM_IN) {
                // Increase price
                if (game->selected_ride >= 0) {
                    Ride *ride = &game->rides[game->selected_ride];
                    ride_set_price(ride, ride->price + 5);
                }
            } else if (action == INPUT_ZOOM_OUT) {
                // Decrease price
                if (game->selected_ride >= 0) {
                    Ride *ride = &game->rides[game->selected_ride];
                    ride_set_price(ride, ride->price - 5);
                }
            } else if (action == INPUT_OPEN) {
                // Toggle open/close
                if (game->selected_ride >= 0) {
                    Ride *ride = &game->rides[game->selected_ride];
                    if (ride->status == RIDE_STATUS_OPEN) {
                        ride_close(ride);
                        game_show_message(game, "Ride closed");
                    } else if (ride->status == RIDE_STATUS_CLOSED) {
                        ride_open(ride);
                        game_show_message(game, "Ride opened");
                    }
                }
            } else if (action == INPUT_NEXT) {
                // Next ride
                for (int i = game->selected_ride + 1; i < MAX_RIDES; i++) {
                    if (game->rides[i].id >= 0) {
                        game->selected_ride = i;
                        break;
                    }
                }
            } else if (action == INPUT_PREV) {
                // Previous ride
                for (int i = game->selected_ride - 1; i >= 0; i--) {
                    if (game->rides[i].id >= 0) {
                        game->selected_ride = i;
                        break;
                    }
                }
            }
            break;

        case GAME_STATE_GUEST_INFO:
            if (action == INPUT_CANCEL) {
                game->state = GAME_STATE_PLAYING;
                game->selected_guest = -1;
            } else if (action == INPUT_NEXT) {
                // Next guest
                for (int i = game->selected_guest + 1; i < MAX_GUESTS; i++) {
                    if (game->guests[i].id >= 0) {
                        game->selected_guest = i;
                        break;
                    }
                }
            } else if (action == INPUT_PREV) {
                // Previous guest
                for (int i = game->selected_guest - 1; i >= 0; i--) {
                    if (game->guests[i].id >= 0) {
                        game->selected_guest = i;
                        break;
                    }
                }
            }
            break;

        case GAME_STATE_FINANCES:
            if (action == INPUT_CANCEL) {
                game->state = GAME_STATE_PLAYING;
            } else if (action == INPUT_ZOOM_IN) {
                // Take loan
                finance_take_loan(game, 1000);
            } else if (action == INPUT_ZOOM_OUT) {
                // Pay loan
                finance_pay_loan(game, 1000);
            }
            break;

        default:
            break;
    }

    game->needs_redraw = true;
}

void input_handle_menu(Game *game, InputAction action) {
    switch (action) {
        case INPUT_SELECT:
            game->state = GAME_STATE_PLAYING;
            break;

        case INPUT_QUIT:
            game->running = false;
            break;

        default:
            break;
    }
}

void input_handle_playing(Game *game, InputAction action) {
    switch (action) {
        case INPUT_UP:
            if (game->cursor_y > 0) game->cursor_y--;
            break;

        case INPUT_DOWN:
            if (game->cursor_y < PARK_HEIGHT - 1) game->cursor_y++;
            break;

        case INPUT_LEFT:
            if (game->cursor_x > 0) game->cursor_x--;
            break;

        case INPUT_RIGHT:
            if (game->cursor_x < PARK_WIDTH - 1) game->cursor_x++;
            break;

        case INPUT_BUILD:
            game->state = GAME_STATE_BUILD_MENU;
            game->selected_build_item = 0;
            break;

        case INPUT_RIDES:
            // Show ride list - find first ride
            for (int i = 0; i < MAX_RIDES; i++) {
                if (game->rides[i].id >= 0) {
                    game->selected_ride = i;
                    game->state = GAME_STATE_RIDE_INFO;
                    break;
                }
            }
            break;

        case INPUT_FINANCES:
            game->state = GAME_STATE_FINANCES;
            break;

        case INPUT_GUESTS:
            // Show guest info - find first guest
            for (int i = 0; i < MAX_GUESTS; i++) {
                if (game->guests[i].id >= 0) {
                    game->selected_guest = i;
                    game->state = GAME_STATE_GUEST_INFO;
                    break;
                }
            }
            break;

        case INPUT_PAUSE:
            game->state = GAME_STATE_PAUSED;
            break;

        case INPUT_SPEED1:
            game_set_speed(game, GAME_SPEED_NORMAL);
            break;

        case INPUT_SPEED2:
            game_set_speed(game, GAME_SPEED_FAST);
            break;

        case INPUT_SPEED3:
            game_set_speed(game, GAME_SPEED_FASTEST);
            break;

        case INPUT_SELECT:
            // Check what's at cursor
            {
                Tile *tile = park_get_tile(game->park, game->cursor_x, game->cursor_y);
                if (tile && tile->ride_id >= 0) {
                    game->selected_ride = tile->ride_id;
                    game->state = GAME_STATE_RIDE_INFO;
                }
            }
            break;

        case INPUT_QUIT:
            game->running = false;
            break;

        default:
            break;
    }
}

void input_handle_build_menu(Game *game, InputAction action) {
    switch (action) {
        case INPUT_UP:
            if (game->selected_build_item > 0) {
                game->selected_build_item--;
            }
            break;

        case INPUT_DOWN:
            if (game->selected_build_item < 11) {
                game->selected_build_item++;
            }
            break;

        case INPUT_SELECT:
            // Select build item
            switch (game->selected_build_item) {
                case 0:  // Path
                    game->state = GAME_STATE_BUILDING_PATH;
                    break;
                case 1:  // Carousel
                    ride_create(game, RIDE_TYPE_CAROUSEL, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 2:  // Ferris Wheel
                    ride_create(game, RIDE_TYPE_FERRIS_WHEEL, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 3:  // Bumper Cars
                    ride_create(game, RIDE_TYPE_BUMPER_CARS, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 4:  // Drop Tower
                    ride_create(game, RIDE_TYPE_DROP_TOWER, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 5:  // Log Flume
                    ride_create(game, RIDE_TYPE_LOG_FLUME, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 6:  // Food Stall
                    ride_create(game, RIDE_TYPE_FOOD_STALL, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 7:  // Drink Stall
                    ride_create(game, RIDE_TYPE_DRINK_STALL, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 8:  // Restroom
                    ride_create(game, RIDE_TYPE_RESTROOM, game->cursor_x, game->cursor_y);
                    game->state = GAME_STATE_PLAYING;
                    break;
                case 9:  // Roller Coaster
                    coaster_create(game, COASTER_TYPE_STEEL, game->cursor_x, game->cursor_y, DIR_NORTH);
                    game->state = GAME_STATE_BUILDING_COASTER;
                    break;
                default:
                    game->state = GAME_STATE_PLAYING;
                    break;
            }
            break;

        case INPUT_CANCEL:
            game->state = GAME_STATE_PLAYING;
            break;

        default:
            break;
    }
}

void input_handle_building(Game *game, InputAction action) {
    switch (action) {
        case INPUT_UP:
            if (game->cursor_y > 0) game->cursor_y--;
            break;

        case INPUT_DOWN:
            if (game->cursor_y < PARK_HEIGHT - 1) game->cursor_y++;
            break;

        case INPUT_LEFT:
            if (game->cursor_x > 0) game->cursor_x--;
            break;

        case INPUT_RIGHT:
            if (game->cursor_x < PARK_WIDTH - 1) game->cursor_x++;
            break;

        case INPUT_SELECT:
            if (game->state == GAME_STATE_BUILDING_PATH) {
                if (park_place_path(game->park, game->cursor_x, game->cursor_y)) {
                    finance_spend(game, 50);  // Path cost
                }
            }
            break;

        case INPUT_DELETE:
            if (game->state == GAME_STATE_BUILDING_PATH) {
                park_remove_path(game->park, game->cursor_x, game->cursor_y);
            }
            break;

        case INPUT_CANCEL:
            game->state = GAME_STATE_PLAYING;
            break;

        default:
            break;
    }
}

void input_handle_coaster_builder(Game *game, InputAction action) {
    // Find the coaster being built
    Coaster *coaster = NULL;
    for (int i = 0; i < game->coaster_count; i++) {
        if (game->coasters[i].id >= 0 && !game->coasters[i].complete) {
            coaster = &game->coasters[i];
            break;
        }
    }

    if (!coaster) {
        game->state = GAME_STATE_PLAYING;
        return;
    }

    switch (action) {
        case INPUT_UP:
            // Add slope up
            if (coaster_can_add_track(coaster, TRACK_SLOPE_UP)) {
                coaster_add_track(coaster, TRACK_SLOPE_UP);
            }
            break;

        case INPUT_DOWN:
            // Add slope down
            if (coaster_can_add_track(coaster, TRACK_SLOPE_DOWN)) {
                coaster_add_track(coaster, TRACK_SLOPE_DOWN);
            }
            break;

        case INPUT_LEFT:
            // Add left turn
            if (coaster_can_add_track(coaster, TRACK_TURN_LEFT)) {
                coaster_add_track(coaster, TRACK_TURN_LEFT);
            }
            break;

        case INPUT_RIGHT:
            // Add right turn
            if (coaster_can_add_track(coaster, TRACK_TURN_RIGHT)) {
                coaster_add_track(coaster, TRACK_TURN_RIGHT);
            }
            break;

        case INPUT_SELECT:
            // Add straight piece
            if (coaster_can_add_track(coaster, TRACK_STRAIGHT)) {
                coaster_add_track(coaster, TRACK_STRAIGHT);
            }
            break;

        case INPUT_DELETE:
            // Remove last piece
            coaster_remove_last_track(coaster);
            break;

        case INPUT_NEXT:
            // Try to complete the coaster
            if (coaster_complete(coaster)) {
                game_show_message(game, "Coaster completed!");
                coaster_test(game, coaster);
                // Open the associated ride
                if (coaster->ride_id >= 0) {
                    game->rides[coaster->ride_id].status = RIDE_STATUS_OPEN;
                    game->rides[coaster->ride_id].excitement = (int)coaster->excitement;
                    game->rides[coaster->ride_id].intensity = (int)coaster->intensity;
                    game->rides[coaster->ride_id].nausea = (int)coaster->nausea;
                }
                game->state = GAME_STATE_PLAYING;
            } else {
                game_show_message(game, "Track doesn't form a circuit!");
            }
            break;

        case INPUT_CANCEL:
            game->state = GAME_STATE_PLAYING;
            break;

        default:
            break;
    }
}
