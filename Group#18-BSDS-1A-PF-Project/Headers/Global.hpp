#pragma once

// ================== LEVEL DIMENSIONS ==================
// Level 1: Standard (10x20)
constexpr unsigned char COLUMNS_L1 = 10;
constexpr unsigned char ROWS_L1 = 20;

// Level 2: Wider (12x24)
constexpr unsigned char COLUMNS_L2 = 12;
constexpr unsigned char ROWS_L2 = 24;

// Level 3: Large (16x30)
constexpr unsigned char COLUMNS_L3 = 16;
constexpr unsigned char ROWS_L3 = 30;

// ================== ACTIVE LEVEL ==================
// Currently set to Level 1. 
// Change this to COLUMNS_L2 or COLUMNS_L3 to switch grid size.
constexpr unsigned char COLUMNS = COLUMNS_L1;
constexpr unsigned char ROWS = ROWS_L1;

//The size of the cell
constexpr unsigned char CELL_SIZE = 8;
//The duration of the line clearing effect
constexpr unsigned char CLEAR_EFFECT_DURATION = 8;
//Lines needed to increase the game speed
constexpr unsigned char LINES_TO_INCREASE_SPEED = 2;
//The movement speed
constexpr unsigned char MOVE_SPEED = 4;
//Screen resize
constexpr unsigned char SCREEN_RESIZE = 4;
//Soft drop speed
constexpr unsigned char SOFT_DROP_SPEED = 4;
//Fall speed at the start of the game. Lower the value, faster the falling
constexpr unsigned char START_FALL_SPEED = 32;

//The duration of every frame
constexpr unsigned short FRAME_DURATION = 16667;

//I just realized I could use the Vector2 in the SFML! I'M SO STUPID!
struct Position
{
    char x;
    char y;
};
