#ifndef INPUT_H
#define INPUT_H

#include "game.h"

typedef enum {
    INPUT_NONE = 0,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_SELECT,
    INPUT_CANCEL,
    INPUT_BUILD,
    INPUT_RIDES,
    INPUT_FINANCES,
    INPUT_GUESTS,
    INPUT_SAVE,
    INPUT_LOAD,
    INPUT_PAUSE,
    INPUT_SPEED1,
    INPUT_SPEED2,
    INPUT_SPEED3,
    INPUT_DELETE,
    INPUT_INFO,
    INPUT_QUIT,
    INPUT_HELP,
    INPUT_NEXT,
    INPUT_PREV,
    INPUT_ZOOM_IN,
    INPUT_ZOOM_OUT,
    INPUT_OPEN
} InputAction;

// Input functions
void input_init(void);
InputAction input_get(void);
void input_handle(Game *game, InputAction action);
void input_handle_menu(Game *game, InputAction action);
void input_handle_playing(Game *game, InputAction action);
void input_handle_build_menu(Game *game, InputAction action);
void input_handle_building(Game *game, InputAction action);
void input_handle_coaster_builder(Game *game, InputAction action);

#endif // INPUT_H
