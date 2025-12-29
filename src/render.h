#ifndef RENDER_H
#define RENDER_H

#include <ncurses.h>
#include "game.h"

// Color pairs
#define COLOR_GRASS     1
#define COLOR_PATH      2
#define COLOR_WATER     3
#define COLOR_RIDE      4
#define COLOR_COASTER   5
#define COLOR_GUEST     6
#define COLOR_UI        7
#define COLOR_MONEY     8
#define COLOR_WARNING   9
#define COLOR_SUCCESS   10
#define COLOR_QUEUE     11
#define COLOR_ENTRANCE  12
#define COLOR_SCENERY   13

// UI dimensions
#define UI_TOP_HEIGHT 3
#define UI_BOTTOM_HEIGHT 2
#define SIDEBAR_WIDTH 25

// ASCII characters
#define CHAR_GRASS      '.'
#define CHAR_PATH       '#'
#define CHAR_WATER      '~'
#define CHAR_GUEST      '@'
#define CHAR_ENTRANCE   'E'
#define CHAR_EXIT       'X'
#define CHAR_CURSOR     '+'

// Rendering functions
void render_init(void);
void render_cleanup(void);
void render_frame(Game *game);
void render_park(Game *game);
void render_ui_top(Game *game);
void render_ui_bottom(Game *game);
void render_sidebar(Game *game);
void render_build_menu(Game *game);
void render_ride_info(Game *game, int ride_id);
void render_guest_info(Game *game, int guest_id);
void render_finances(Game *game);
void render_coaster_builder(Game *game, int coaster_id);
void render_main_menu(void);
void render_message(Game *game);
void render_cursor(Game *game);

// Helper functions
void render_box(int x, int y, int w, int h, const char *title);
void render_progress_bar(int x, int y, int width, int value, int max, int color);
void render_money(int x, int y, int amount);
void render_rating(int x, int y, int rating);

#endif // RENDER_H
