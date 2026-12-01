#ifndef SUDOKU_GAME_H
#define SUDOKU_GAME_H

#include "types.h"

#include <stddef.h>

void start_new_game(GameContext *ctx);
void handle_input(i32 ch, GameContext *ctx);

i32 get_elapsed_seconds(const GameContext *ctx);
void format_elapsed(i32 seconds, char *buffer, size_t size);
const char *level_name(GameLevel lvl);

#endif
