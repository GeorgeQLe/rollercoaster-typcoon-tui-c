#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include "save.h"
#include "park.h"
#include "rides.h"
#include "coaster.h"
#include "guests.h"

static char save_path[256];

bool save_create_directory(void) {
    struct stat st = {0};
    if (stat(SAVE_DIR, &st) == -1) {
        #ifdef _WIN32
        return mkdir(SAVE_DIR) == 0;
        #else
        return mkdir(SAVE_DIR, 0755) == 0;
        #endif
    }
    return true;
}

const char* save_get_filename(int slot) {
    snprintf(save_path, sizeof(save_path), "%s/save%d.rct", SAVE_DIR, slot);
    return save_path;
}

bool save_game(Game *game, int slot) {
    if (!save_create_directory()) {
        game_show_message(game, "Failed to create save directory!");
        return false;
    }

    const char *filename = save_get_filename(slot);
    FILE *f = fopen(filename, "wb");
    if (!f) {
        game_show_message(game, "Failed to open save file!");
        return false;
    }

    // Write header
    SaveHeader header;
    memcpy(header.magic, SAVE_MAGIC, 4);
    header.version = SAVE_VERSION;
    strncpy(header.park_name, game->park->name, sizeof(header.park_name) - 1);
    header.year = game->date.year;
    header.month = game->date.month;
    header.cash = game->finances.cash;
    header.guests = game->guest_count;
    header.rating = game->park_rating;
    header.save_time = time(NULL);

    fwrite(&header, sizeof(SaveHeader), 1, f);

    // Write game state
    fwrite(&game->state, sizeof(GameStateType), 1, f);
    fwrite(&game->speed, sizeof(GameSpeed), 1, f);
    fwrite(&game->date, sizeof(GameDate), 1, f);
    fwrite(&game->finances, sizeof(Finances), 1, f);
    fwrite(&game->scenario, sizeof(Scenario), 1, f);
    fwrite(&game->park_rating, sizeof(int), 1, f);
    fwrite(&game->total_guests_ever, sizeof(int), 1, f);
    fwrite(&game->tick_count, sizeof(uint64_t), 1, f);

    // Write park
    fwrite(game->park, sizeof(Park), 1, f);

    // Write rides
    fwrite(&game->ride_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_RIDES; i++) {
        fwrite(&game->rides[i], sizeof(Ride), 1, f);
    }

    // Write coasters
    fwrite(&game->coaster_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_COASTERS; i++) {
        fwrite(&game->coasters[i], sizeof(Coaster), 1, f);
    }

    // Write guests
    fwrite(&game->guest_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_GUESTS; i++) {
        fwrite(&game->guests[i], sizeof(Guest), 1, f);
    }

    // Write achievements
    fwrite(&game->achievement_count, sizeof(int), 1, f);
    fwrite(game->achievements, sizeof(Achievement), MAX_ACHIEVEMENTS, f);

    fclose(f);
    game_show_message(game, "Game saved!");
    return true;
}

bool load_game(Game *game, int slot) {
    const char *filename = save_get_filename(slot);
    FILE *f = fopen(filename, "rb");
    if (!f) {
        game_show_message(game, "Save file not found!");
        return false;
    }

    // Read header
    SaveHeader header;
    if (fread(&header, sizeof(SaveHeader), 1, f) != 1) {
        fclose(f);
        game_show_message(game, "Failed to read save header!");
        return false;
    }

    // Verify magic
    if (memcmp(header.magic, SAVE_MAGIC, 4) != 0) {
        fclose(f);
        game_show_message(game, "Invalid save file!");
        return false;
    }

    // Verify version
    if (header.version != SAVE_VERSION) {
        fclose(f);
        game_show_message(game, "Incompatible save version!");
        return false;
    }

    // Read game state
    fread(&game->state, sizeof(GameStateType), 1, f);
    fread(&game->speed, sizeof(GameSpeed), 1, f);
    fread(&game->date, sizeof(GameDate), 1, f);
    fread(&game->finances, sizeof(Finances), 1, f);
    fread(&game->scenario, sizeof(Scenario), 1, f);
    fread(&game->park_rating, sizeof(int), 1, f);
    fread(&game->total_guests_ever, sizeof(int), 1, f);
    fread(&game->tick_count, sizeof(uint64_t), 1, f);

    // Read park
    fread(game->park, sizeof(Park), 1, f);

    // Read rides
    fread(&game->ride_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_RIDES; i++) {
        fread(&game->rides[i], sizeof(Ride), 1, f);
    }

    // Read coasters
    fread(&game->coaster_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_COASTERS; i++) {
        fread(&game->coasters[i], sizeof(Coaster), 1, f);
    }

    // Read guests
    fread(&game->guest_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_GUESTS; i++) {
        fread(&game->guests[i], sizeof(Guest), 1, f);
    }

    // Read achievements
    fread(&game->achievement_count, sizeof(int), 1, f);
    fread(game->achievements, sizeof(Achievement), MAX_ACHIEVEMENTS, f);

    fclose(f);

    game->state = GAME_STATE_PLAYING;
    game->needs_redraw = true;
    game_show_message(game, "Game loaded!");
    return true;
}

bool save_exists(int slot) {
    const char *filename = save_get_filename(slot);
    FILE *f = fopen(filename, "rb");
    if (f) {
        fclose(f);
        return true;
    }
    return false;
}

SaveHeader* save_get_header(int slot) {
    static SaveHeader header;
    const char *filename = save_get_filename(slot);

    FILE *f = fopen(filename, "rb");
    if (!f) return NULL;

    if (fread(&header, sizeof(SaveHeader), 1, f) != 1) {
        fclose(f);
        return NULL;
    }

    fclose(f);

    if (memcmp(header.magic, SAVE_MAGIC, 4) != 0) {
        return NULL;
    }

    return &header;
}

void save_delete(int slot) {
    const char *filename = save_get_filename(slot);
    remove(filename);
}

void save_auto(Game *game) {
    snprintf(save_path, sizeof(save_path), "%s/autosave.rct", SAVE_DIR);

    if (!save_create_directory()) return;

    FILE *f = fopen(save_path, "wb");
    if (!f) return;

    // Same as save_game but to autosave file
    SaveHeader header;
    memcpy(header.magic, SAVE_MAGIC, 4);
    header.version = SAVE_VERSION;
    strncpy(header.park_name, game->park->name, sizeof(header.park_name) - 1);
    header.year = game->date.year;
    header.month = game->date.month;
    header.cash = game->finances.cash;
    header.guests = game->guest_count;
    header.rating = game->park_rating;
    header.save_time = time(NULL);

    fwrite(&header, sizeof(SaveHeader), 1, f);
    fwrite(&game->state, sizeof(GameStateType), 1, f);
    fwrite(&game->speed, sizeof(GameSpeed), 1, f);
    fwrite(&game->date, sizeof(GameDate), 1, f);
    fwrite(&game->finances, sizeof(Finances), 1, f);
    fwrite(&game->scenario, sizeof(Scenario), 1, f);
    fwrite(&game->park_rating, sizeof(int), 1, f);
    fwrite(&game->total_guests_ever, sizeof(int), 1, f);
    fwrite(&game->tick_count, sizeof(uint64_t), 1, f);
    fwrite(game->park, sizeof(Park), 1, f);
    fwrite(&game->ride_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_RIDES; i++) {
        fwrite(&game->rides[i], sizeof(Ride), 1, f);
    }
    fwrite(&game->coaster_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_COASTERS; i++) {
        fwrite(&game->coasters[i], sizeof(Coaster), 1, f);
    }
    fwrite(&game->guest_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_GUESTS; i++) {
        fwrite(&game->guests[i], sizeof(Guest), 1, f);
    }
    fwrite(&game->achievement_count, sizeof(int), 1, f);
    fwrite(game->achievements, sizeof(Achievement), MAX_ACHIEVEMENTS, f);

    fclose(f);
}

bool save_auto_exists(void) {
    snprintf(save_path, sizeof(save_path), "%s/autosave.rct", SAVE_DIR);
    FILE *f = fopen(save_path, "rb");
    if (f) {
        fclose(f);
        return true;
    }
    return false;
}

bool load_auto(Game *game) {
    snprintf(save_path, sizeof(save_path), "%s/autosave.rct", SAVE_DIR);

    FILE *f = fopen(save_path, "rb");
    if (!f) return false;

    SaveHeader header;
    if (fread(&header, sizeof(SaveHeader), 1, f) != 1) {
        fclose(f);
        return false;
    }

    if (memcmp(header.magic, SAVE_MAGIC, 4) != 0 || header.version != SAVE_VERSION) {
        fclose(f);
        return false;
    }

    fread(&game->state, sizeof(GameStateType), 1, f);
    fread(&game->speed, sizeof(GameSpeed), 1, f);
    fread(&game->date, sizeof(GameDate), 1, f);
    fread(&game->finances, sizeof(Finances), 1, f);
    fread(&game->scenario, sizeof(Scenario), 1, f);
    fread(&game->park_rating, sizeof(int), 1, f);
    fread(&game->total_guests_ever, sizeof(int), 1, f);
    fread(&game->tick_count, sizeof(uint64_t), 1, f);
    fread(game->park, sizeof(Park), 1, f);
    fread(&game->ride_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_RIDES; i++) {
        fread(&game->rides[i], sizeof(Ride), 1, f);
    }
    fread(&game->coaster_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_COASTERS; i++) {
        fread(&game->coasters[i], sizeof(Coaster), 1, f);
    }
    fread(&game->guest_count, sizeof(int), 1, f);
    for (int i = 0; i < MAX_GUESTS; i++) {
        fread(&game->guests[i], sizeof(Guest), 1, f);
    }
    fread(&game->achievement_count, sizeof(int), 1, f);
    fread(game->achievements, sizeof(Achievement), MAX_ACHIEVEMENTS, f);

    fclose(f);
    game->state = GAME_STATE_PLAYING;
    return true;
}
