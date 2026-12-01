#ifndef SUDOKU_TYPES_H
#define SUDOKU_TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define N 9
#define N_H_LINES 9
#define N_V_LINES 9

#define H_STEP 5
#define V_STEP 2

#define BOARD_WIDTH 46
#define BOARD_HEIGHT 19

#define W_WIDTH BOARD_WIDTH
#define W_HEIGHT BOARD_HEIGHT

#define STATUS_WIDTH 15
#define STATUS_HEIGHT 11

#define BOARD_TOP 1
#define BOARD_LEFT 3

#define TIME_TICK_MS 250

#define SAVE_FILE "saved.sav"

#define KEY_ESC 27
#define MAX_LINES 50

typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t i32;
typedef int64_t i64;

typedef struct {
  i32 x;
  i32 y;
} Position;

typedef struct {
  u16 row_mask[9];
  u16 col_mask[9];
  u16 box_mask[9];
} BitMasks;

typedef struct {
  u64 low;  /* cells 0 - 63 */
  u64 high; /* cells 64 - 80 */
} FixedMask;

typedef enum { EASY, MEDIUM, HARD, EXPERT } GameLevel;
typedef enum { MENU, GAME, HELP, EXIT } GameState;
typedef enum { CONTINUE, NEWGAME, HOWTOPLAY, MEXIT } MenuState;

typedef i32 Sudoku[N][N];

typedef struct {
  char **titleAscii;
  i32 length;
} AsciiTitle;

typedef struct {
  Sudoku puzzle;
  Sudoku solution;
  AsciiTitle title;
  GameState state;
  GameLevel gameLevel;
  MenuState menuState;
  FixedMask fixedMask;
  i32 filledCells;
  bool isRunning;
  time_t startTime;
  i32 elapsedSeconds;
  Position cursor;
} GameContext;

#endif
