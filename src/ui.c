#define _XOPEN_SOURCE_EXTENDED 1
#include "ui.h"

#include "game.h"
#include "sudoku.h"

#include <stdlib.h>
#include <string.h>

static cchar_t DOTTED_H;
static cchar_t DOTTED_V;
static WINDOW *gStatusWindow = NULL;

static void draw_title(WINDOW *window, GameContext *ctx) {
  AsciiTitle *title = &ctx->title;
  i32 y = 2;
  for (i32 i = 0; i < title->length; ++i) {
    mvwprintw(window, y++, (COLS - strlen(title->titleAscii[0])) / 2, "%s",
              title->titleAscii[i]);
  }
}

static void draw_menu(UIWindow *window, GameContext *ctx) {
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
  }

  wnoutrefresh(window->window);
}

static void draw_horizontal_lines(WINDOW *window) {
  for (i32 i = 1; i < N_H_LINES; i++) {
    mvwhline_set(window, i * V_STEP, 1, i % 3 ? &DOTTED_H : WACS_T_HLINE,
                 BOARD_WIDTH - 2);
  }
}

static void draw_vertical_lines(WINDOW *window) {
  for (i32 i = 1; i < N_V_LINES; i++) {
    mvwvline_set(window, 1, i * H_STEP, i % 3 ? &DOTTED_V : WACS_T_VLINE,
                 W_HEIGHT - 2);
  }
}

static void print_grid(WINDOW *window, Sudoku sudokuGrid,
                       const FixedMask *mask) {
  for (i32 i = 0, x = 3; i < N; i++, x += H_STEP) {
    for (i32 j = 0, y = 1; j < N; j++, y += V_STEP) {
      if (is_fixed(mask, i, j))
        wattron(window, A_BOLD | COLOR_PAIR(3));
      mvwaddch(window, y, x, sudokuGrid[i][j] ? sudokuGrid[i][j] + '0' : ' ');
      wattroff(window, A_BOLD | COLOR_PAIR(3));
    }
  }
}

static void draw_grid(WINDOW *window, Sudoku grid, const FixedMask *mask) {
  box(window, 0, 0);
  draw_horizontal_lines(window);
  draw_vertical_lines(window);
  print_grid(window, grid, mask);
}

static void draw_status(WINDOW *window, GameContext *ctx) {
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

static void draw_game(UIWindow *win, GameContext *ctx) {
  WINDOW *window = win->window;
  werase(window);
  mvwin(window, (LINES - W_HEIGHT) / 2, (COLS - W_WIDTH) / 2);
  draw_grid(window, ctx->puzzle, &ctx->fixedMask);

  i32 lx = BOARD_LEFT + ctx->cursor.x * H_STEP;
  i32 ly = BOARD_TOP + ctx->cursor.y * V_STEP;

  draw_status(gStatusWindow, ctx);

  wmove(window, ly, lx);
  wnoutrefresh(window);
}

static void draw_help(UIWindow *window, GameContext *ctx) {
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

bool ui_init(void) {
  setcchar(&DOTTED_H, L"-", 0, 0, NULL);
  setcchar(&DOTTED_V, L"|", 0, 0, NULL);

  gStatusWindow = newwin(STATUS_HEIGHT, STATUS_WIDTH, 0, 0);
  if (gStatusWindow == NULL)
    return false;

  leaveok(gStatusWindow, TRUE);
  return true;
}

void ui_cleanup(void) {
  if (gStatusWindow != NULL) {
    delwin(gStatusWindow);
    gStatusWindow = NULL;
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
