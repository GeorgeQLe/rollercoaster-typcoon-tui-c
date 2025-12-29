#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "guests.h"
#include "park.h"
#include "rides.h"
#include "finance.h"

const char *GUEST_FIRST_NAMES[] = {
    "Michael", "Katie", "Chris", "Lisa", "John", "Sarah", "David", "Emma",
    "James", "Amy", "Robert", "Rachel", "William", "Megan", "Richard", "Lauren",
    "Thomas", "Ashley", "Daniel", "Nicole", "Matthew", "Jennifer", "Anthony", "Amber",
    "Mark", "Stephanie", "Steven", "Michelle", "Paul", "Heather", "Andrew", "Melissa",
    "Joshua", "Samantha", "Kenneth", "Rebecca", "Kevin", "Elizabeth", "Brian", "Danielle"
};
const int GUEST_FIRST_NAME_COUNT = 40;

const char *GUEST_LAST_NAMES[] = {
    "Smith", "Johnson", "Williams", "Brown", "Jones", "Garcia", "Miller", "Davis",
    "Rodriguez", "Martinez", "Hernandez", "Lopez", "Gonzalez", "Wilson", "Anderson",
    "Thomas", "Taylor", "Moore", "Jackson", "Martin", "Lee", "Perez", "Thompson",
    "White", "Harris", "Sanchez", "Clark", "Ramirez", "Lewis", "Robinson"
};
const int GUEST_LAST_NAME_COUNT = 30;

const char *THOUGHT_STRINGS[] = {
    [THOUGHT_NONE] = "",
    [THOUGHT_WANT_RIDE] = "I want to go on %s!",
    [THOUGHT_HUNGRY] = "I'm hungry!",
    [THOUGHT_THIRSTY] = "I'm thirsty!",
    [THOUGHT_BATHROOM] = "I need to use the bathroom!",
    [THOUGHT_TIRED] = "I'm tired...",
    [THOUGHT_HAPPY] = "I'm having a great time!",
    [THOUGHT_SICK] = "I feel sick...",
    [THOUGHT_LOST] = "I'm lost!",
    [THOUGHT_CROWDED] = "It's too crowded here!",
    [THOUGHT_TOO_EXPENSIVE] = "That's too expensive!",
    [THOUGHT_GREAT_RIDE] = "What a great ride!",
    [THOUGHT_GOOD_VALUE] = "That was good value!",
    [THOUGHT_BAD_VALUE] = "That wasn't worth the money...",
    [THOUGHT_SCARED] = "I'm too scared to go on that!",
};

void guests_init(Game *game) {
    for (int i = 0; i < MAX_GUESTS; i++) {
        game->guests[i].id = -1;
    }
    game->guest_count = 0;
}

Guest* guest_spawn(Game *game) {
    // Find free slot
    int slot = -1;
    for (int i = 0; i < MAX_GUESTS; i++) {
        if (game->guests[i].id < 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) return NULL;

    Guest *guest = &game->guests[slot];
    memset(guest, 0, sizeof(Guest));

    guest->id = slot;
    guest_generate_name(guest);

    // Spawn at entrance
    guest->x = game->park->entrance_x;
    guest->y = game->park->entrance_y - 1;  // Just inside park
    guest->state = GUEST_STATE_WALKING;

    // Initialize needs
    guest->hunger = 50 + rand() % 50;
    guest->thirst = 50 + rand() % 50;
    guest->bathroom = 30 + rand() % 30;
    guest->energy = 200 + rand() % 55;
    guest->happiness = 128 + rand() % 64;
    guest->nausea = 0;

    // Stats
    guest->cash = 30 + rand() % 70;
    guest->cash_spent = 0;
    guest->rides_ridden = 0;
    guest->time_in_park = 0;

    // Preferences
    guest->intensity_tolerance = 30 + rand() % 70;
    guest->nausea_tolerance = 20 + rand() % 60;
    guest->preferred_ride_type = rand() % 5;

    // Flags
    guest->has_map = (rand() % 4 == 0);
    guest->has_umbrella = false;
    guest->has_balloon = false;
    guest->is_vip = (rand() % 50 == 0);
    guest->color = 1 + rand() % 7;

    guest->current_ride = -1;
    guest->target_x = -1;
    guest->target_y = -1;
    guest->thought_count = 0;
    guest->path_length = 0;

    // Pay entrance fee
    int fee = game->park->entrance_fee;
    if (guest->cash >= fee) {
        guest->cash -= fee;
        guest->cash_spent += fee;
        finance_add_income(game, fee, "entrance");
    }

    game->guest_count++;
    game->total_guests_ever++;

    return guest;
}

void guest_destroy(Game *game, int guest_id) {
    if (guest_id < 0 || guest_id >= MAX_GUESTS) return;
    game->guests[guest_id].id = -1;
    game->guest_count--;
}

void guest_update(Game *game, Guest *guest) {
    if (guest->id < 0) return;

    guest->time_in_park++;

    // Update needs
    guest_update_needs(guest);

    // State machine
    switch (guest->state) {
        case GUEST_STATE_WALKING:
            // Move towards target
            if (guest->target_x >= 0 && guest->target_y >= 0) {
                if (guest->path_length > 0 && guest->path_index < guest->path_length) {
                    // Follow path
                    int next = guest->path[guest->path_index];
                    int nx = next % PARK_WIDTH;
                    int ny = next / PARK_WIDTH;

                    // Move towards next path tile
                    if (guest->x < nx) guest->x++;
                    else if (guest->x > nx) guest->x--;
                    else if (guest->y < ny) guest->y++;
                    else if (guest->y > ny) guest->y--;

                    if (guest->x == nx && guest->y == ny) {
                        guest->path_index++;
                    }
                } else {
                    // Reached target or no path
                    guest->target_x = -1;
                    guest->target_y = -1;
                }
            } else {
                // Decide what to do
                guest_decide_action(game, guest);
            }
            break;

        case GUEST_STATE_QUEUING:
            // Wait in queue
            // Happiness slowly decreases
            if (rand() % 50 == 0 && guest->happiness > 0) {
                guest->happiness--;
            }
            break;

        case GUEST_STATE_ON_RIDE:
            // Wait for ride to complete
            if (guest->ride_time_remaining > 0) {
                guest->ride_time_remaining--;
            } else {
                guest_ride_complete(game, guest);
            }
            break;

        case GUEST_STATE_LEAVING:
            // Head towards exit
            if (guest->x == game->park->entrance_x &&
                guest->y == game->park->entrance_y) {
                guest_destroy(game, guest->id);
                return;
            }
            // Move towards entrance
            if (guest->x < game->park->entrance_x) guest->x++;
            else if (guest->x > game->park->entrance_x) guest->x--;
            if (guest->y < game->park->entrance_y) guest->y++;
            else if (guest->y > game->park->entrance_y) guest->y--;
            break;

        case GUEST_STATE_SITTING:
            guest->energy += 2;
            if (guest->energy > 200) {
                guest->energy = 200;
                guest->state = GUEST_STATE_WALKING;
            }
            break;

        case GUEST_STATE_WATCHING:
            guest->happiness++;
            if (guest->happiness > 255) guest->happiness = 255;
            if (rand() % 100 < 5) {
                guest->state = GUEST_STATE_WALKING;
            }
            break;
    }

    // Check if guest should leave
    if (guest->happiness < 30 || guest->time_in_park > 10000) {
        if (guest->state == GUEST_STATE_WALKING) {
            guest->state = GUEST_STATE_LEAVING;
            guest_add_thought(guest, THOUGHT_TIRED, -1);
        }
    }
}

void guest_update_needs(Guest *guest) {
    // Increase needs over time
    if (rand() % 20 == 0) {
        guest->hunger++;
        if (guest->hunger > 255) guest->hunger = 255;
    }
    if (rand() % 15 == 0) {
        guest->thirst++;
        if (guest->thirst > 255) guest->thirst = 255;
    }
    if (rand() % 25 == 0) {
        guest->bathroom++;
        if (guest->bathroom > 255) guest->bathroom = 255;
    }
    if (rand() % 30 == 0) {
        guest->energy--;
        if (guest->energy < 0) guest->energy = 0;
    }

    // Decrease nausea over time
    if (guest->nausea > 0 && rand() % 10 == 0) {
        guest->nausea--;
    }

    // Needs affect happiness
    if (guest->hunger > 200 || guest->thirst > 200 || guest->bathroom > 200) {
        if (guest->happiness > 0) guest->happiness--;
    }
    if (guest->nausea > 100) {
        if (guest->happiness > 0) guest->happiness--;
    }

    // Generate thoughts based on needs
    if (guest->hunger > 180 && guest->thought_count < 8) {
        guest_add_thought(guest, THOUGHT_HUNGRY, -1);
    }
    if (guest->thirst > 180 && guest->thought_count < 8) {
        guest_add_thought(guest, THOUGHT_THIRSTY, -1);
    }
    if (guest->bathroom > 200 && guest->thought_count < 8) {
        guest_add_thought(guest, THOUGHT_BATHROOM, -1);
    }
}

void guest_pathfind(Game *game, Guest *guest, int target_x, int target_y) {
    // Simple BFS pathfinding
    bool visited[PARK_HEIGHT][PARK_WIDTH] = {{false}};
    int parent[PARK_HEIGHT * PARK_WIDTH];
    for (int i = 0; i < PARK_HEIGHT * PARK_WIDTH; i++) parent[i] = -1;

    int queue[PARK_WIDTH * PARK_HEIGHT];
    int front = 0, back = 0;

    int start = guest->y * PARK_WIDTH + guest->x;
    int goal = target_y * PARK_WIDTH + target_x;

    queue[back++] = start;
    visited[guest->y][guest->x] = true;

    while (front < back) {
        int curr = queue[front++];
        int cx = curr % PARK_WIDTH;
        int cy = curr / PARK_WIDTH;

        if (curr == goal) {
            // Reconstruct path
            guest->path_length = 0;
            int node = goal;
            while (node != start && guest->path_length < 100) {
                guest->path[guest->path_length++] = node;
                node = parent[node];
            }
            // Reverse path
            for (int i = 0; i < guest->path_length / 2; i++) {
                int tmp = guest->path[i];
                guest->path[i] = guest->path[guest->path_length - 1 - i];
                guest->path[guest->path_length - 1 - i] = tmp;
            }
            guest->path_index = 0;
            guest->target_x = target_x;
            guest->target_y = target_y;
            return;
        }

        // Check neighbors
        int dx[] = {0, 0, 1, -1};
        int dy[] = {-1, 1, 0, 0};

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (nx < 0 || nx >= PARK_WIDTH || ny < 0 || ny >= PARK_HEIGHT) continue;
            if (visited[ny][nx]) continue;

            Tile *tile = park_get_tile(game->park, nx, ny);
            if (!tile) continue;
            if (tile->type != TILE_PATH && tile->type != TILE_QUEUE &&
                tile->type != TILE_ENTRANCE && tile->type != TILE_EXIT) continue;

            visited[ny][nx] = true;
            parent[ny * PARK_WIDTH + nx] = curr;
            queue[back++] = ny * PARK_WIDTH + nx;
        }
    }

    // No path found
    guest->path_length = 0;
}

void guest_decide_action(Game *game, Guest *guest) {
    // Priority: urgent needs first
    if (guest->bathroom > 200) {
        // Find restroom
        for (int i = 0; i < game->ride_count; i++) {
            Ride *ride = &game->rides[i];
            if (ride->id >= 0 && ride->type == RIDE_TYPE_RESTROOM && ride->status == RIDE_STATUS_OPEN) {
                guest_pathfind(game, guest, ride->x, ride->y);
                if (guest->path_length > 0) return;
            }
        }
    }

    if (guest->hunger > 180) {
        // Find food stall
        for (int i = 0; i < game->ride_count; i++) {
            Ride *ride = &game->rides[i];
            if (ride->id >= 0 && ride->type == RIDE_TYPE_FOOD_STALL && ride->status == RIDE_STATUS_OPEN) {
                if (guest->cash >= ride->price) {
                    guest_pathfind(game, guest, ride->x, ride->y);
                    if (guest->path_length > 0) {
                        guest_enter_queue(game, guest, ride->id);
                        return;
                    }
                }
            }
        }
    }

    if (guest->thirst > 180) {
        // Find drink stall
        for (int i = 0; i < game->ride_count; i++) {
            Ride *ride = &game->rides[i];
            if (ride->id >= 0 && ride->type == RIDE_TYPE_DRINK_STALL && ride->status == RIDE_STATUS_OPEN) {
                if (guest->cash >= ride->price) {
                    guest_pathfind(game, guest, ride->x, ride->y);
                    if (guest->path_length > 0) {
                        guest_enter_queue(game, guest, ride->id);
                        return;
                    }
                }
            }
        }
    }

    // Look for rides
    if (guest->nausea < 50 && guest->energy > 50) {
        for (int i = 0; i < game->ride_count; i++) {
            Ride *ride = &game->rides[i];
            if (ride->id >= 0 && ride->status == RIDE_STATUS_OPEN && !RIDE_DEFS[ride->type].is_stall) {
                // Check if guest can handle the ride
                if (ride->intensity > guest->intensity_tolerance) {
                    guest_add_thought(guest, THOUGHT_SCARED, ride->id);
                    continue;
                }
                if (guest->cash >= ride->price) {
                    guest_pathfind(game, guest, ride->x, ride->y);
                    if (guest->path_length > 0) {
                        guest_enter_queue(game, guest, ride->id);
                        guest_add_thought(guest, THOUGHT_WANT_RIDE, ride->id);
                        return;
                    }
                }
            }
        }
    }

    // Random walk if nothing else to do
    int nx = guest->x + (rand() % 3) - 1;
    int ny = guest->y + (rand() % 3) - 1;
    Tile *tile = park_get_tile(game->park, nx, ny);
    if (tile && (tile->type == TILE_PATH || tile->type == TILE_QUEUE)) {
        guest->x = nx;
        guest->y = ny;
    }
}

void guest_enter_queue(Game *game, Guest *guest, int ride_id) {
    if (ride_id < 0 || ride_id >= MAX_RIDES) return;

    Ride *ride = &game->rides[ride_id];
    if (ride->id < 0) return;

    guest->state = GUEST_STATE_QUEUING;
    guest->current_ride = ride_id;
    guest->queue_position = ride->queue_length;
    ride->queue_length++;

    // Simulate ride time
    guest->ride_time_remaining = 50 + rand() % 50;
    guest->state = GUEST_STATE_ON_RIDE;
}

void guest_ride_complete(Game *game, Guest *guest) {
    if (guest->current_ride < 0) {
        guest->state = GUEST_STATE_WALKING;
        return;
    }

    Ride *ride = &game->rides[guest->current_ride];
    if (ride->id < 0) {
        guest->state = GUEST_STATE_WALKING;
        guest->current_ride = -1;
        return;
    }

    // Pay for ride
    if (guest->cash >= ride->price) {
        guest->cash -= ride->price;
        guest->cash_spent += ride->price;
        ride->income_today += ride->price;
        ride->income_total += ride->price;

        if (RIDE_DEFS[ride->type].is_stall) {
            finance_add_income(game, ride->price, "shop");
            // Satisfy need
            if (ride->type == RIDE_TYPE_FOOD_STALL) {
                guest->hunger = 0;
            } else if (ride->type == RIDE_TYPE_DRINK_STALL || ride->type == RIDE_TYPE_ICE_CREAM_STALL) {
                guest->thirst = 0;
            } else if (ride->type == RIDE_TYPE_RESTROOM) {
                guest->bathroom = 0;
            }
        } else {
            finance_add_income(game, ride->price, "ride");
            guest->rides_ridden++;
            ride->customers_today++;
            ride->customers_total++;

            // Affects on guest
            guest->nausea += ride->nausea / 2;
            if (guest->nausea > 255) guest->nausea = 255;
            guest->happiness += ride->excitement / 5;
            if (guest->happiness > 255) guest->happiness = 255;

            // Thoughts
            if (ride->excitement > 60) {
                guest_add_thought(guest, THOUGHT_GREAT_RIDE, ride->id);
            }
            if (ride->price <= ride->excitement / 2) {
                guest_add_thought(guest, THOUGHT_GOOD_VALUE, ride->id);
            } else if (ride->price > ride->excitement) {
                guest_add_thought(guest, THOUGHT_BAD_VALUE, ride->id);
            }
        }
    }

    ride->queue_length--;
    if (ride->queue_length < 0) ride->queue_length = 0;

    guest->state = GUEST_STATE_WALKING;
    guest->current_ride = -1;
}

void guest_add_thought(Guest *guest, ThoughtType type, int ride_id) {
    // Check if we already have this thought
    for (int i = 0; i < guest->thought_count; i++) {
        if (guest->thoughts[i].type == type && guest->thoughts[i].ride_id == ride_id) {
            return;  // Already have this thought
        }
    }

    if (guest->thought_count >= 8) {
        // Remove oldest thought
        for (int i = 0; i < 7; i++) {
            guest->thoughts[i] = guest->thoughts[i + 1];
        }
        guest->thought_count = 7;
    }

    guest->thoughts[guest->thought_count].type = type;
    guest->thoughts[guest->thought_count].ride_id = ride_id;
    guest->thoughts[guest->thought_count].time = 0;
    guest->thought_count++;
}

void guest_generate_name(Guest *guest) {
    const char *first = GUEST_FIRST_NAMES[rand() % GUEST_FIRST_NAME_COUNT];
    const char *last = GUEST_LAST_NAMES[rand() % GUEST_LAST_NAME_COUNT];
    snprintf(guest->name, sizeof(guest->name), "%s %s", first, last);
}

const char* guest_get_thought_string(Guest *guest) {
    if (guest->thought_count == 0) {
        return "";
    }

    Thought *t = &guest->thoughts[guest->thought_count - 1];
    return THOUGHT_STRINGS[t->type];
}

int guest_count_in_park(Game *game) {
    int count = 0;
    for (int i = 0; i < MAX_GUESTS; i++) {
        if (game->guests[i].id >= 0 && game->guests[i].state != GUEST_STATE_LEAVING) {
            count++;
        }
    }
    return count;
}

int guest_average_happiness(Game *game) {
    int total = 0;
    int count = 0;
    for (int i = 0; i < MAX_GUESTS; i++) {
        if (game->guests[i].id >= 0) {
            total += game->guests[i].happiness;
            count++;
        }
    }
    return count > 0 ? total / count : 128;
}
