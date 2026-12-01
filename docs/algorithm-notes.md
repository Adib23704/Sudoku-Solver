# Sudoku Solver - Algorithm Notes (CSE246)

## Representation
- Supports `9x9` (`3x3` boxes, digits `1..9`) and `16x16` (`4x4` boxes, digits `1..9, A..G`), with `0` for empty cells.
- Box index for `(r, c)` is `(r / box) * box + (c / box)`.
- Bitmasks encode legal digits (`1 << (d - 1)`), with `(1 << size) - 1` (`0x1FF` for `9x9`, `0xFFFF` for `16x16`).

## 1. Basic Backtracking (`basicSearch`)
- Scans cells in row-major order (`pos = 0..size*size - 1`).
- Tries digits `1..size`, checking row, column, and box conflicts with `canPlaceBasic`.
- Recurses to `pos + 1`; if stuck, resets `b.at(r, c) = 0` and backtracks.

## 2. MRV Backtracking (`mrvSearch`)
- Tracks used digits per row, column, and box in bitmask arrays.
- Legal candidates for empty cell `(r, c)`: `allDigitsMask() & ~(rowMask[r] | colMask[c] | boxMask[boxOf(r, c)])`.
- Always picks the empty cell with the fewest remaining candidates (fail-first heuristic).

## 3. MRV + Constraint Propagation (`propSearch`)
- Maintains a candidate mask per empty cell inside `PropState`.
- Before guessing, `propagate()` repeats until stable:
  - **Naked single:** empty cell with 1 candidate -> placed immediately.
  - **Hidden single:** digit with only 1 legal cell in a row, column, or box -> placed immediately.
  - **Contradiction:** empty cell with 0 candidates, or a missing digit with 0 spots in a unit -> backtrack.
- When forced moves stop, picks the MRV cell, saves `PropState` before guessing, and restores it if the branch fails.

## Generator, Difficulty Rating, and Hints
- `generatePuzzle` seeds non-overlapping diagonal boxes randomly, completes a valid board with randomized `propSearch`, and removes clues in shuffled order while preserving uniqueness (`solutionLimit = 2`).
- `ratePuzzleDifficulty` classifies boards as `Easy` (naked singles only), `Medium` (needs hidden singles, 0 backtracks), `Hard` (shallow branching), or `Extreme` (deeper backtracking).
- `computeHint` prefers the next Naked Single, then Hidden Single, and falls back to MRV + propagation verification.

## Complexity & Fairness
- Worst-case time is exponential (`O(N^k)` for `k` empty cells on an `N x N` grid), with recursion depth at most `N^2` (`O(k)` space).
- `solveSudoku` measures only the search loop using `chrono::steady_clock` (no UI or animation time included).
- Setting `solutionLimit = 2` stops once a second solution is found to detect multiple-solution puzzles.
