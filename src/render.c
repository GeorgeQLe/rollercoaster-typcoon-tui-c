#define _XOPEN_SOURCE_EXTENDED
#include <locale.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>
#include "render.h"
#include "park.h"
#include "rides.h"
#include "coaster.h"
#include "guests.h"
#include "finance.h"

static WINDOW *main_win = NULL;

void render_init(void) {
    setlocale(LC_ALL, "");

    initscr();
    start_color();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);

    // Initialize color pairs
    init_pair(COLOR_GRASS, COLOR_GREEN, COLOR_BLACK);
    init_pair(COLOR_PATH, COLOR_YELLOW, COLOR_BLACK);
    init_pair(COLOR_WATER, COLOR_CYAN, COLOR_BLUE);
    init_pair(COLOR_RIDE, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(COLOR_COASTER, COLOR_RED, COLOR_BLACK);
    init_pair(COLOR_GUEST, COLOR_WHITE, COLOR_BLACK);
    init_pair(COLOR_UI, COLOR_WHITE, COLOR_BLUE);
    init_pair(COLOR_MONEY, COLOR_GREEN, COLOR_BLACK);
    init_pair(COLOR_WARNING, COLOR_RED, COLOR_BLACK);
    init_pair(COLOR_SUCCESS, COLOR_GREEN, COLOR_BLACK);
    init_pair(COLOR_QUEUE, COLOR_CYAN, COLOR_BLACK);
    init_pair(COLOR_ENTRANCE, COLOR_YELLOW, COLOR_GREEN);
    init_pair(COLOR_SCENERY, COLOR_GREEN, COLOR_BLACK);

    main_win = stdscr;
}

void render_cleanup(void) {
    endwin();
}

void render_frame(Game *game) {
    erase();

    switch (game->state) {
        case GAME_STATE_MENU:
            render_main_menu();
            break;

        case GAME_STATE_PLAYING:
        case GAME_STATE_BUILD_MENU:
        case GAME_STATE_BUILDING_RIDE:
        case GAME_STATE_BUILDING_PATH:
        case GAME_STATE_BUILDING_COASTER:
            render_ui_top(game);
            render_park(game);
            render_ui_bottom(game);
            if (game->state == GAME_STATE_BUILD_MENU) {
                render_build_menu(game);
            }
            render_cursor(game);
            render_message(game);
            break;

        case GAME_STATE_RIDE_INFO:
            render_ui_top(game);
            render_park(game);
            render_ride_info(game, game->selected_ride);
            break;

        case GAME_STATE_GUEST_INFO:
            render_ui_top(game);
            render_park(game);
            render_guest_info(game, game->selected_guest);
            break;

        case GAME_STATE_FINANCES:
            render_ui_top(game);
            render_finances(game);
            break;

        case GAME_STATE_PAUSED:
            render_ui_top(game);
            render_park(game);
            attron(COLOR_PAIR(COLOR_WARNING) | A_BOLD);
            mvprintw(PARK_HEIGHT / 2 + UI_TOP_HEIGHT, PARK_WIDTH / 2 - 4, "[ PAUSED ]");
            attroff(COLOR_PAIR(COLOR_WARNING) | A_BOLD);
            break;

        default:
            break;
    }

    refresh();
}

void render_park(Game *game) {
    Park *park = game->park;
    int offset_y = UI_TOP_HEIGHT;

    for (int y = 0; y < PARK_HEIGHT; y++) {
        for (int x = 0; x < PARK_WIDTH; x++) {
            Tile *tile = &park->tiles[y][x];
            char ch = ' ';
            int color = COLOR_GRASS;

            switch (tile->type) {
                case TILE_GRASS:
                case TILE_EMPTY:
                    ch = '.';
                    color = COLOR_GRASS;
                    break;

                case TILE_PATH:
                    ch = '#';
                    color = COLOR_PATH;
                    break;

                case TILE_QUEUE:
                    ch = ':';
                    color = COLOR_QUEUE;
                    break;

                case TILE_WATER:
                    ch = '~';
                    color = COLOR_WATER;
                    break;

                case TILE_ENTRANCE:
                    ch = 'E';
                    color = COLOR_ENTRANCE;
                    break;

                case TILE_EXIT:
                    ch = 'X';
                    color = COLOR_ENTRANCE;
                    break;

                case TILE_RIDE:
                    if (tile->ride_id >= 0 && tile->ride_id < MAX_RIDES) {
                        Ride *ride = &game->rides[tile->ride_id];
                        const RideDefinition *def = ride_get_definition(ride->type);
                        if (def) {
                            ch = def->ascii_char;
                            color = COLOR_RIDE;
                        }
                    }
                    break;

                case TILE_COASTER_TRACK:
                    ch = '=';
                    color = COLOR_COASTER;
                    break;

                case TILE_SCENERY:
                    ch = '*';
                    color = COLOR_SCENERY;
                    break;

                case TILE_FENCE:
                    ch = '|';
                    color = COLOR_PATH;
                    break;
            }

            attron(COLOR_PAIR(color));
            mvaddch(y + offset_y, x, ch);
            attroff(COLOR_PAIR(color));
        }
    }

    // Render guests on top
    if (game->show_guests) {
        for (int i = 0; i < MAX_GUESTS; i++) {
            Guest *guest = &game->guests[i];
            if (guest->id >= 0 && guest->x >= 0 && guest->x < PARK_WIDTH &&
                guest->y >= 0 && guest->y < PARK_HEIGHT) {
                attron(COLOR_PAIR(COLOR_GUEST) | A_BOLD);
                mvaddch(guest->y + offset_y, guest->x, '@');
                attroff(COLOR_PAIR(COLOR_GUEST) | A_BOLD);
            }
        }
    }

    // Render coaster trains
    for (int c = 0; c < game->coaster_count; c++) {
        Coaster *coaster = &game->coasters[c];
        if (coaster->id >= 0 && coaster->complete) {
            for (int t = 0; t < coaster->train_count; t++) {
                Train *train = &coaster->trains[t];
                if (train->x >= 0 && train->x < PARK_WIDTH &&
                    train->y >= 0 && train->y < PARK_HEIGHT) {
                    attron(COLOR_PAIR(COLOR_COASTER) | A_BOLD);
                    mvaddch(train->y + offset_y, train->x, 'O');
                    attroff(COLOR_PAIR(COLOR_COASTER) | A_BOLD);
                }
            }
        }
    }
}

void render_ui_top(Game *game) {
    // Header bar
    attron(COLOR_PAIR(COLOR_UI));
    for (int x = 0; x < PARK_WIDTH; x++) {
        mvaddch(0, x, ' ');
        mvaddch(1, x, ' ');
        mvaddch(2, x, ' ');
    }

    // Park name and date
    mvprintw(0, 1, "%s", game->park->name);
    mvprintw(0, 30, "Year %d, %s %d",
             game->date.year,
             (const char*[]){"", "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}[game->date.month],
             game->date.day);

    // Stats
    int guests = guest_count_in_park(game);
    mvprintw(1, 1, "Cash: $%d", game->finances.cash);
    mvprintw(1, 20, "Guests: %d", guests);
    mvprintw(1, 35, "Rating: %d", game->park_rating);

    // Speed indicator
    const char *speeds[] = {"[P] 1  2  3", " P [1] 2  3", " P  1 [2] 3", " P  1  2 [3]"};
    mvprintw(1, 55, "Speed: %s", speeds[game->speed]);

    // Loan info
    if (game->finances.loan > 0) {
        mvprintw(2, 1, "Loan: $%d", game->finances.loan);
    }

    attroff(COLOR_PAIR(COLOR_UI));
}

void render_ui_bottom(Game *game) {
    int y = PARK_HEIGHT + UI_TOP_HEIGHT;

    attron(COLOR_PAIR(COLOR_UI));
    for (int x = 0; x < PARK_WIDTH; x++) {
        mvaddch(y, x, ' ');
        mvaddch(y + 1, x, ' ');
    }

    // Contextual controls based on state
    switch (game->state) {
        case GAME_STATE_PLAYING:
            mvprintw(y, 1, "[B]uild  [R]ides  [F]inances  [G]uests  [P]ause  [Q]uit");
            mvprintw(y + 1, 1, "[Arrows] Move  [Enter] Select  [1-3] Speed");
            break;

        case GAME_STATE_BUILD_MENU:
            mvprintw(y, 1, "[Up/Down] Select  [Enter] Build  [Esc] Cancel");
            mvprintw(y + 1, 1, "BUILD MENU - Choose what to build");
            break;

        case GAME_STATE_BUILDING_PATH:
            mvprintw(y, 1, "[Arrows] Move  [Enter] Place Path  [X] Remove  [Esc] Done");
            mvprintw(y + 1, 1, "PATH MODE - Cost: $50 per tile  Pos: (%d,%d)", game->cursor_x, game->cursor_y);
            break;

        case GAME_STATE_BUILDING_RIDE:
            mvprintw(y, 1, "[Arrows] Move  [Enter] Place  [Esc] Cancel");
            mvprintw(y + 1, 1, "PLACE RIDE - Move cursor and press Enter  Pos: (%d,%d)", game->cursor_x, game->cursor_y);
            break;

        case GAME_STATE_BUILDING_COASTER:
            mvprintw(y, 1, "[Arrows] Slope/Turn  [Enter] Straight  [X] Undo  [N] Complete  [Esc] Cancel");
            mvprintw(y + 1, 1, "COASTER BUILDER - Up/Down=Slope  Left/Right=Turn");
            break;

        case GAME_STATE_RIDE_INFO:
            mvprintw(y, 1, "[O] Open/Close  [+/-] Price  [N/PgUp] Next/Prev  [Esc] Close");
            mvprintw(y + 1, 1, "RIDE INFO - Manage this ride");
            break;

        case GAME_STATE_GUEST_INFO:
            mvprintw(y, 1, "[N/PgUp] Next/Prev Guest  [Esc] Close");
            mvprintw(y + 1, 1, "GUEST INFO - View guest details");
            break;

        case GAME_STATE_FINANCES:
            mvprintw(y, 1, "[+] Borrow $1000  [-] Repay $1000  [Esc] Close");
            mvprintw(y + 1, 1, "FINANCES - Manage your money");
            break;

        case GAME_STATE_PAUSED:
            mvprintw(y, 1, "[P] Resume  [Q] Quit");
            mvprintw(y + 1, 1, "PAUSED - Game is paused");
            break;

        default:
            mvprintw(y, 1, "[Esc] Back  [Q] Quit");
            mvprintw(y + 1, 1, "Cursor: (%d, %d)", game->cursor_x, game->cursor_y);
            break;
    }

    attroff(COLOR_PAIR(COLOR_UI));
}

void render_build_menu(Game *game) {
    int menu_x = 5;
    int menu_y = 5;
    int menu_w = 30;
    int menu_h = 18;

    render_box(menu_x, menu_y, menu_w, menu_h, "Build Menu");

    const char *items[] = {
        "1. Path ($50)",
        "2. Carousel ($2800)",
        "3. Ferris Wheel ($4500)",
        "4. Bumper Cars ($3500)",
        "5. Drop Tower ($6500)",
        "6. Log Flume ($5500)",
        "7. Food Stall ($800)",
        "8. Drink Stall ($700)",
        "9. Restroom ($500)",
        "0. Roller Coaster",
        "",
        "ESC - Cancel"
    };

    for (int i = 0; i < 12; i++) {
        if (i == game->selected_build_item) {
            attron(A_REVERSE);
        }
        mvprintw(menu_y + 2 + i, menu_x + 2, "%s", items[i]);
        if (i == game->selected_build_item) {
            attroff(A_REVERSE);
        }
    }
}

void render_ride_info(Game *game, int ride_id) {
    if (ride_id < 0 || ride_id >= MAX_RIDES) return;
    Ride *ride = &game->rides[ride_id];
    if (ride->id < 0) return;

    int x = 5, y = 5, w = 35, h = 15;
    render_box(x, y, w, h, ride->name);

    const RideDefinition *def = ride_get_definition(ride->type);

    mvprintw(y + 2, x + 2, "Type: %s", def->name);
    mvprintw(y + 3, x + 2, "Status: %s", ride_get_status_string(ride->status));
    mvprintw(y + 4, x + 2, "Price: $%d", ride->price);

    if (!def->is_stall) {
        mvprintw(y + 6, x + 2, "Excitement: %d", ride->excitement);
        mvprintw(y + 7, x + 2, "Intensity:  %d", ride->intensity);
        mvprintw(y + 8, x + 2, "Nausea:     %d", ride->nausea);
    }

    mvprintw(y + 10, x + 2, "Customers: %d", ride->customers_total);
    mvprintw(y + 11, x + 2, "Total Income: $%d", ride->income_total);

    mvprintw(y + 13, x + 2, "[O]pen/Close  [+/-] Price  [ESC]");

    (void)game;
}

void render_guest_info(Game *game, int guest_id) {
    if (guest_id < 0 || guest_id >= MAX_GUESTS) return;
    Guest *guest = &game->guests[guest_id];
    if (guest->id < 0) return;

    int x = 5, y = 5, w = 35, h = 18;
    render_box(x, y, w, h, guest->name);

    mvprintw(y + 2, x + 2, "Cash: $%d", guest->cash);
    mvprintw(y + 3, x + 2, "Happiness: %d", guest->happiness);

    mvprintw(y + 5, x + 2, "Hunger:   ");
    render_progress_bar(x + 12, y + 5, 15, guest->hunger, 255, COLOR_WARNING);

    mvprintw(y + 6, x + 2, "Thirst:   ");
    render_progress_bar(x + 12, y + 6, 15, guest->thirst, 255, COLOR_WATER);

    mvprintw(y + 7, x + 2, "Energy:   ");
    render_progress_bar(x + 12, y + 7, 15, guest->energy, 255, COLOR_SUCCESS);

    mvprintw(y + 8, x + 2, "Nausea:   ");
    render_progress_bar(x + 12, y + 8, 15, guest->nausea, 255, COLOR_WARNING);

    mvprintw(y + 10, x + 2, "Rides: %d", guest->rides_ridden);
    mvprintw(y + 11, x + 2, "Spent: $%d", guest->cash_spent);

    if (guest->thought_count > 0) {
        mvprintw(y + 13, x + 2, "Thinking:");
        mvprintw(y + 14, x + 2, "%s", guest_get_thought_string(guest));
    }

    mvprintw(y + 16, x + 2, "[ESC] Close");

    (void)game;
}

void render_finances(Game *game) {
    int x = 5, y = 5, w = 50, h = 25;
    render_box(x, y, w, h, "Finances");

    Finances *f = &game->finances;

    mvprintw(y + 2, x + 2, "=== Current ===");
    attron(COLOR_PAIR(COLOR_MONEY));
    mvprintw(y + 3, x + 2, "Cash:          $%d", f->cash);
    attroff(COLOR_PAIR(COLOR_MONEY));
    mvprintw(y + 4, x + 2, "Loan:          $%d", f->loan);
    mvprintw(y + 5, x + 2, "Park Value:    $%d", f->park_value);
    mvprintw(y + 6, x + 2, "Company Value: $%d", f->company_value);

    mvprintw(y + 8, x + 2, "=== This Month ===");
    attron(COLOR_PAIR(COLOR_SUCCESS));
    mvprintw(y + 9, x + 2, "Ride Income:     $%d", f->ride_income);
    mvprintw(y + 10, x + 2, "Shop Income:     $%d", f->shop_income);
    mvprintw(y + 11, x + 2, "Entrance Income: $%d", f->entrance_income);
    attroff(COLOR_PAIR(COLOR_SUCCESS));

    attron(COLOR_PAIR(COLOR_WARNING));
    mvprintw(y + 13, x + 2, "Running Costs: $%d", f->ride_running_costs);
    mvprintw(y + 14, x + 2, "Loan Interest: $%d", f->loan_interest_paid);
    attroff(COLOR_PAIR(COLOR_WARNING));

    int profit = finance_get_monthly_profit(game);
    int color = profit >= 0 ? COLOR_SUCCESS : COLOR_WARNING;
    attron(COLOR_PAIR(color));
    mvprintw(y + 16, x + 2, "Monthly Profit: $%d", profit);
    attroff(COLOR_PAIR(color));

    mvprintw(y + 18, x + 2, "=== Loan Options ===");
    mvprintw(y + 19, x + 2, "[+] Borrow $1000  [-] Repay $1000");

    mvprintw(y + 21, x + 2, "[ESC] Close");
}

void render_main_menu(void) {
    int w = 50, h = 20;
    int x = (COLS - w) / 2;
    int y = (LINES - h) / 2;

    render_box(x, y, w, h, "ROLLER COASTER TYCOON");

    const char *title[] = {
        "    ____  ____  __    __    __________",
        "   / __ \\/ __ \\/ /   / /   / ____/ __ \\",
        "  / /_/ / / / / /   / /   / __/ / /_/ /",
        " / _, _/ /_/ / /___/ /___/ /___/ _, _/ ",
        "/_/ |_|\\____/_____/_____/_____/_/ |_|  ",
        "   __________  ___   _______________  ",
        "  / ____/ __ \\/   | / ___/_  __/ __/  ",
        " / /   / / / / /| | \\__ \\ / / / _/    ",
        "/ /___/ /_/ / ___ |___/ // / / /___   ",
        "\\____/\\____/_/  |_/____//_/ /_____/   "
    };

    for (int i = 0; i < 10; i++) {
        attron(COLOR_PAIR(COLOR_COASTER) | A_BOLD);
        mvprintw(y + 2 + i, x + 3, "%s", title[i]);
        attroff(COLOR_PAIR(COLOR_COASTER) | A_BOLD);
    }

    mvprintw(y + 14, x + 10, "[ Press ENTER to Start ]");
    mvprintw(y + 16, x + 10, "[ Press Q to Quit ]");

    attron(A_DIM);
    mvprintw(y + 18, x + 5, "Terminal Edition - ASCII Art Version");
    attroff(A_DIM);
}

void render_message(Game *game) {
    if (game->message_timer > 0 && game->message[0] != '\0') {
        int len = strlen(game->message);
        int x = (PARK_WIDTH - len - 4) / 2;
        int y = PARK_HEIGHT + UI_TOP_HEIGHT - 3;

        attron(COLOR_PAIR(COLOR_SUCCESS) | A_BOLD);
        mvprintw(y, x, "[ %s ]", game->message);
        attroff(COLOR_PAIR(COLOR_SUCCESS) | A_BOLD);
    }
}

void render_cursor(Game *game) {
    int x = game->cursor_x;
    int y = game->cursor_y + UI_TOP_HEIGHT;

    attron(A_BLINK | A_BOLD);
    mvaddch(y, x, '+');
    attroff(A_BLINK | A_BOLD);
}

void render_box(int x, int y, int w, int h, const char *title) {
    // Draw box
    attron(COLOR_PAIR(COLOR_UI));

    // Top border
    mvaddch(y, x, '+');
    for (int i = 1; i < w - 1; i++) {
        mvaddch(y, x + i, '-');
    }
    mvaddch(y, x + w - 1, '+');

    // Sides
    for (int i = 1; i < h - 1; i++) {
        mvaddch(y + i, x, '|');
        for (int j = 1; j < w - 1; j++) {
            mvaddch(y + i, x + j, ' ');
        }
        mvaddch(y + i, x + w - 1, '|');
    }

    // Bottom border
    mvaddch(y + h - 1, x, '+');
    for (int i = 1; i < w - 1; i++) {
        mvaddch(y + h - 1, x + i, '-');
    }
    mvaddch(y + h - 1, x + w - 1, '+');

    // Title
    if (title) {
        int title_x = x + (w - strlen(title)) / 2;
        mvprintw(y, title_x, " %s ", title);
    }

    attroff(COLOR_PAIR(COLOR_UI));
}

void render_progress_bar(int x, int y, int width, int value, int max, int color) {
    int filled = (value * width) / max;
    if (filled > width) filled = width;

    mvaddch(y, x, '[');
    for (int i = 0; i < width; i++) {
        if (i < filled) {
            attron(COLOR_PAIR(color));
            mvaddch(y, x + 1 + i, '=');
            attroff(COLOR_PAIR(color));
        } else {
            mvaddch(y, x + 1 + i, ' ');
        }
    }
    mvaddch(y, x + width + 1, ']');
}

void render_money(int x, int y, int amount) {
    int color = amount >= 0 ? COLOR_SUCCESS : COLOR_WARNING;
    attron(COLOR_PAIR(color));
    mvprintw(y, x, "$%d", amount);
    attroff(COLOR_PAIR(color));
}

void render_rating(int x, int y, int rating) {
    int stars = rating / 200;  // 0-999 -> 0-4 stars
    if (stars > 5) stars = 5;

    for (int i = 0; i < 5; i++) {
        if (i < stars) {
            attron(COLOR_PAIR(COLOR_MONEY));
            mvaddch(y, x + i, '*');
            attroff(COLOR_PAIR(COLOR_MONEY));
        } else {
            mvaddch(y, x + i, '.');
        }
    }
}

void render_coaster_builder(Game *game, int coaster_id) {
    (void)game;
    (void)coaster_id;
    // TODO: Implement detailed coaster builder UI
}

void render_sidebar(Game *game) {
    (void)game;
    // Optional sidebar implementation
}
