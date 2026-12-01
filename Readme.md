# Terminal Sudoku

A polished terminal-based Sudoku game written in **C** using **ncursesw**. It features a
wide-character grid, keyboard-driven navigation, an in-game timer, procedural puzzle
generation, save/load support, and a built-in help screen.

## Features

- Interactive terminal UI built with ncurses
- Procedurally generated Sudoku puzzles with a unique solution
- Difficulty selection dialog (Easy, Medium, Hard, Expert) when starting a new game
- Fixed-clue highlighting and automatic cursor navigation over locked cells
- In-game timer displayed beside the board
- Progress indicator (filled cells / 81)
- Save and resume games, including cursor position and elapsed time
- Help screen with rules and controls
- Graceful fallback when no saved game exists
- Win detection with a completion popup

## Requirements

- A C11 compiler (`gcc` or `clang`)
- `make`
- `ncursesw` (wide-character ncurses) development package
- A UTF-8 capable terminal

On Debian/Ubuntu:

```bash
sudo apt install build-essential libncursesw5-dev
```

On Fedora:

```bash
sudo dnf install gcc ncurses-devel
```

On Arch Linux:

```bash
sudo pacman -S gcc ncurses
```

## Build

The project ships with a `Makefile`, so you only need `make` and a C compiler:

```bash
make
```

This builds the `sudoku` binary and places object files in `build/`. To build with a
different compiler or flags:

```bash
make CC=clang CFLAGS="-std=c11 -Wall -Wextra -O2 -MMD -MP"
```

To remove all build artifacts:

```bash
make clean
```

## Run

```bash
make run
```

or, after building:

```bash
./sudoku
```

The game reads its ASCII title from `assets/title.txt` when it is present. If the file
cannot be loaded, a plain text title is used instead. Run the game from the project root
so the relative asset path resolves correctly.

## Controls

### Menu

| Key | Action |
|---|---|
| `j` / `↓` | Move down |
| `k` / `↑` | Move up |
| `Enter` | Select |
| `q` | Quit |

### Game

| Key | Action |
|---|---|
| `h` / `←` | Move left |
| `j` / `↓` | Move down |
| `k` / `↑` | Move up |
| `l` / `→` | Move right |
| `1` - `9` | Enter a number |
| `Backspace` / `0` | Clear the current cell |
| `q` | Save the game and return to the menu |

Navigation automatically skips fixed clues. Fixed clues are highlighted in cyan and
cannot be edited.

### Help

| Key | Action |
|---|---|
| `q` | Return to the menu |

## Difficulty

Starting a new game opens a difficulty dialog. Use `j`/`k` or the arrow keys to choose,
then press `Enter`. Press `q` or `Esc` to cancel.

| Difficulty | Clues |
|---|---|
| Easy | 36 - 40 |
| Medium | 30 - 35 |
| Hard | 25 - 29 |
| Expert | 20 - 24 |

## Save / Load

Games are stored in `saved.sav` in the working directory in binary format. The save
contains:

- The current puzzle
- The complete solution
- The fixed-cell mask
- The cursor position
- The elapsed time
- The selected difficulty

Selecting **Continue** restores the saved game. If no save file exists, the game shows a
popup and starts a new puzzle automatically. Completing a puzzle removes the save file.

## How Puzzle Generation Works

The generator uses recursive backtracking with bitmask-based constraint checks:

1. Numbers `1`-`9` are shuffled randomly for each cell.
2. A candidate is checked against the current row, column, and 3x3 box.
3. The candidate is placed and the search continues to the next cell.
4. Dead ends are backtracked automatically.

Candidate checks are constant-time bit operations on three masks:

```c
typedef struct {
  u16 row_mask[9];
  u16 col_mask[9];
  u16 box_mask[9];
} BitMasks;
```

After a full solution is generated, cells are removed in random order. Each removal is
kept only if the resulting puzzle still has exactly one solution, so every generated
puzzle is uniquely solvable.

## Fixed Cell Tracking

Fixed clues are tracked with a compact bitmask rather than a second 9x9 grid:

```c
typedef struct {
  u64 low;   /* cells 0 - 63 */
  u64 high;  /* cells 64 - 80 */
} FixedMask;
```

Checking whether a cell is fixed is a single bit operation.

## Project Structure

```text
.
├── Makefile            # Build, run, and clean targets
├── Readme.md           # Project documentation
├── assets/
│   └── title.txt       # ASCII art title (optional; fallback supported)
├── src/
│   ├── main.c          # Entry point, window setup, main event loop
│   ├── types.h         # Shared types, enums, structs, and constants
│   ├── game.c/.h       # Game state, input handling, timer, save/load
│   ├── sudoku.c/.h     # Puzzle generation, digging, fixed-cell helpers
│   └── ui.c/.h         # ncurses windows, drawing, menus, popups
└── build/              # Object files and dependency files (git-ignored)
```

Runtime files such as `saved.sav` and the `sudoku` binary are created in the working
directory and are git-ignored.

## Implementation Notes

- The board is represented as `typedef i32 Sudoku[9][9];`, with `0` marking an empty cell.
- The code is split into small modules: shared types, puzzle generation, game logic,
  and UI rendering.
- The UI is split into `MENU`, `GAME`, `HELP`, and `EXIT` states, each with its own
  window and input handler.
- The game window refreshes periodically while playing so the timer updates even without
  key presses.
- The grid uses ncurses wide-character support (`setcchar`) for custom line rendering.

## License

No license has been specified for this project yet.
