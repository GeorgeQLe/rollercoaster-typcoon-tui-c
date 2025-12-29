#ifndef SAVE_H
#define SAVE_H

#include "game.h"

#define SAVE_MAGIC "RCT1"
#define SAVE_VERSION 1
#define MAX_SAVE_SLOTS 10
#define SAVE_DIR "saves"

typedef struct {
    char magic[4];
    int version;
    char park_name[64];
    int year;
    int month;
    int cash;
    int guests;
    int rating;
    time_t save_time;
} SaveHeader;

// Save/Load functions
bool save_game(Game *game, int slot);
bool load_game(Game *game, int slot);
bool save_exists(int slot);
SaveHeader* save_get_header(int slot);
void save_delete(int slot);
const char* save_get_filename(int slot);
bool save_create_directory(void);

// Auto-save
void save_auto(Game *game);
bool save_auto_exists(void);
bool load_auto(Game *game);

#endif // SAVE_H
