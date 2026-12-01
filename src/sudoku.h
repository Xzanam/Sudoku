#ifndef SUDOKU_GENERATOR_H
#define SUDOKU_GENERATOR_H

#include "types.h"

/* Generate a uniquely solvable puzzle and its full solution. */
void generate_puzzle(Sudoku puzzle, Sudoku solution, i32 n_cells_to_remove);

/* Map a difficulty level to the number of cells to remove. */
i32 map_level_to_nclues(GameLevel level);

/* Fixed-cell mask helpers. */
void init_fixed_mask(FixedMask *mask, Sudoku puzzle);
bool is_fixed(const FixedMask *mask, i32 row, i32 col);

void init_filled_count(i32 *filledCells, Sudoku puzzle);
bool check_solution(Sudoku puzzle, Sudoku solution, const FixedMask *mask);

#endif
