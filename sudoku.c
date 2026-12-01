#define _XOPEN_SOURCE_EXTENDED 1
#include <locale.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define BOARD_WIDTH 46
#define BOARD_HEIGHT 19

#define W_WIDTH BOARD_WIDTH
#define W_HEIGHT BOARD_HEIGHT

#define STATUS_WIDTH 15
#define STATUS_HEIGHT 11

#define TIME_TICK_MS 250

#define SAVE_FILE "saved.sav"

#define N 9
#define N_H_LINES 9
#define N_V_LINES 9

#define H_STEP 5
#define V_STEP 2

#define BOARD_TOP 1
#define BOARD_LEFT 3

#define KEY_ESC 27
#define MAX_LINES 50

typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t i32;
typedef int64_t i64;

cchar_t DOTTED_H;
cchar_t DOTTED_V;
typedef struct {
  i32 x;
  i32 y;
} Position;

typedef struct {
  u16 row_mask[9];
  u16 col_mask[9];
  u16 box_mask[9];
} BitMasks;

// For tracking fixed cells
typedef struct {
  u64 low;  // cells 0 - 63
  u64 high; // cells 64 - 80
} FixedMask;

typedef enum { EASY, MEDIUM, HARD, EXPERT } GameLevel;
typedef enum { MENU, GAME, HELP, EXIT } GameState;
typedef enum { CONTINUE, NEWGAME, HOWTOPLAY, MEXIT } MenuState;

typedef i32 Sudoku[N][N];

typedef struct {
  WINDOW *window;
  GameState state; // UI Based on which game state is active;
  bool isVisible;
} UIWindow;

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

} GameContext;

typedef struct {
  Sudoku puzzle;
  Sudoku solution;
  FixedMask fixed;

  i32 cursor_x;
  i32 cursor_y;

  i32 elapsed_seconds;
  i32 game_level;
} SaveData;

Position gPos = {0, 0}; // Tracks the relative coordinates i.e index
BitMasks gMask = {0};
WINDOW *gStatusWindow = NULL; // Side panel shown while playing

// utils
bool isDigit(char c) { return c >= 48 && c <= 57; }

// to operate on FixedMask
void set_mask(FixedMask *mask, i32 row, i32 col);
bool is_fixed(const FixedMask *mask, i32 row, i32 col);
void init_fixed_mask(FixedMask *mask, Sudoku puzzle);
void init_filled_count(i32 *filledCells, Sudoku puzzle);

// void draw(WINDOW *window, GameState state, GameContext *ctx);
void draw_grid(WINDOW *window, Sudoku grid, const FixedMask *mask);
void draw_horizontal_lines(WINDOW *window);
void draw_vertical_lines(WINDOW *window);

void print_grid(WINDOW *window, Sudoku sudokuGrid, const FixedMask *mask);
;
void draw_menu(UIWindow *window, GameContext *ctx);
void draw_game(UIWindow *window, GameContext *ctx);
void draw_status(WINDOW *window, GameContext *ctx);
void draw_help(UIWindow *window, GameContext *ctx);

// inpute handlers
void handle_menu_input(i32 ch, GameContext *ctx);
void handle_game_input(i32 ch, GameContext *ctx);
void handle_help_input(char ch, GameContext *ctx);

// Game Input Hanlding
void move_right(Position *currPos, const FixedMask *mask);
void move_left(Position *currPos, const FixedMask *mask);
void move_up(Position *currPos, const FixedMask *mask);
void move_down(Position *currPos, const FixedMask *mask);

// For Sudoku Generation and Digging
void fisher_yates_shuffle(i32 *arr, i32 n);
i32 is_safe(i32 grid[N][N], i32 row, i32 col, i32 num, BitMasks *masks);
void set_bit(BitMasks *masks, i32 row, i32 col, i32 num);
void clear_bit(BitMasks *masks, i32 row, i32 col, i32 num);
i32 get_box_idx(i32 row, i32 col);
i32 get_cell_idx(i32 row, i32 cold);
i32 generate_sudoku(Sudoku grid, i32 row, i32 col);
void count_solutions(Sudoku grid, i32 row, i32 col, i32 *count, BitMasks mask);
void remove_cells(Sudoku grid, i32 n_cells_to_remove);

// Game Logic and helpers
i32 map_level_to_nclues(GameLevel lvl);
const char *level_name(GameLevel lvl);

bool check_solution(Sudoku puzzle, Sudoku solution, const FixedMask *mask);

void set_game_state(GameState state, GameContext *ctx) { ctx->state = state; }
void insert_num(GameContext *ctx, char ch);

void start_new_game(GameContext *ctx);
i32 get_elapsed_seconds(const GameContext *ctx);
void format_elapsed(i32 seconds, char *buffer, size_t size);
void show_popup(const char *heading, const char *message);
i32 show_difficulty_dialog(GameLevel current);

bool init_menu_window(UIWindow *win);
bool init_game_window(UIWindow *win);
bool init_help_window(UIWindow *win);
bool init_exit_window(UIWindow *win);

void draw_title(WINDOW *window, GameContext *ctx) {
  AsciiTitle *title = &ctx->title;
  i32 y = 2;
  for (i32 i = 0; i < title->length; ++i) {
    mvwprintw(window, y++, (COLS - strlen(title->titleAscii[0])) / 2, "%s",
              title->titleAscii[i]);
  }
}

void draw(UIWindow *window, GameContext *ctx) {
  switch (ctx->state) {
  case MENU:
    curs_set(0);
    draw_title(stdscr, ctx);
    draw_menu(window, ctx);
    wnoutrefresh(stdscr);
    break;
  case GAME:
    curs_set(1);
    werase(stdscr);
    wnoutrefresh(stdscr);
    draw_game(window, ctx);
    break;
  case HELP:
    curs_set(0);
    draw_title(stdscr, ctx);
    draw_help(window, ctx);
    wnoutrefresh(stdscr);
    break;
  case EXIT:
    break;
  }
}

void handle_input(i32 ch, GameContext *ctx);

UIWindow *get_curr_active_window(GameContext *ctx, UIWindow *menuW,
                                 UIWindow *gameW, UIWindow *helpW,
                                 UIWindow *exitW);

char **read_title(const char *filename, i32 *numLines) {
  FILE *fp = fopen(filename, "r");
  if (!fp) {
    fprintf(stderr, "Error: Couldn't read file %s", filename);
    return NULL;
  }

  char **lines = malloc(MAX_LINES * sizeof(*lines));
  if (!lines) {
    fclose(fp);
    return NULL;
  }

  char buffer[512];
  i32 count = 0;

  while (count < MAX_LINES && fgets(buffer, sizeof(buffer), fp)) {
    buffer[strcspn(buffer, "\n")] = '\0';
    lines[count] = malloc(strlen(buffer) + 1);
    strcpy(lines[count], buffer);
    count++;
  }

  fclose(fp);
  *numLines = count;
  return lines;
}

void set_gPos(Sudoku fixed);

void delUIWindow(UIWindow *uiWindow) { delwin(uiWindow->window); }

bool save_game(GameContext *ctx) {
  FILE *file = fopen(SAVE_FILE, "wb");

  if (!file) {
    return false;
  }
  SaveData data;

  memcpy(data.puzzle, ctx->puzzle, sizeof(Sudoku));
  memcpy(data.solution, ctx->solution, sizeof(Sudoku));
  data.fixed = ctx->fixedMask;

  data.cursor_x = gPos.x;
  data.cursor_y = gPos.y;
  data.elapsed_seconds = get_elapsed_seconds(ctx);
  data.game_level = (i32)ctx->gameLevel;

  if (fwrite(&data, sizeof(data), 1, file) != 1) {
    fclose(file);
    return false;
  }

  fclose(file);
  return true;
}

bool load_saved_game(GameContext *ctx) {
  FILE *file = fopen(SAVE_FILE, "rb");
  if (!file) {
    return false;
  }
  SaveData data;

  if (fread(&data, sizeof(SaveData), 1, file) != 1) {
    fclose(file);
    return false;
  }

  fclose(file);

  memcpy(ctx->puzzle, data.puzzle, sizeof(Sudoku));
  memcpy(ctx->solution, data.solution, sizeof(Sudoku));
  ctx->fixedMask = data.fixed;

  gPos.x = data.cursor_x;
  gPos.y = data.cursor_y;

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
  memset(&gMask, 0, sizeof(gMask));

  Sudoku solution;
  generate_sudoku(solution, 0, 0);
  memcpy(ctx->solution, solution, sizeof(Sudoku));
  memcpy(ctx->puzzle, solution, sizeof(Sudoku));
  remove_cells(ctx->puzzle, map_level_to_nclues(ctx->gameLevel));

  memset(&ctx->fixedMask, 0, sizeof(FixedMask));
  init_fixed_mask(&ctx->fixedMask, ctx->puzzle);

  ctx->filledCells = 0;
  init_filled_count(&ctx->filledCells, ctx->puzzle);

  gPos.x = 0;
  gPos.y = 0;
  while (is_fixed(&ctx->fixedMask, gPos.x, gPos.y)) {
    gPos.x++;
    if (gPos.x == N) {
      gPos.x = 0;
      gPos.y = (gPos.y + 1) % N;
    }
  }

  ctx->elapsedSeconds = 0;
  ctx->startTime = time(NULL);
}

void show_popup(const char *heading, const char *message) {
  i32 width = 54;
  i32 height = 7;
  if (width > COLS - 2)
    width = COLS - 2;
  if (height > LINES - 2)
    height = LINES - 2;

  i32 y = (LINES - height) / 2;
  i32 x = (COLS - width) / 2;

  WINDOW *popup = newwin(height, width, y, x);
  if (popup == NULL)
    return;

  keypad(popup, TRUE);
  box(popup, 0, 0);

  wattron(popup, A_BOLD | COLOR_PAIR(3));
  mvwprintw(popup, 1, (width - (i32)strlen(heading)) / 2, "%s", heading);
  wattroff(popup, A_BOLD | COLOR_PAIR(3));

  mvwprintw(popup, 3, (width - (i32)strlen(message)) / 2, "%s", message);
  mvwprintw(popup, height - 2, (width - 20) / 2, "Press any key...");

  wrefresh(popup);
  wgetch(popup);

  werase(popup);
  wrefresh(popup);
  delwin(popup);
}

i32 show_difficulty_dialog(GameLevel current) {
  const char *options[] = {"Easy", "Medium", "Hard", "Expert"};
  i32 count = (i32)(sizeof(options) / sizeof(options[0]));
  i32 selected = (i32)current;
  if (selected < 0 || selected >= count)
    selected = 0;

  i32 width = 34;
  i32 height = 9;
  if (width > COLS - 2)
    width = COLS - 2;
  if (height > LINES - 2)
    height = LINES - 2;

  i32 y = (LINES - height) / 2;
  i32 x = (COLS - width) / 2;

  WINDOW *popup = newwin(height, width, y, x);
  if (popup == NULL)
    return -1;

  keypad(popup, TRUE);

  const char *heading = "Select Difficulty";
  const char *hint = "Enter: select   q: cancel";
  i32 choice = -1;

  while (choice == -1) {
    werase(popup);
    box(popup, 0, 0);

    wattron(popup, A_BOLD | COLOR_PAIR(3));
    mvwprintw(popup, 1, (width - (i32)strlen(heading)) / 2, "%s", heading);
    wattroff(popup, A_BOLD | COLOR_PAIR(3));

    for (i32 i = 0; i < count; i++) {
      i32 oy = 2 + i;
      i32 ox = (width - (i32)strlen(options[i])) / 2;
      if (i == selected) {
        wattron(popup, A_REVERSE | A_BOLD);
        mvwprintw(popup, oy, ox - 2, "  %s  ", options[i]);
        wattroff(popup, A_REVERSE | A_BOLD);
      } else {
        mvwprintw(popup, oy, ox, "%s", options[i]);
      }
    }

    mvwprintw(popup, height - 2, (width - (i32)strlen(hint)) / 2, "%s", hint);
    wrefresh(popup);

    i32 ch = wgetch(popup);
    switch (ch) {
    case 'j':
    case 'J':
    case KEY_DOWN:
      selected = (selected + 1) % count;
      break;
    case 'k':
    case 'K':
    case KEY_UP:
      selected = (selected + count - 1) % count;
      break;
    case '\n':
    case KEY_ENTER:
      choice = selected;
      break;
    case 'q':
    case 'Q':
    case KEY_ESC:
      choice = -2;
      break;
    default:
      break;
    }
  }

  werase(popup);
  wrefresh(popup);
  delwin(popup);

  return choice == -2 ? -1 : choice;
}

i32 main() {
  setlocale(LC_ALL, "");
  initscr();
  noecho();
  cbreak();
  curs_set(1);
  refresh();

  start_color();
  use_default_colors();          // Optional: preserve terminal background
  init_pair(1, COLOR_WHITE, -1); // Normal cells
  init_pair(2, COLOR_RED, -1);   // Wrong Cells
  init_pair(3, COLOR_CYAN, -1);  // Fixed Cells

  // Seeding the random generator
  srand(time(NULL));

  setcchar(&DOTTED_H, L"-", 0, 0, NULL);
  setcchar(&DOTTED_V, L"|", 0, 0, NULL);

  UIWindow menuWindow, gameWindow, helpWindow, exitWindow;
  if (!init_menu_window(&menuWindow) || !init_game_window(&gameWindow) ||
      !init_help_window(&helpWindow) || !init_exit_window(&exitWindow)) {
    endwin();
    return -1;
  }

  gStatusWindow = newwin(STATUS_HEIGHT, STATUS_WIDTH, 0, 0);
  if (gStatusWindow == NULL) {
    endwin();
    return -1;
  }
  leaveok(gStatusWindow, TRUE);

  i32 num_lines = 0;
  char *fallbackTitle[] = {"     SUDOKU     "};

  char **titleAscii = read_title("title1.txt", &num_lines);
  if (!titleAscii) {
    titleAscii = fallbackTitle;
    num_lines = 1;
  }

  AsciiTitle title = {titleAscii, num_lines};

  GameContext ctx = {.title = title,
                     .state = MENU,
                     .gameLevel = EASY,
                     .menuState = CONTINUE,
                     .filledCells = 0,
                     .isRunning = true,
                     .startTime = 0,
                     .elapsedSeconds = 0};

  start_new_game(&ctx);

  curs_set(0);

  i32 ch;

  UIWindow *active = &menuWindow;
  draw(active, &ctx);
  doupdate();
  while (ctx.state != EXIT) {

    active = get_curr_active_window(&ctx, &menuWindow, &gameWindow, &helpWindow,
                                    &exitWindow);

    wtimeout(active->window, ctx.state == GAME ? TIME_TICK_MS : -1);
    ch = wgetch(active->window);
    if (ch == ERR) {
      if (ctx.state != GAME)
        break;
    } else {
      handle_input(ch, &ctx);
    }

    active = get_curr_active_window(&ctx, &menuWindow, &gameWindow, &helpWindow,
                                    &exitWindow);

    draw(active, &ctx);
    doupdate();
  }

  clear();
  refresh();

  delwin(menuWindow.window);
  delwin(gameWindow.window);
  delwin(helpWindow.window);
  if (exitWindow.window != NULL)
    delwin(exitWindow.window);
  delwin(gStatusWindow);
  endwin();

  printf("Exiting...\n");

  return 0;
}
void draw_menu(UIWindow *window, GameContext *ctx) {
  werase(window->window);
  const char *menu[] = {
      "Continue",
      "New Game",
      "Help",
      "Exit",
  };

  i32 width = getmaxx(window->window);
  i32 height = getmaxy(window->window);

  i32 item_span = 3 * 2 + 1;
  i32 start_y = 12 + (height - 12 - item_span) / 2;
  if (start_y < 12)
    start_y = 12;

  // box(window, 0, 0);
  for (i32 i = 0; i < 4; i++) {
    i32 x = (width - strlen(menu[i])) / 2;
    i32 y = start_y + i * 2;
    if (i == (i32)ctx->menuState) {
      wattron(window->window, A_REVERSE);
      mvwaddch(window->window, y, x - 2, ' ');
      wattroff(window->window, A_REVERSE);

      wattron(window->window, COLOR_PAIR(2) | A_BOLD);
      mvwprintw(window->window, y, x, "%s", menu[i]);
      wattroff(window->window, COLOR_PAIR(2) | A_BOLD);

      wattron(window->window, A_REVERSE);
      mvwaddch(window->window, y, x + 1 + strlen(menu[i]), ' ');
      wattroff(window->window, A_REVERSE);
    } else {
      mvwprintw(window->window, y, x, "%s", menu[i]);
    }

    // if (i == selected)
    // wattroff(window, COLOR_PAIR(2) | A_BOLD | A_REVERSE);
  }

  wnoutrefresh(window->window);
}

void draw_game(UIWindow *win, GameContext *ctx) {
  WINDOW *window = win->window;
  werase(window);
  mvwin(window, (LINES - W_HEIGHT) / 2, (COLS - W_WIDTH) / 2);
  draw_grid(window, ctx->puzzle, &ctx->fixedMask);

  i32 lx = BOARD_LEFT + gPos.x * H_STEP;
  i32 ly = BOARD_TOP + gPos.y * V_STEP;

  draw_status(gStatusWindow, ctx);

  wmove(window, ly, lx);
  wnoutrefresh(window);
}

void draw_status(WINDOW *window, GameContext *ctx) {
  if (window == NULL)
    return;

  i32 game_y = (LINES - W_HEIGHT) / 2;
  i32 game_x = (COLS - W_WIDTH) / 2;

  i32 x = game_x + W_WIDTH + 1;
  i32 y = game_y + 1;
  if (x + STATUS_WIDTH > COLS - 1)
    x = COLS - STATUS_WIDTH - 1;
  if (x < 0)
    x = 0;
  if (y + STATUS_HEIGHT > LINES)
    y = LINES - STATUS_HEIGHT;
  if (y < 0)
    y = 0;

  mvwin(window, y, x);
  werase(window);
  box(window, 0, 0);

  char time_buffer[16];
  format_elapsed(get_elapsed_seconds(ctx), time_buffer, sizeof(time_buffer));

  wattron(window, A_BOLD);
  mvwprintw(window, 1, 2, "TIME");
  wattroff(window, A_BOLD);
  wattron(window, COLOR_PAIR(3));
  mvwprintw(window, 2, 2, "%s", time_buffer);
  wattroff(window, COLOR_PAIR(3));

  wattron(window, A_BOLD);
  mvwprintw(window, 4, 2, "LEVEL");
  wattroff(window, A_BOLD);
  wattron(window, COLOR_PAIR(3));
  mvwprintw(window, 5, 2, "%s", level_name(ctx->gameLevel));
  wattroff(window, COLOR_PAIR(3));

  wattron(window, A_BOLD);
  mvwprintw(window, 7, 2, "FILLED");
  wattroff(window, A_BOLD);
  wattron(window, COLOR_PAIR(3));
  mvwprintw(window, 8, 2, "%d / %d", ctx->filledCells, N * N);
  wattroff(window, COLOR_PAIR(3));

  wnoutrefresh(window);
}
void draw_help(UIWindow *window, GameContext *ctx) {
  (void)ctx;
  WINDOW *win = window->window;
  werase(win);

  i32 rows, cols;
  getmaxyx(win, rows, cols);

  const char *lines[] = {
      "HOW TO PLAY",
      "",
      "Fill every row, column and 3x3 box with the digits 1-9.",
      "Each digit must appear exactly once per row, column and box.",
      "The puzzle is complete when every cell is filled correctly.",
      "",
      "CONTROLS",
      "",
      "  Arrow keys / h j k l     Move the cursor",
      "  1 - 9                    Enter a number",
      "  Backspace / 0            Clear the current cell",
      "  q                        Save the game and return to the menu",
      "",
      "Fixed clues are highlighted in cyan and cannot be changed.",
      "Your elapsed time and progress are shown beside the board.",
      "",
      "Press q to return to the menu.",
  };

  i32 count = (i32)(sizeof(lines) / sizeof(lines[0]));
  i32 max_width = 0;
  for (i32 i = 0; i < count; i++) {
    i32 len = (i32)strlen(lines[i]);
    if (len > max_width)
      max_width = len;
  }

  i32 x = (cols - max_width) / 2;
  if (x < 2)
    x = 2;

  i32 start = (rows - count) / 2;
  if (start < 11)
    start = 11;
  if (start + count > rows - 1)
    start = rows - count - 1;
  if (start < 1)
    start = 1;

  for (i32 i = 0; i < count; i++) {
    bool is_header = (strcmp(lines[i], "HOW TO PLAY") == 0 ||
                      strcmp(lines[i], "CONTROLS") == 0);
    if (is_header)
      wattron(win, A_BOLD | COLOR_PAIR(3));
    mvwprintw(win, start + i, x, "%s", lines[i]);
    if (is_header)
      wattroff(win, A_BOLD | COLOR_PAIR(3));
  }

  wnoutrefresh(win);
}

void draw_grid(WINDOW *window, Sudoku grid, const FixedMask *mask) {
  box(window, 0, 0);
  draw_horizontal_lines(window);
  draw_vertical_lines(window);
  print_grid(window, grid, mask);
}

void draw_horizontal_lines(WINDOW *window) {

  for (i32 i = 1; i < N_H_LINES; i++) {
    mvwhline_set(window, i * V_STEP, 1, i % 3 ? &DOTTED_H : WACS_T_HLINE,
                 BOARD_WIDTH - 2);
  }
}
void draw_vertical_lines(WINDOW *window) {
  for (i32 i = 1; i < N_V_LINES; i++) {
    mvwvline_set(window, 1, i * H_STEP, i % 3 ? &DOTTED_V : WACS_T_VLINE,
                 W_HEIGHT - 2);
  }
}

void print_grid(WINDOW *window, Sudoku sudokuGrid, const FixedMask *mask) {
  for (i32 i = 0, x = 3; i < N; i++, x += H_STEP) {
    for (i32 j = 0, y = 1; j < N; j++, y += V_STEP) {
      if (is_fixed(mask, i, j))
        wattron(window, A_BOLD | COLOR_PAIR(3));
      mvwaddch(window, y, x, sudokuGrid[i][j] ? sudokuGrid[i][j] + '0' : ' ');
      wattroff(window, A_BOLD | COLOR_PAIR(3));
    }
  }
}

void insert_num(GameContext *ctx, char ch) {

  if (ctx->puzzle[gPos.x][gPos.y] == 0 && ch != '0')
    ctx->filledCells++;

  if (ctx->puzzle[gPos.x][gPos.y] != 0 && ch == '0')
    ctx->filledCells--;

  ctx->puzzle[gPos.x][gPos.y] = ch - '0';
}

void move_right(Position *pos, const FixedMask *mask) {

  i32 start = pos->x;
  do {
    pos->x = (pos->x + 1) % 9;

    if (!is_fixed(mask, pos->x, pos->y))
      return;

  } while (pos->x != start);
}

void move_left(Position *pos, const FixedMask *mask) {
  i32 start = pos->x;

  do {

    pos->x = (pos->x + 8) % 9;

    if (!is_fixed(mask, pos->x, pos->y))
      return;

  } while (pos->x != start);
}

void move_up(Position *pos, const FixedMask *mask) {

  i32 start = pos->y;

  do {
    pos->y = (pos->y + 8) % 9;

    if (!is_fixed(mask, pos->x, pos->y))
      return;

  } while (pos->y != start);
}

void move_down(Position *pos, const FixedMask *mask) {
  i32 start = pos->y;
  do {
    pos->y = (pos->y + 1) % 9;

    if (!is_fixed(mask, pos->x, pos->y))
      return;
  } while (pos->y != start);
}

void fisher_yates_shuffle(i32 *arr, i32 n) {
  for (i32 i = n - 1; i >= 0; i--) {
    i32 j = rand() % (i + 1);
    i32 temp = arr[i];
    arr[i] = arr[j];
    arr[j] = temp;
  }
}

i32 is_safe(i32 grid[N][N], i32 row, i32 col, i32 num, BitMasks *masks) {
  (void)grid;
  u16 bitflag = 1 << (num - 1);
  return !(masks->row_mask[row] & bitflag) &&
         !(masks->col_mask[col] & bitflag) &&
         !(masks->box_mask[get_box_idx(row, col)] & bitflag);
}

void set_bit(BitMasks *masks, i32 row, i32 col, i32 num) {
  i32 bitflag = 1 << (num - 1);

  masks->row_mask[row] |= bitflag;
  masks->col_mask[col] |= bitflag;
  masks->box_mask[get_box_idx(row, col)] |= bitflag;
}

void clear_bit(BitMasks *masks, i32 row, i32 col, i32 num) {

  i32 bitflag = 1 << (num - 1);
  masks->row_mask[row] &= ~bitflag;
  masks->col_mask[col] &= ~bitflag;
  masks->box_mask[get_box_idx(row, col)] &= ~bitflag;
}
inline i32 get_box_idx(i32 row, i32 col) { return (row / 3) * 3 + (col / 3); }
inline i32 get_cell_idx(i32 row, i32 col) { return row * 9 + col; }

i32 generate_sudoku(Sudoku sudokuGrid, i32 row, i32 col) {
  if (col == N) {
    row++;
    col = 0;
  }

  if (row == N) {
    return 1;
  }

  i32 nums[N] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  fisher_yates_shuffle(nums, N);
  for (i32 i = 0; i < N; i++) {
    i32 num = nums[i];

    if (is_safe(sudokuGrid, row, col, num, &gMask)) {
      sudokuGrid[row][col] = num;
      set_bit(&gMask, row, col, num);
      if (generate_sudoku(sudokuGrid, row, col + 1))
        return 1;
      clear_bit(&gMask, row, col, num);
    }
  }
  return 0;
}
void count_solutions(Sudoku b, i32 row, i32 col, i32 *count, BitMasks mask) {
  if (*count > 1)
    return;

  if (col == N) {
    row++;
    col = 0;
  }

  if (row == N) {
    (*count)++;
    return;
  }

  if (b[row][col] != 0) {
    count_solutions(b, row, col + 1, count, mask);
    return;
  }

  i32 box = get_box_idx(row, col);

  for (i32 num = 1; num <= 9; ++num) {
    u16 bitflag = 1 << (num - 1);
    if (!(mask.row_mask[row] & bitflag) && !(mask.col_mask[col] & bitflag) &&
        !(mask.box_mask[box] & bitflag)) {

      BitMasks next_mask = mask;
      set_bit(&next_mask, row, col, num);
      count_solutions(b, row, col + 1, count, next_mask);
    }
  }
}

// Digging
void remove_cells(Sudoku b, i32 n_cells_to_remove) {
  i32 cells[N * N];
  for (i32 i = 0; i < N * N; ++i)
    cells[i] = i;

  fisher_yates_shuffle(cells, N * N);

  i32 removed = 0;
  for (i32 i = 0; i < N * N && removed < n_cells_to_remove; i++) {
    i32 row = cells[i] / N;
    i32 col = cells[i] % N;

    if (b[row][col] == 0)
      continue;

    i32 backup = b[row][col];
    b[row][col] = 0;
    clear_bit(&gMask, row, col, backup);

    i32 count = 0;
    count_solutions(b, 0, 0, &count, gMask);

    if (count != 1) {
      // multiple soluton exists so back up
      b[row][col] = backup;
      set_bit(&gMask, row, col, backup);
    } else {
      removed++;
    }
  }
}

i32 map_level_to_nclues(GameLevel lvl) {
  i32 minClues, maxClues;
  switch (lvl) {
  case EASY:
    minClues = 36;
    maxClues = 40;
    break;
  case MEDIUM:
    minClues = 30;
    maxClues = 35;
    break;
  case HARD:
    minClues = 25;
    maxClues = 29;
    break;
  case EXPERT:
    minClues = 20;
    maxClues = 24;
    break;
  default:
    minClues = 30;
    maxClues = 35;
    break;
  }

  i32 nClues = minClues + rand() % (maxClues - minClues + 1);
  return N * N - nClues;
}

void handle_game_input(i32 ch, GameContext *ctx) {
  if (isDigit(ch)) {
    insert_num(ctx, ch);
    if (ctx->filledCells == N * N &&
        check_solution(ctx->puzzle, ctx->solution, &ctx->fixedMask)) {
      char time_buffer[16];
      char message[64];
      format_elapsed(get_elapsed_seconds(ctx), time_buffer, sizeof(time_buffer));
      snprintf(message, sizeof(message), "Solved in %s. Well done!", time_buffer);
      show_popup("Congratulations!", message);
      remove(SAVE_FILE);
      ctx->state = MENU;
    }

  } else {
    switch (ch) {
    case 'q':
      if (save_game(ctx))
        ctx->state = MENU;
      break;
    case KEY_RIGHT:
    case 'l':
    case 'L':
      move_right(&gPos, &ctx->fixedMask);
      break;
    case KEY_LEFT:
    case 'h':
    case 'H':
      move_left(&gPos, &ctx->fixedMask);
      break;
    case KEY_UP:
    case 'k':
    case 'K':
      move_up(&gPos, &ctx->fixedMask);
      break;
    case KEY_DOWN:
    case 'j':
    case 'J':
      move_down(&gPos, &ctx->fixedMask);
      break;
    case KEY_BACKSPACE:
      insert_num(ctx, '0');
      break;
    default:
      break;
    }
  }
}

void handle_menu_input(i32 ch, GameContext *ctx) {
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
void handle_help_input(char ch, GameContext *ctx) {
  switch (ch) {
  case 'q':
  case 'Q':
    ctx->state = MENU;
    break;
  }
}

bool init_menu_window(UIWindow *win) {
  if (win == NULL)
    return false;
  i32 x, y;
  getmaxyx(stdscr, y, x);
  win->window = newwin(y, x, 0, 0);
  if (win->window == NULL)
    return false;
  win->isVisible = true;
  win->state = MENU;
  keypad(win->window, true);
  return true;
}
bool init_game_window(UIWindow *win) {
  if (win == NULL)
    return false;

  i32 midpoint = COLS / 2;

  win->window = newwin(W_HEIGHT, W_WIDTH, 1, midpoint - (W_WIDTH) / 2);
  if (win->window == NULL)
    return false;
  win->isVisible = false;
  win->state = GAME;
  keypad(win->window, true);
  return true;
}

bool init_help_window(UIWindow *win) {
  if (win == NULL)
    return false;

  i32 x, y;
  getmaxyx(stdscr, y, x);
  win->window = newwin(y, x, 0, 0);
  if (win->window == NULL)
    return false;
  win->isVisible = false;
  win->state = HELP;
  keypad(win->window, true);

  return true;
}
bool init_exit_window(UIWindow *win) {
  if (win == NULL)
    return false;
  win->window = NULL;
  win->isVisible = false;
  win->state = EXIT;
  return true;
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

UIWindow *get_curr_active_window(GameContext *ctx, UIWindow *menuW,
                                 UIWindow *gameW, UIWindow *helpW,
                                 UIWindow *exitW) {
  switch (ctx->state) {
  case MENU:
    return menuW;
  case GAME:
    return gameW;
  case HELP:
    return helpW;
  default:
    return exitW;
  }
}

void set_mask(FixedMask *mask, i32 row, i32 col) {
  i32 idx = get_cell_idx(row, col);
  if (idx < 64)
    mask->low |= (u64)1 << idx;
  else
    mask->high |= (u64)1 << (idx - 64);
}

void init_fixed_mask(FixedMask *mask, Sudoku fixed) {
  for (i32 i = 0; i < N; ++i) {
    for (i32 j = 0; j < N; ++j) {
      if (fixed[i][j])
        set_mask(mask, i, j);
    }
  }
}

bool is_fixed(const FixedMask *mask, i32 row, i32 col) {
  i32 idx = get_cell_idx(row, col);
  if (idx < 64)
    return (mask->low >> idx) & 1;
  else
    return (mask->high >> (idx - 64)) & 1;
}

void init_filled_count(i32 *filledCells, Sudoku puzzle) {
  for (i32 i = 0; i < N; ++i) {
    for (i32 j = 0; j < N; ++j) {
      if (puzzle[i][j])
        (*filledCells)++;
    }
  }
}

bool check_solution(Sudoku puzzle, Sudoku solution, const FixedMask *mask) {
  for (i32 i = 0; i < N; ++i) {
    for (i32 j = 0; j < N; ++j) {
      if (is_fixed(mask, i, j))
        continue;
      if (puzzle[i][j] != solution[i][j])
        return false;
    }
  }
  return true;
}
