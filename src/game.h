#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define PARK_WIDTH 80
#define PARK_HEIGHT 40
#define MAX_RIDES 100
#define MAX_GUESTS 500
#define MAX_COASTERS 20
#define MAX_TRACK_PIECES 200
#define MAX_ACHIEVEMENTS 20

typedef enum {
    GAME_STATE_MENU,
    GAME_STATE_PLAYING,
    GAME_STATE_PAUSED,
    GAME_STATE_BUILD_MENU,
    GAME_STATE_BUILDING_RIDE,
    GAME_STATE_BUILDING_PATH,
    GAME_STATE_BUILDING_COASTER,
    GAME_STATE_RIDE_INFO,
    GAME_STATE_GUEST_INFO,
    GAME_STATE_FINANCES,
    GAME_STATE_SCENARIO_WIN,
    GAME_STATE_SCENARIO_LOSE,
    GAME_STATE_SAVE_MENU,
    GAME_STATE_LOAD_MENU
} GameStateType;

typedef enum {
    GAME_SPEED_PAUSED = 0,
    GAME_SPEED_NORMAL = 1,
    GAME_SPEED_FAST = 2,
    GAME_SPEED_FASTEST = 3
} GameSpeed;

typedef struct {
    int year;
    int month;
    int day;
    int hour;
} GameDate;

typedef struct {
    int cash;
    int loan;
    int loan_interest;
    int park_value;
    int company_value;
    int total_income;
    int total_expenses;
    int ride_income;
    int shop_income;
    int entrance_income;
    int ride_running_costs;
    int staff_costs;
    int marketing_cost;
    int research_cost;
    int loan_interest_paid;
    int monthly_profit[12];
} Finances;

typedef struct {
    char name[64];
    char description[256];
    int goal_guests;
    int goal_rating;
    int goal_profit;
    int time_limit_years;
    int starting_cash;
    int max_loan;
    bool sandbox_mode;
    bool completed;
} Scenario;

typedef struct {
    char name[32];
    char description[128];
    bool unlocked;
} Achievement;

// Forward declarations
struct Park;
struct Ride;
struct Guest;
struct Coaster;

typedef struct {
    GameStateType state;
    GameSpeed speed;
    GameDate date;

    struct Park *park;
    struct Ride *rides;
    int ride_count;
    struct Guest *guests;
    int guest_count;
    struct Coaster *coasters;
    int coaster_count;

    Finances finances;
    Scenario scenario;
    Achievement achievements[MAX_ACHIEVEMENTS];
    int achievement_count;

    int park_rating;
    int total_guests_ever;

    // Cursor position
    int cursor_x;
    int cursor_y;

    // Selected items
    int selected_ride;
    int selected_guest;
    int selected_build_item;
    int selected_menu_item;

    // UI state
    bool show_paths;
    bool show_guests;
    bool show_ride_names;

    // Timing
    uint64_t tick_count;
    uint64_t last_tick_time;

    // Flags
    bool running;
    bool needs_redraw;

    // Message
    char message[128];
    int message_timer;
} Game;

// Game functions
Game* game_create(void);
void game_destroy(Game *game);
void game_init(Game *game);
void game_update(Game *game);
void game_tick(Game *game);
void game_set_speed(Game *game, GameSpeed speed);
void game_advance_date(Game *game);
void game_show_message(Game *game, const char *msg);
void game_check_achievements(Game *game);
void game_check_scenario(Game *game);
int game_calculate_park_rating(Game *game);

#endif // GAME_H
