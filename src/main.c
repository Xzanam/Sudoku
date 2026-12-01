#define _XOPEN_SOURCE_EXTENDED 1
#include <locale.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "types.h"
#include "ui.h"

#define TITLE_ASSET_PATH "assets/title.txt"

static char **read_title(const char *filename, i32 *numLines) {
  FILE *fp = fopen(filename, "r");
  if (!fp)
    return NULL;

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
    if (!lines[count])
      break;
    strcpy(lines[count], buffer);
    count++;
  }

  fclose(fp);
  *numLines = count;
  return lines;
}

static UIWindow *get_curr_active_window(GameContext *ctx, UIWindow *menuW,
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

int main(void) {
  setlocale(LC_ALL, "");
  initscr();
  noecho();
  cbreak();
  curs_set(1);
  refresh();

  start_color();
  use_default_colors();
  init_pair(1, COLOR_WHITE, -1);
  init_pair(2, COLOR_RED, -1);
  init_pair(3, COLOR_CYAN, -1);

  srand(time(NULL));

  if (!ui_init()) {
    endwin();
    return -1;
  }

  UIWindow menuWindow, gameWindow, helpWindow, exitWindow;
  if (!init_menu_window(&menuWindow) || !init_game_window(&gameWindow) ||
      !init_help_window(&helpWindow) || !init_exit_window(&exitWindow)) {
    ui_cleanup();
    endwin();
    return -1;
  }

  i32 num_lines = 0;
  char *fallbackTitle[] = {"     SUDOKU     "};

  char **titleAscii = read_title(TITLE_ASSET_PATH, &num_lines);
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
                     .elapsedSeconds = 0,
                     .cursor = {0, 0}};

  start_new_game(&ctx);

  curs_set(0);

  UIWindow *active = &menuWindow;
  draw(active, &ctx);
  doupdate();

  while (ctx.state != EXIT) {
    active = get_curr_active_window(&ctx, &menuWindow, &gameWindow, &helpWindow,
                                    &exitWindow);

    wtimeout(active->window, ctx.state == GAME ? TIME_TICK_MS : -1);
    i32 ch = wgetch(active->window);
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
  ui_cleanup();
  endwin();

  printf("Exiting...\n");

  return 0;
}
