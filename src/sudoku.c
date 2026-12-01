#include "sudoku.h"

#include <stdlib.h>
#include <string.h>

static i32 get_box_idx(i32 row, i32 col) { return (row / 3) * 3 + (col / 3); }
static i32 get_cell_idx(i32 row, i32 col) { return row * 9 + col; }

static void fisher_yates_shuffle(i32 *arr, i32 n) {
  for (i32 i = n - 1; i >= 0; i--) {
    i32 j = rand() % (i + 1);
    i32 temp = arr[i];
    arr[i] = arr[j];
    arr[j] = temp;
  }
}

static i32 is_safe(i32 row, i32 col, i32 num, const BitMasks *masks) {
  u16 bitflag = 1 << (num - 1);
  return !(masks->row_mask[row] & bitflag) &&
         !(masks->col_mask[col] & bitflag) &&
         !(masks->box_mask[get_box_idx(row, col)] & bitflag);
}

static void set_bit(BitMasks *masks, i32 row, i32 col, i32 num) {
  i32 bitflag = 1 << (num - 1);
  masks->row_mask[row] |= bitflag;
  masks->col_mask[col] |= bitflag;
  masks->box_mask[get_box_idx(row, col)] |= bitflag;
}

static void clear_bit(BitMasks *masks, i32 row, i32 col, i32 num) {
  i32 bitflag = 1 << (num - 1);
  masks->row_mask[row] &= ~bitflag;
  masks->col_mask[col] &= ~bitflag;
  masks->box_mask[get_box_idx(row, col)] &= ~bitflag;
}

static i32 fill_board(Sudoku grid, i32 row, i32 col, BitMasks *masks) {
  if (col == N) {
    row++;
    col = 0;
  }

  if (row == N)
    return 1;

  i32 nums[N] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  fisher_yates_shuffle(nums, N);

  for (i32 i = 0; i < N; i++) {
    i32 num = nums[i];

    if (is_safe(row, col, num, masks)) {
      grid[row][col] = num;
      set_bit(masks, row, col, num);
      if (fill_board(grid, row, col + 1, masks))
        return 1;
      clear_bit(masks, row, col, num);
    }
  }
  return 0;
}

static void count_solutions(Sudoku b, i32 row, i32 col, i32 *count,
                            BitMasks mask) {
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

static void remove_cells(Sudoku b, i32 n_cells_to_remove) {
  i32 cells[N * N];
  for (i32 i = 0; i < N * N; ++i)
    cells[i] = i;
  fisher_yates_shuffle(cells, N * N);

  BitMasks mask = {0};
  for (i32 row = 0; row < N; ++row) {
    for (i32 col = 0; col < N; ++col) {
      if (b[row][col] != 0)
        set_bit(&mask, row, col, b[row][col]);
    }
  }

  i32 removed = 0;
  for (i32 i = 0; i < N * N && removed < n_cells_to_remove; i++) {
    i32 row = cells[i] / N;
    i32 col = cells[i] % N;

    if (b[row][col] == 0)
      continue;

    i32 backup = b[row][col];
    b[row][col] = 0;
    clear_bit(&mask, row, col, backup);

    i32 count = 0;
    count_solutions(b, 0, 0, &count, mask);

    if (count != 1) {
      /* More than one solution remains, so restore the cell. */
      b[row][col] = backup;
      set_bit(&mask, row, col, backup);
    } else {
      removed++;
    }
  }
}

void generate_puzzle(Sudoku puzzle, Sudoku solution, i32 n_cells_to_remove) {
  BitMasks mask = {0};
  memset(solution, 0, sizeof(Sudoku));
  fill_board(solution, 0, 0, &mask);
  memcpy(puzzle, solution, sizeof(Sudoku));
  remove_cells(puzzle, n_cells_to_remove);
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

static void set_mask(FixedMask *mask, i32 row, i32 col) {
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
