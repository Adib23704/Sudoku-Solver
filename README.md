# Sudoku Solver

CSE246 (Algorithms) mini-project comparing blind backtracking against bitmask MRV and constraint propagation on `9x9` and `16x16` Sudoku boards, with a Qt Quick UI for stepping through the search.

## Algorithms

All three strategies share the same solver interface in `src/solvers.cpp` and measure pure search time with `chrono::steady_clock` (no UI or replay overhead):

1. **Basic Backtracking (`basicSearch`)**
   Fills empty cells in row-major order, trying `1..N` and checking row/column/box rules before recursing. Simple, but explores huge search trees on hard boards.
2. **MRV Backtracking (`mrvSearch`)**
   Maintains row, column, and box bitmasks (`0x1FF` for `9x9`, `0xFFFF` for `16x16`) and always picks the empty cell with the fewest remaining candidates.
3. **MRV + Constraint Propagation (`propSearch`)**
   Before guessing, repeats until no forced moves remain:
   - **Naked single:** cell has 1 candidate left.
   - **Hidden single:** digit has only 1 valid cell in a row, column, or box.
   Saves `PropState` before branching and restores it on backtrack.

Uniqueness is checked by stopping at `solutionLimit = 2` so the solver catches unsolvable and multiple-solution puzzles cleanly. Worst-case time is `O(N^k)` for `k` empty cells with `O(N^2)` stack depth; more notes are in `algorithm-notes.md`.

## Features

- **Solver tab:** Solves with `MRV + propagation`, supports click-to-type cell input (`1-9`, plus `A-G` in `16x16`, `0`/Backspace clears), grid validation, and step-by-step replay (`Slow`, `Fast`, `Instant`, Play/Pause, `<`, `>`).
- **Compare tab:** Runs all three strategies (1 warm-up + 5 timed runs, 10s limit per run) and plots median search time and recursive calls on a linear or log scale.
- **Puzzle generator + rating (`src/features.cpp`):** Builds unique-solution `9x9` and `16x16` boards targeting `Easy`, `Med`, `Hard`, or `Ext` and rates difficulty by propagation/backtracks needed.
- **Hint system (`Hint`):** Fills one cell at a time and explains the move (`Naked single`, `Hidden single`, or `MRV` fallback).
- **16x16 variant:** Top-bar `9x9` / `16x16` toggle using 16-bit masks, `4x4` boxes, and `1-9, A-G` symbols.
- **Bundled test set (`puzzles/`):** Puzzles across `easy/`, `medium/`, `hard/`, `extreme/`, `16x16/`, and edge cases in `special/` (`invalid_duplicate`, `unsolvable`, `multiple_solutions`, `empty_board`, `already_solved`, `nearly_complete`).

## Running (Windows Prebuilt)

If the `app/` folder is included with the submission, run directly without installing Qt:

```powershell
.\app\sudoku_solver.exe
```

## Building from Source

Requires a **C++17** compiler, **CMake 3.21+**, and **Qt 6** (`6.4+` with `Quick`, `QuickControls2`, and `Concurrent`).

**Qt Creator:**
Open root `CMakeLists.txt` (`File -> Open File or Project`) and click Run.

**Windows CLI (MinGW Qt kit):**

```powershell
cmake -B lib -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1310_64/bin/g++.exe" -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\mingw_64" -Wno-deprecated
cmake --build lib --parallel
```

**Windows CLI (MSVC Qt kit):**

```powershell
cmake -B lib -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\msvc2022_64"
cmake --build lib --config Release --parallel
```

On Windows, `CMakeLists.txt` runs `windeployqt` automatically after linking and outputs the standalone binary to `app/sudoku_solver.exe` (build cache goes in `lib/`).

## Project Layout

```text
CMakeLists.txt          Build config (outputs binary to app/, CMake files to lib/)
src/
  sudoku.hpp/.cpp       Board representation, bitmasks, parser, validation
  solvers.hpp/.cpp      Basic, MRV, and MRV + propagation solvers + benchmarking
  features.cpp          Puzzle generator, difficulty rating, and hint solver
  replay.hpp/.cpp       Step-by-step event replay state
  app/                  Qt Quick controller and entry point
qml/                    Dark-theme QML UI (SolverPage, ComparePage, SudokuBoard, etc.)
puzzles/                9x9 and 16x16 test cases (.txt)
algorithm-notes.md/.txt Complexity and implementation notes
```
