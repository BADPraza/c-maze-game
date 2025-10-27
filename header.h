#ifndef HEADER_H
#define HEADER_H

// ----- INCLUDES -----

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>

// --------- MACROS AND CONSTANTS --------
#define NUM_FLOORS 3
#define MAZE_WIDTH 10
#define MAZE_LENGTH 25
#define NUM_PLAYERS 3
#define STARTING_MP 100
#define MAX_MP 250
#define BLOCKED_MOVE_COST 2
#define STAIR_CHANGE_ROUNDS 5

// ------------- ENUMERATIONS ---------------
// For directions, making code more readable
typedef enum {
    NORTH,
    EAST,
    SOUTH,
    WEST,
    NONE
} Direction;

// For special cell types
typedef enum {
    REGULAR,
    WALL,
    STAIR_START,
    POLE_CELL,
    FLAG,
    BAWANA_ENTRANCE,
    BAWANA_CELL,
    INVALID_SPACE // For areas outside the playable floors
} CellType;

// For Bawana effects
typedef enum {
    FOOD_POISONING,
    DISORIENTED,
    TRIGGERED,
    HAPPY,
    BONUS_POINTS
} BawanaEffect;

// For stair directionality change
typedef enum {
    UP,
    DOWN
} StairDirection;

// ------------ DATA STRUCTURES ------------------
// Represents a coordinate in the 3D maze
typedef struct {
    int f, w, l;
} Position;

// Represents a single cell in the maze
typedef struct {
    CellType type;
    int consumable_cost;
    int bonus_add;
    int bonus_multiply;
    int stair_pole_index; // Index into stairs or poles array
    BawanaEffect bawana_effect;
} Cell;

// Representing a player
typedef struct {
    char name;
    Position pos;
    Position start_area_pos;
    Position maze_entry_pos;
    Direction current_direction;
    int mp;
    int throw_count_in_maze;
    bool in_maze;
    // Status Effects
    int food_poisoning_turns;
    int disorientation_turns;
    bool is_triggered;
} Player;

// Structures to hold data from the input files
typedef struct {
    Position start;
    Position end;
    StairDirection direction; // For direction change
} Stair;

typedef struct {
    int start_floor;
    int end_floor;
    Position pos;
} Pole;

typedef struct {
    Position start;
    Position end;
} Wall;

// ------ GLOBAL VARIABLE DECLARATIONS -----
extern Cell maze[NUM_FLOORS][MAZE_WIDTH][MAZE_LENGTH];
extern Player players[NUM_PLAYERS];
extern Position flag_pos;
extern int round_count;
extern bool game_over;
extern Wall* walls;
extern int wall_count;
extern Stair* stairs;
extern int stair_count;
extern Pole* poles;
extern int pole_count;

// ------------------ FUNCTION PROTOTYPES------------------
// Initialization and Validation
bool is_pos_on_playable_floor(Position pos);
bool validate_and_load_data();
void initialize_game(unsigned int seed);

// Game Logic
void run_game();
void take_turn(Player* player);
void move_player(Player* player, int steps);
void handle_bawana(Player* player);
void apply_mp_cap(Player* player);

// Helper Functions
const char* direction_to_string(Direction dir);
Position get_next_position(Position current, Direction dir);
int roll_movement_die();
Direction roll_direction_die();
void add_error_log(const char* error_message);
bool is_pos_in_start_area(Position pos);
bool is_pos_in_bawana_area(Position pos);

#endif // HEADER_H