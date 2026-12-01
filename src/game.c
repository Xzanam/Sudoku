#include "game.h"

#include "sudoku.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct {
  Sudoku puzzle;
  Sudoku solution;
  FixedMask fixed;

  i32 cursor_x;
  i32 cursor_y;

  i32 elapsed_seconds;
  i32 game_level;
} SaveData;

static bool isDigit(char c) { return c >= '0' && c <= '9'; }

static bool save_game(GameContext *ctx) {
  FILE *file = fopen(SAVE_FILE, "wb");
  if (!file)
    return false;

  SaveData data;
  memcpy(data.puzzle, ctx->puzzle, sizeof(Sudoku));
  memcpy(data.solution, ctx->solution, sizeof(Sudoku));
  data.fixed = ctx->fixedMask;

  data.cursor_x = ctx->cursor.x;
  data.cursor_y = ctx->cursor.y;
  data.elapsed_seconds = get_elapsed_seconds(ctx);
  data.game_level = (i32)ctx->gameLevel;

  if (fwrite(&data, sizeof(data), 1, file) != 1) {
    fclose(file);
    return false;
  }

  fclose(file);
  return true;
}

static bool load_saved_game(GameContext *ctx) {
  FILE *file = fopen(SAVE_FILE, "rb");
  if (!file)
    return false;

  SaveData data;
  if (fread(&data, sizeof(SaveData), 1, file) != 1) {
    fclose(file);
    return false;
  }

  fclose(file);

  memcpy(ctx->puzzle, data.puzzle, sizeof(Sudoku));
  memcpy(ctx->solution, data.solution, sizeof(Sudoku));
  ctx->fixedMask = data.fixed;

  ctx->cursor.x = data.cursor_x;
  ctx->cursor.y = data.cursor_y;

  ctx->elapsedSeconds = data.elapsed_seconds;
  ctx->startTime = time(NULL);

  if (data.game_level >= EASY && data.game_level <= EXPERT)
    ctx->gameLevel = (GameLevel)data.game_level;

  ctx->filledCells = 0;
  init_filled_count(&ctx->filledCells, ctx->puzzle);

  return true;
}

i32 get_elapsed_seconds(const GameContext *ctx) {
  if (ctx->startTime == 0)
    return ctx->elapsedSeconds;
  return ctx->elapsedSeconds + (i32)(time(NULL) - ctx->startTime);
}

void format_elapsed(i32 seconds, char *buffer, size_t size) {
  if (seconds < 0)
    seconds = 0;
  i32 hours = seconds / 3600;
  i32 minutes = (seconds % 3600) / 60;
  i32 secs = seconds % 60;
  if (hours > 0)
    snprintf(buffer, size, "%02d:%02d:%02d", hours, minutes, secs);
  else
    snprintf(buffer, size, "%02d:%02d", minutes, secs);
}

const char *level_name(GameLevel lvl) {
  switch (lvl) {
  case EASY:
    return "EASY";
  case MEDIUM:
    return "MEDIUM";
  case HARD:
    return "HARD";
  case EXPERT:
    return "EXPERT";
  default:
    return "MEDIUM";
  }
}

void start_new_game(GameContext *ctx) {
  generate_puzzle(ctx->puzzle, ctx->solution,
                  map_level_to_nclues(ctx->gameLevel));

  memset(&ctx->fixedMask, 0, sizeof(FixedMask));
  init_fixed_mask(&ctx->fixedMask, ctx->puzzle);

  ctx->filledCells = 0;
  init_filled_count(&ctx->filledCells, ctx->puzzle);

  ctx->cursor.x = 0;
  ctx->cursor.y = 0;
  while (is_fixed(&ctx->fixedMask, ctx->cursor.x, ctx->cursor.y)) {
    ctx->cursor.x++;
    if (ctx->cursor.x == N) {
      ctx->cursor.x = 0;
      ctx->cursor.y = (ctx->cursor.y + 1) % N;
    }
  }

  ctx->elapsedSeconds = 0;
  ctx->startTime = time(NULL);
}

static void insert_num(GameContext *ctx, char ch) {
  i32 *cell = &ctx->puzzle[ctx->cursor.x][ctx->cursor.y];

  if (*cell == 0 && ch != '0')
    ctx->filledCells++;

  if (*cell != 0 && ch == '0')
    ctx->filledCells--;

  *cell = ch - '0';
}

static void move_right(Position *pos, const FixedMask *mask) {
  i32 start = pos->x;
  do {
    pos->x = (pos->x + 1) % 9;
    if (!is_fixed(mask, pos->x, pos->y))
      return;
  } while (pos->x != start);
}

static void move_left(Position *pos, const FixedMask *mask) {
  i32 start = pos->x;
  do {
    pos->x = (pos->x + 8) % 9;
    if (!is_fixed(mask, pos->x, pos->y))
      return;
  } while (pos->x != start);
}

static void move_up(Position *pos, const FixedMask *mask) {
  i32 start = pos->y;
  do {
    pos->y = (pos->y + 8) % 9;
    if (!is_fixed(mask, pos->x, pos->y))
      return;
  } while (pos->y != start);
}

static void move_down(Position *pos, const FixedMask *mask) {
  i32 start = pos->y;
  do {
    pos->y = (pos->y + 1) % 9;
    if (!is_fixed(mask, pos->x, pos->y))
      return;
  } while (pos->y != start);
}

static void handle_game_input(i32 ch, GameContext *ctx) {
  if (isDigit(ch)) {
    insert_num(ctx, ch);
    if (ctx->filledCells == N * N &&
        check_solution(ctx->puzzle, ctx->solution, &ctx->fixedMask)) {
      char time_buffer[16];
      char message[64];
      format_elapsed(get_elapsed_seconds(ctx), time_buffer, sizeof(time_buffer));
      snprintf(message, sizeof(message), "Solved in %s. Well done!",
               time_buffer);
      show_popup("Congratulations!", message);
      remove(SAVE_FILE);
      ctx->state = MENU;
    }
    return;
  }

  switch (ch) {
  case 'q':
    if (save_game(ctx))
      ctx->state = MENU;
    break;
  case KEY_RIGHT:
  case 'l':
  case 'L':
    move_right(&ctx->cursor, &ctx->fixedMask);
    break;
  case KEY_LEFT:
  case 'h':
  case 'H':
    move_left(&ctx->cursor, &ctx->fixedMask);
    break;
  case KEY_UP:
  case 'k':
  case 'K':
    move_up(&ctx->cursor, &ctx->fixedMask);
    break;
  case KEY_DOWN:
  case 'j':
  case 'J':
    move_down(&ctx->cursor, &ctx->fixedMask);
    break;
  case KEY_BACKSPACE:
    insert_num(ctx, '0');
    break;
  default:
    break;
  }
}

static void handle_menu_input(i32 ch, GameContext *ctx) {
  switch (ch) {
  case 'q':
  case 'Q':
    ctx->state = EXIT;
    break;
  case 'j':
  case 'J':
  case KEY_DOWN:
    if (ctx->menuState < MEXIT)
      ctx->menuState++;
    else
      ctx->menuState = CONTINUE;
    break;
  case 'k':
  case 'K':
  case KEY_UP:
    if (ctx->menuState > CONTINUE)
      ctx->menuState--;
    else
      ctx->menuState = MEXIT;
    break;

  case '\n':
    switch (ctx->menuState) {
    case CONTINUE:
      if (load_saved_game(ctx)) {
        ctx->state = GAME;
      } else {
        show_popup("No Saved Game", "No saved game was found.");
        i32 level = show_difficulty_dialog(ctx->gameLevel);
        if (level >= 0) {
          ctx->gameLevel = (GameLevel)level;
          start_new_game(ctx);
          ctx->state = GAME;
        }
      }
      break;

    case NEWGAME: {
      i32 level = show_difficulty_dialog(ctx->gameLevel);
      if (level >= 0) {
        ctx->gameLevel = (GameLevel)level;
        start_new_game(ctx);
        ctx->state = GAME;
      }
      break;
    }
    case HOWTOPLAY:
      ctx->state = HELP;
      break;
    case MEXIT:
      ctx->state = EXIT;
      break;
    default:
      break;
    }
    break;
  }
}

static void handle_help_input(char ch, GameContext *ctx) {
  switch (ch) {
  case 'q':
  case 'Q':
    ctx->state = MENU;
    break;
  }
}

void handle_input(i32 ch, GameContext *ctx) {
  switch (ctx->state) {
  case MENU:
    handle_menu_input(ch, ctx);
    break;
  case GAME:
    handle_game_input(ch, ctx);
    break;
  case HELP:
    handle_help_input(ch, ctx);
    break;
  case EXIT:
    break;
  }
}
