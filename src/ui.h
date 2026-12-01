#ifndef SUDOKU_UI_H
#define SUDOKU_UI_H

#include "types.h"

#ifndef _XOPEN_SOURCE_EXTENDED
#define _XOPEN_SOURCE_EXTENDED 1
#endif
#include <ncurses.h>

typedef struct {
  WINDOW *window;
  GameState state;
  bool isVisible;
} UIWindow;

bool ui_init(void);
void ui_cleanup(void);

void draw(UIWindow *window, GameContext *ctx);

bool init_menu_window(UIWindow *win);
bool init_game_window(UIWindow *win);
bool init_help_window(UIWindow *win);
bool init_exit_window(UIWindow *win);

void show_popup(const char *heading, const char *message);
i32 show_difficulty_dialog(GameLevel current);

#endif
