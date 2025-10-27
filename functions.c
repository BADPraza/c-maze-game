#include "header.h"

// ------- GLOBAL VARIABLES --------
Cell maze[NUM_FLOORS][MAZE_WIDTH][MAZE_LENGTH];
Player players[NUM_PLAYERS];
Position flag_pos;
int round_count = 0;
bool game_over = false;

// Dynamic arrays to store game objects from files
Wall* walls = NULL;
int wall_count = 0;
Stair* stairs = NULL;
int stair_count = 0;
Pole* poles = NULL;
int pole_count = 0;


// ---------- GAME LOGIC IMPLEMENTATION ---------


 // Main function to run the entire game flow.
 
void run_game() {
    if (!validate_and_load_data()) {
        printf("Errors found in board setup. Check errorlog.txt\n");
        return;
    }

    FILE* seed_file = fopen("seed.txt", "r");
    if (!seed_file) {
        printf("Error: seed.txt not found!\n");
        return;
    }
    unsigned int seed;
    fscanf(seed_file, "%u", &seed);
    fclose(seed_file);

    initialize_game(seed);

    printf("--- Maze to Savor! ---\nGame setup complete. Let the game begin!\n\n");

    // --- Display Game Information ---
    printf("--- Game Information ---\n");
    printf("Players: ");
    for (int i = 0; i < NUM_PLAYERS; i++) {
        // Print player name, and a comma if it's not the last player
        printf("%c%s", players[i].name, (i < NUM_PLAYERS - 1) ? ", " : "");
    }
    printf("\n"); // Newline after all names are printed
    printf("Objective: Capture the flag located at [%d, %d, %d]\n", flag_pos.f, flag_pos.w, flag_pos.l);
    printf("------------------------\n\n");

    while (!game_over) {
        round_count++;
        printf("--- Round %d ---\n", round_count);

        for (int i = 0; i < NUM_PLAYERS; ++i) {
            if (game_over) break;
            take_turn(&players[i]);
            printf("\n");
        }
        
        // Change stair directions every 5 rounds
        if (round_count > 0 && round_count % STAIR_CHANGE_ROUNDS == 0) {
            printf("--- A shift in the maze! Stair directions have randomly changed! ---\n\n");
            for (int i = 0; i < stair_count; ++i) {
                stairs[i].direction = (rand() % 2 == 0) ? UP : DOWN;
            }
        }
    }
}

// single player's turn handling.

void take_turn(Player* player) {
    printf("It's Player %c's turn.\n", player->name);  // player Pointer to the current player.

    // Handle Food Poisoning status
    if (player->food_poisoning_turns > 0) {
        printf("Player %c is still food poisoned and misses the turn.\n", player->name);
        player->food_poisoning_turns--;
        if (player->food_poisoning_turns == 0) {
            printf("Player %c is now fit to proceed from the food poisoning episode.\n", player->name);
            player->mp = 0; // As per clarification
            handle_bawana(player);
        }
        return;
    }

    if (!player->in_maze) {
        int roll = roll_movement_die();
        if (roll == 6) {
            player->in_maze = true;
            player->pos = player->maze_entry_pos;
            player->throw_count_in_maze = 1;
            printf("Player %c is at the starting area and rolls 6 on the movement dice and is placed on [%d, %d, %d] of the maze.\n",
                   player->name, player->pos.f, player->pos.w, player->pos.l);
        } else {
            printf("Player %c is at the starting area and rolls %d on the movement dice cannot enter the maze.\n", player->name, roll);
        }
    } else {
        player->throw_count_in_maze++;
        int move_roll = roll_movement_die();
        Direction new_dir = NONE;

        // Roll direction die on every 4th throw
        if (player->throw_count_in_maze > 1 && (player->throw_count_in_maze -1) % 4 == 0) {
            new_dir = roll_direction_die();
            const char* dir_str = direction_to_string(new_dir);
            
            if (new_dir != NONE) {
                player->current_direction = new_dir;
                printf("Player %c rolls %d on the movement dice and %s on the direction dice, changes direction to %s and moves %d cells.\n",
                       player->name, move_roll, dir_str, dir_str, move_roll);
            } else {
                 printf("Player %c rolls %d on the movement dice and Empty on the direction dice, remains in direction %s and moves %d cells.\n",
                       player->name, move_roll, direction_to_string(player->current_direction), move_roll);
            }
        } else {
            printf("Player %c rolls %d on the movement dice and moves %s by %d cells.\n",
                   player->name, move_roll, direction_to_string(player->current_direction), move_roll);
        }

        // Handle Triggered effect (move double)
        if (player->is_triggered) {
             printf("Player %c is triggered and moves twice as fast!\n", player->name);
             move_roll *= 2;
        }

        // Handle Disorientation effect
        if (player->disorientation_turns > 0) {
            player->current_direction = (Direction)(rand() % 4);
            printf("Player %c is disoriented and moves randomly %s.\n", player->name, direction_to_string(player->current_direction));
            player->disorientation_turns--;
            if (player->disorientation_turns == 0) {
                printf("Player %c has recovered from disorientation.\n", player->name);
            }
        }
        
        move_player(player, move_roll);
    }

    // Display post-move message
    printf("Player %c is now at [%d, %d, %d] with %d MP, facing %s.\n",
           player->name, player->pos.f, player->pos.w, player->pos.l, player->mp, direction_to_string(player->current_direction));

    // Check for win condition
    if (player->pos.f == flag_pos.f && player->pos.w == flag_pos.w && player->pos.l == flag_pos.l) {
        printf("\n****************************************\n");
        printf("***** PLAYER %c CAPTURES THE FLAG! *******\n", player->name);
        printf("************** GAME OVER!  *************\n");
        printf("****************************************\n");
        game_over = true;
    }
}


// Movement logic for a player.

void move_player(Player* player, int steps) {
    Position initial_pos = player->pos;
    Position current_pos = player->pos;
    Position path[steps + 1];
    path[0] = current_pos; // *player > The player to move , steps > The number of cells to move.

    // 1. Check if the entire path is valid first
    for (int i = 0; i < steps; ++i) {
        Position next_pos = get_next_position(current_pos, player->current_direction);
        if (!is_pos_on_playable_floor(next_pos) || maze[next_pos.f][next_pos.w][next_pos.l].type == WALL) {
            printf("Player %c rolls and cannot move in the %s direction. Player remains at [%d, %d, %d]\n",
                   player->name, direction_to_string(player->current_direction), initial_pos.f, initial_pos.w, initial_pos.l);
            player->mp -= BLOCKED_MOVE_COST;
            apply_mp_cap(player);
            
            // Check for MP depletion after the penalty
            if (player->mp <= 0) {
                printf("Player %c's movement points are depleted and requires replenishment. Transporting to Bawana.\n", player->name);
                handle_bawana(player);
            }
            return; // End the turn
        }
        current_pos = next_pos;
        path[i+1] = current_pos;
    }
    
    // 2. Execute the move step-by-step
    int total_cost = 0;
    int move_history_count = 0;
    Position move_history[100]; // For infinite loop detection

    for (int i = 0; i < steps; ++i) {
        player->pos = get_next_position(player->pos, player->current_direction);
        
        // Infinite loop detection
        move_history[move_history_count++] = player->pos;
        int visits = 0;
        for(int j = 0; j < move_history_count; ++j) {
            if (move_history[j].f == player->pos.f && move_history[j].w == player->pos.w && move_history[j].l == player->pos.l) {
                visits++;
            }
        }
        if (visits > 5) {
            printf("Infinite loop detected for Player %c! Moving player to starting area.\n", player->name);
            player->pos = player->start_area_pos;
            player->in_maze = false;
            return; // Exit move
        }


        Cell* current_cell = &maze[player->pos.f][player->pos.w][player->pos.l];
        
        // MP cost and bonus
        int cost = current_cell->consumable_cost;
        total_cost += cost;
        player->mp -= cost;
        player->mp += current_cell->bonus_add;
        player->mp *= current_cell->bonus_multiply;
        apply_mp_cap(player);

        if (player->mp <= 0) {
            printf("Player %c's movement points are depleted and requires replenishment. Transporting to Bawana.\n", player->name);
            handle_bawana(player);
            return; // Turn ends
        }

        // Rule 4: Handle mid-move transport
        if (current_cell->type == STAIR_START) {
            Stair s = stairs[current_cell->stair_pole_index];
            Position target;
            bool can_use = false;
            if (s.direction == UP && player->pos.f == s.start.f) {
                target = s.end;
                can_use = true;
            } else if (s.direction == DOWN && player->pos.f == s.end.f) {
                target = s.start;
                can_use = true;
            }

            // going on stairs
            if(can_use) {
                printf("Player %c lands on [%d, %d, %d] which is a stair cell. Player takes the stairs and is now placed at [%d, %d, %d] in floor %d.\n",
                   player->name, player->pos.f, player->pos.w, player->pos.l, target.f, target.w, target.l, target.f);
                player->pos = target;
            }

            // going on pole
        } else if (current_cell->type == POLE_CELL) {
            Pole p = poles[current_cell->stair_pole_index];
            Position target = {p.start_floor, player->pos.w, player->pos.l};
             printf("Player %c lands on [%d, %d, %d] which is a pole cell. Player slides down and now placed at [%d, %d, %d] in floor %d.\n",
                   player->name, player->pos.f, player->pos.w, player->pos.l, target.f, target.w, target.l, target.f);
            player->pos = target;
        }

        // Handle landing on Bawana entrance
        if(maze[player->pos.f][player->pos.w][player->pos.l].type == BAWANA_ENTRANCE){
             printf("Player %c has found the one-way entrance to Bawana!\n", player->name);
             player->current_direction = NORTH; // Set direction to North
        }
    }

    printf("Player %c moved %d cells that cost %d movement points and is left with %d movement points.\n",
           player->name, steps, total_cost, player->mp);


    // 3. Handle landing events after the full move
    for(int i = 0; i < NUM_PLAYERS; ++i) {
        if (player->name == players[i].name) continue;
        if (player->pos.f == players[i].pos.f && player->pos.w == players[i].pos.w && player->pos.l == players[i].pos.l) {
            printf("Player %c lands on Player %c! Player %c is captured and sent back to the starting area.\n",
                player->name, players[i].name, players[i].name);
            players[i].in_maze = false;
            players[i].pos = players[i].start_area_pos;
        }
    }
}

// The logic when a player is sent to Bawana.

void handle_bawana(Player* player) {
    Position bawana_cells[12] = {
        {0, 7, 20}, {0, 8, 20}, {0, 9, 20},
        {0, 7, 21}, {0, 8, 21}, {0, 9, 21},
        {0, 7, 22}, {0, 8, 22}, {0, 9, 22},
        {0, 7, 23}, {0, 8, 23}, {0, 9, 23}
    };
    int rand_idx = rand() % 12;
    player->pos = bawana_cells[rand_idx];

    BawanaEffect effect = maze[player->pos.f][player->pos.w][player->pos.l].bawana_effect;
    
    printf("Player %c is placed on a Bawana cell and an effect takes place.\n", player->name);

    // Reset statuses
    player->is_triggered = false;
    player->disorientation_turns = 0;

    switch (effect) {
        case FOOD_POISONING:
            printf("Player %c eats from Bawana and has a bad case of food poisoning. Will need three rounds to recover.\n", player->name);
            player->food_poisoning_turns = 3;
            break;
        case DISORIENTED:
            printf("Player %c eats from Bawana and is disoriented and is placed at the entrance of Bawana with 50 movement points.\n", player->name);
            player->pos = (Position){0, 9, 19};
            player->mp = 50;
            player->disorientation_turns = 4;
            player->current_direction = NORTH;
            break;
        case TRIGGERED:
            printf("Player %c eats from Bawana and is triggered due to bad quality of food. Player is placed at the entrance of Bawana with 50 movement points.\n", player->name);
            player->pos = (Position){0, 9, 19};
            player->mp = 50;
            player->is_triggered = true;
            player->current_direction = NORTH;
            break;
        case HAPPY:
            printf("Player %c eats from Bawana and is happy. Player is placed at the entrance of Bawana with 200 movement points.\n", player->name);
            player->pos = (Position){0, 9, 19};
            player->mp = 200;
            player->current_direction = NORTH;
            break;
        case BONUS_POINTS: {
            int points = (rand() % 91) + 10; // 10 to 100
            printf("Player %c eats from Bawana and earns %d movement points.\n", player->name, points);
            player->mp += points;
            player->pos = (Position){0, 9, 19};
            player->current_direction = NORTH;
            break;
        }
    }
    apply_mp_cap(player);
}


// --------------- INITIALIZATION AND VALIDATION ----------------------

// Checks if a position is within the defined playable floor areas.
// pos The position to check.
// return True if playable, false otherwise.

bool is_pos_on_playable_floor(Position pos) {
    if (pos.f < 0 || pos.f >= NUM_FLOORS || pos.w < 0 || pos.w >= MAZE_WIDTH || pos.l < 0 || pos.l >= MAZE_LENGTH) {
        return false;
    }

    switch (pos.f) {
        case 0: // Floor 1 has no void areas
            return true;
        case 1: // Floor 2 has two rectangles and a bridge
            if ((pos.l >= 0 && pos.l <= 7) || (pos.l >= 17 && pos.l <= 24)) {
                return true; // The two 10x8 areas
            }
            if ((pos.w >= 6 && pos.w <= 9) && (pos.l >= 8 && pos.l <= 16)) {
                 return true; // The 4x9 bridge at bottom
            }
            return false;
        case 2: // Floor 3 is a single rectangle
            return (pos.l >= 8 && pos.l <= 16);
        default:
            return false;
    }
}


// Reads all input files, validates them, and logs if there are errors.
// returns True if all data is valid, false if errors are found.

bool validate_and_load_data() {
    FILE *file;
    char line[100];
    bool has_errors = false;

    // Clear previous error log
    FILE *log_file = fopen("errorlog.txt", "w");
    if(log_file) fclose(log_file);

    // 1. Read Flag
    if ((file = fopen("flag.txt", "r"))) {
        fscanf(file, "[%d, %d, %d]", &flag_pos.f, &flag_pos.w, &flag_pos.l);
        fclose(file);
        if (!is_pos_on_playable_floor(flag_pos)) {
            add_error_log("Flag is located in an invalid/empty space.");
            has_errors = true;
        }
    } else {
        add_error_log("flag.txt not found.");
        return false;
    }

    // 2. Read Walls and check for correct format
    if ((file = fopen("walls.txt", "r"))) {
        while (fgets(line, sizeof(line), file)) {
            // Ignore empty or very short lines
            if (strlen(line) < 5) continue;

            // Count commas to validate the number of values
            int comma_count = 0;
            for (int i = 0; line[i] != '\0'; i++) {
                if (line[i] == ',') {
                    comma_count++;
                }
            }
            
            Wall w;
            // A valid wall must have 5 values
            if (comma_count == 4 && sscanf(line, "[%d, %d, %d, %d, %d]", &w.start.f, &w.start.w, &w.start.l, &w.end.w, &w.end.l) == 5) {
                w.end.f = w.start.f; // Wall is on one floor
                walls = realloc(walls, (wall_count + 1) * sizeof(Wall));
                walls[wall_count++] = w;
            } else {
                // Log an error for if incorrect format wall
                char error_msg[200];
                line[strcspn(line, "\n")] = 0; // Removeing newline for clean logging
                sprintf(error_msg, "Wall entry '%s' has an invalid format. Walls must have exactly 5 values.", line);
                add_error_log(error_msg);
                has_errors = true;
            }
        }
        fclose(file);
    } else { add_error_log("walls.txt not found."); return false;}

    // 3. Read Stairs and check for correct format
    if ((file = fopen("stairs.txt", "r"))) {
         while (fgets(line, sizeof(line), file)) {
            if (strlen(line) < 5) continue;

            int comma_count = 0;
            for (int i = 0; line[i] != '\0'; i++) {
                if (line[i] == ',') comma_count++;
            }

            Stair s;
            if (comma_count == 5 && sscanf(line, "[%d, %d, %d, %d, %d, %d]", &s.start.f, &s.start.w, &s.start.l, &s.end.f, &s.end.w, &s.end.l) == 6) {
                s.direction = UP; // Default direction
                stairs = realloc(stairs, (stair_count + 1) * sizeof(Stair));
                stairs[stair_count++] = s;
            } else {
                char error_msg[200];
                line[strcspn(line, "\n")] = 0;
                sprintf(error_msg, "Stair entry '%s' has an invalid format. Stairs must have exactly 6 values.", line);
                add_error_log(error_msg);
                has_errors = true;
            }
        }
        fclose(file);
    } else { add_error_log("stairs.txt not found."); return false; }
    
    // 4. Read Poles and check for correct format
    if ((file = fopen("poles.txt", "r"))) {
        while (fgets(line, sizeof(line), file)) {
            if (strlen(line) < 5) continue;
            
            int comma_count = 0;
            for (int i = 0; line[i] != '\0'; i++) {
                if (line[i] == ',') comma_count++;
            }

            Pole p;
            if (comma_count == 3 && sscanf(line, "[%d, %d, %d, %d]", &p.start_floor, &p.end_floor, &p.pos.w, &p.pos.l) == 4) {
                p.pos.f = p.start_floor; // pos.f is just for context
                poles = realloc(poles, (pole_count + 1) * sizeof(Pole));
                poles[pole_count++] = p;
            } else {
                char error_msg[200];
                line[strcspn(line, "\n")] = 0;
                sprintf(error_msg, "Pole entry '%s' has an invalid format. Poles must have exactly 4 values.", line);
                add_error_log(error_msg);
                has_errors = true;
            }
        }
        fclose(file);
    } else { add_error_log("poles.txt not found."); return false; }

    // ------------ VALIDATION LOGIC ------------
    
    // Validate Walls
    for (int i = 0; i < wall_count; ++i) {
        Wall w = walls[i];
        if (w.start.w != w.end.w && w.start.l != w.end.l) {
            sprintf(line, "Wall %d [%d, %d, %d -> %d, %d] is diagonal.", i, w.start.f, w.start.w, w.start.l, w.end.w, w.end.l);
            add_error_log(line); has_errors = true;
        }
        // Check all cells of the wall
        for (int f=w.start.f; f<=w.end.f; ++f) {
            for (int width = fmin(w.start.w, w.end.w); width <= fmax(w.start.w, w.end.w); ++width) {
                for (int len = fmin(w.start.l, w.end.l); len <= fmax(w.start.l, w.end.l); ++len) {
                    Position p = {f, width, len};
                    if (!is_pos_on_playable_floor(p)) {
                        sprintf(line, "Wall %d contains an invalid cell [%d,%d,%d].", i, f,width,len);
                        add_error_log(line); has_errors = true;
                    }
                    if (is_pos_in_start_area(p) || is_pos_in_bawana_area(p)) {
                         sprintf(line, "Wall %d is in a restricted area at [%d,%d,%d].", i, f,width,len);
                        add_error_log(line); has_errors = true;
                    }
                    if (p.f == flag_pos.f && p.w == flag_pos.w && p.l == flag_pos.l) {
                        sprintf(line, "Wall %d crosses the flag at [%d,%d,%d].", i, f,width,len);
                        add_error_log(line); has_errors = true;
                    }
                }
            }
        }
    }
    
    // Validate Stairs
    for (int i = 0; i < stair_count; ++i) {
        Stair s = stairs[i];
        if (s.start.f >= s.end.f) {
            sprintf(line, "Stair %d is not from a lower to upper floor.", i);
            add_error_log(line); has_errors = true;
        }
        if (!is_pos_on_playable_floor(s.start) || !is_pos_on_playable_floor(s.end)) {
            sprintf(line, "Stair %d has an endpoint in an invalid area.", i);
            add_error_log(line); has_errors = true;
        }
    }

    // Validate Poles
    for (int i = 0; i < pole_count; ++i) {
        Pole p = poles[i];
        
        // Check if the start floor is lower than the end floor
        if (p.start_floor >= p.end_floor) {
            sprintf(line, "Pole %d [%d, %d, %d, %d] is not defined from a lower to upper floor.", i, p.start_floor, p.end_floor, p.pos.w, p.pos.l);
            add_error_log(line); 
            has_errors = true;
        }

        // Check if passes through invalid space
        for (int f = p.end_floor; f <= p.start_floor; ++f) {
            if (!is_pos_on_playable_floor((Position){f, p.pos.w, p.pos.l})) {
                sprintf(line, "Pole %d passes through invalid space at floor %d.", i, f);
                add_error_log(line); 
                has_errors = true;
            }
        }
    }

    // --- FINAL VALIDATION: Check if Flag's Floor is Reachable ---
    if (!has_errors) { // Only run this check if the file data is valid so far
        bool reachable_floors[NUM_FLOORS] = {false};
        reachable_floors[0] = true; // Players always start on Floor 0

        bool new_floor_found;
        // Loop until a full pass over all stairs/poles finds no new connections.
        // This handles complex paths like Floor 0 -> Floor 2 -> Floor 1.
        do {
            new_floor_found = false;

            // Check stairs (connections are bidirectional for pathfinding)
            for (int i = 0; i < stair_count; i++) {
                if (reachable_floors[stairs[i].start.f] && !reachable_floors[stairs[i].end.f]) {
                    reachable_floors[stairs[i].end.f] = true;
                    new_floor_found = true;
                }
                if (reachable_floors[stairs[i].end.f] && !reachable_floors[stairs[i].start.f]) {
                    reachable_floors[stairs[i].start.f] = true;
                    new_floor_found = true;
                }
            }

            // Check poles (can travel down from any reachable floor the pole passes through)
            for (int i = 0; i < pole_count; i++) {
                bool is_pole_accessible = false;
                // A pole is accessible if it passes through any floor we can already reach.
                for (int f = poles[i].end_floor; f <= poles[i].start_floor; f++) {
                    if (reachable_floors[f]) {
                        is_pole_accessible = true;
                        break;
                    }
                }

                // If the pole is accessible and its destination isn't yet marked, we can now reach it.
                if (is_pole_accessible && !reachable_floors[poles[i].end_floor]) {
                    reachable_floors[poles[i].end_floor] = true;
                    new_floor_found = true;
                }
            }
        } while (new_floor_found);

        // Finally, check if the flag's floor is in our set of reachable floors.
        if (!reachable_floors[flag_pos.f]) {
            char error_msg[200];
            sprintf(error_msg, "Validation Error: The flag is on Floor %d, which is unreachable from the starting position.", flag_pos.f);
            add_error_log(error_msg);
            has_errors = true;
        }
    }

    return !has_errors;
}


// Sets up the initial state of the game board and players.
// Put the seed for the random number generator.

void initialize_game(unsigned int seed) {
    srand(seed);

    // 1. Initialize maze with floor layouts
    for (int f = 0; f < NUM_FLOORS; ++f) {
        for (int w = 0; w < MAZE_WIDTH; ++w) {
            for (int l = 0; l < MAZE_LENGTH; ++l) {
                Position p = {f, w, l};
                if (is_pos_on_playable_floor(p)) {
                    maze[f][w][l].type = REGULAR;
                } else {
                    maze[f][w][l].type = INVALID_SPACE;
                }
                maze[f][w][l].consumable_cost = 0;
                maze[f][w][l].bonus_add = 0;
                maze[f][w][l].bonus_multiply = 1;
                maze[f][w][l].stair_pole_index = -1;
            }
        }
    }
    
    // 2. Place walls
    for (int i = 0; i < wall_count; ++i) {
        Wall w = walls[i];
        for (int width = fmin(w.start.w, w.end.w); width <= fmax(w.start.w, w.end.w); ++width) {
            for (int len = fmin(w.start.l, w.end.l); len <= fmax(w.start.l, w.end.l); ++len) {
                maze[w.start.f][width][len].type = WALL;
            }
        }
    }
    // Bawana walls
    for(int l=20; l<=24; ++l) maze[0][6][l].type = WALL;
    for(int w=7; w<=9; ++w) maze[0][w][20].type = WALL;


    // 3. Place stairs and poles
    for (int i = 0; i < stair_count; ++i) {
        Stair s = stairs[i];
        maze[s.start.f][s.start.w][s.start.l].type = STAIR_START;
        maze[s.start.f][s.start.w][s.start.l].stair_pole_index = i;
        maze[s.end.f][s.end.w][s.end.l].type = STAIR_START;
        maze[s.end.f][s.end.w][s.end.l].stair_pole_index = i;
    }
    for (int i = 0; i < pole_count; ++i) {
        Pole p = poles[i];
        for (int f = p.end_floor; f <= p.start_floor; ++f) {
             maze[f][p.pos.w][p.pos.l].type = POLE_CELL;
             maze[f][p.pos.w][p.pos.l].stair_pole_index = i;
        }
    }
    
    // 4. Place flag
    maze[flag_pos.f][flag_pos.w][flag_pos.l].type = FLAG;
    
    // 5. Setup Bawana
    maze[0][9][19].type = BAWANA_ENTRANCE;
    BawanaEffect effects[12] = {
        FOOD_POISONING, FOOD_POISONING,
        DISORIENTED, DISORIENTED,
        TRIGGERED, TRIGGERED,
        HAPPY, HAPPY,
        BONUS_POINTS, BONUS_POINTS, BONUS_POINTS, BONUS_POINTS
    };
    // Shuffle effects
    for(int i=0; i<12; ++i) {
        int j = rand() % 12;
        BawanaEffect temp = effects[i];
        effects[i] = effects[j];
        effects[j] = temp;
    }
    int effect_idx = 0;
    for(int w=7; w<=9; ++w) {
        for(int l=21; l<=24; ++l) { // Bawana cells are inside the walls
            maze[0][w][l].type = BAWANA_CELL;
            maze[0][w][l].bawana_effect = effects[effect_idx++];
        }
    }


    // 6. Distribute consumables and bonuses
    int total_cells = 0;
    Position valid_cells[NUM_FLOORS * MAZE_WIDTH * MAZE_LENGTH];
    for (int f = 0; f < NUM_FLOORS; ++f) {
        for (int w = 0; w < MAZE_WIDTH; ++w) {
            for (int l = 0; l < MAZE_LENGTH; ++l) {
                if (maze[f][w][l].type == REGULAR) {
                    valid_cells[total_cells++] = (Position){f, w, l};
                }
            }
        }
    }
    // Shuffle cells to randomize distribution
    for(int i=0; i < total_cells; ++i) {
        int j = rand() % total_cells;
        Position temp = valid_cells[i];
        valid_cells[i] = valid_cells[j];
        valid_cells[j] = temp;
    }

    int idx = 0;
    // 35% consumable 1-4
    for(int i=0; i < total_cells * 0.35; ++i) {
        Position p = valid_cells[idx++];
        maze[p.f][p.w][p.l].consumable_cost = (rand() % 4) + 1;
    }
    // 25% bonus 1-2
    for(int i=0; i < total_cells * 0.25; ++i) {
        Position p = valid_cells[idx++];
        maze[p.f][p.w][p.l].bonus_add = (rand() % 2) + 1;
    }
    // 10% bonus 3-5
    for(int i=0; i < total_cells * 0.10; ++i) {
        Position p = valid_cells[idx++];
        maze[p.f][p.w][p.l].bonus_add = (rand() % 3) + 3;
    }
    // 5% bonus multiply
    for(int i=0; i < total_cells * 0.05; ++i) {
        Position p = valid_cells[idx++];
        maze[p.f][p.w][p.l].bonus_multiply = (rand() % 2) + 2;
    }


    // 7. Initialize players
    players[0] = (Player){'A', {0, 6, 12}, {0, 6, 12}, {0, 5, 12}, NORTH, STARTING_MP, 0, false, 0, 0, false};
    players[1] = (Player){'B', {0, 9, 8}, {0, 9, 8}, {0, 9, 7}, WEST, STARTING_MP, 0, false, 0, 0, false};
    players[2] = (Player){'C', {0, 9, 16}, {0, 9, 16}, {0, 9, 17}, EAST, STARTING_MP, 0, false, 0, 0, false};
}


// ----------- HELPER FUNCTIONS ------------

// Returns the string representation of a direction.

const char* direction_to_string(Direction dir) {
    switch (dir) {
        case NORTH: return "North";
        case EAST:  return "East";
        case SOUTH: return "South";
        case WEST:  return "West";
        default:    return "None";
    }
}

// Rolls a standard 6-sided die.

int roll_movement_die() {
    return (rand() % 6) + 1;
}

// Rolls the direction die.

Direction roll_direction_die() {
    int roll = (rand() % 6);
    switch (roll) {
        case 0: return NONE;  // Empty
        case 1: return NORTH;
        case 2: return EAST;
        case 3: return SOUTH;
        case 4: return WEST;
        case 5: return NONE;  // Empty
        default: return NONE;
    }
}

// Calculates the next position based on current pos and direction.

Position get_next_position(Position current, Direction dir) {
    Position next = current;
    switch (dir) {
        case NORTH: next.w--; break;
        case SOUTH: next.w++; break;
        case EAST:  next.l++; break;
        case WEST:  next.l--; break;
        case NONE: break;
    }
    return next;
}


// Appends a message to the error log file.

void add_error_log(const char* error_message) {
    FILE* log_file = fopen("errorlog.txt", "a");
    if (log_file) {
        fprintf(log_file, "ERROR: %s\n", error_message);
        fclose(log_file);
    }
}

// Checks if a position is within the starting area.
bool is_pos_in_start_area(Position pos) {
    if (pos.f != 0) return false;
    return (pos.w >= 6 && pos.w <= 9) && (pos.l >= 8 && pos.l <= 16);
}

// Checks if a position is within the Bawana area.
bool is_pos_in_bawana_area(Position pos) {
    if (pos.f != 0) return false;
    // Includes the walls surrounding it
    return (pos.w >= 6 && pos.w <= 9) && (pos.l >= 20 && pos.l <= 24);
}

// Put the 250 MP cap on a player.
void apply_mp_cap(Player* player) {
    if (player->mp > MAX_MP) {
        player->mp = MAX_MP;
    }
}