# Sudoku Solver — Algorithm Notes (CSE246)

## Representation
- The board is a 9x9 integer grid (`0` = empty, `1..9` = digit).
- Box index for cell `(r, c)` is `(r / 3) * 3 + (c / 3)`.
- Bitmasks use 9 bits (`1 << (d - 1)`), with `0x1FF` representing all digits `1..9`.

## 1. Basic Backtracking (`basicSearch`)
- Scans cells in row-major order (`pos = 0..80`).
- Tries digits `1..9`, checking row, column, and 3x3 box conflicts with `canPlaceBasic`.
- Recurses to `pos + 1`; if stuck, resets `b[r][c] = 0` and backtracks.

## 2. MRV Backtracking (`mrvSearch`)
- Tracks used digits per row, column, and box in `rowMask[9]`, `colMask[9]`, `boxMask[9]`.
- Legal candidates for empty cell `(r, c)`: `ALL_DIGITS & ~(rowMask[r] | colMask[c] | boxMask[boxOf(r, c)])`.
- Always picks the empty cell with the fewest remaining candidates (fail-first heuristic).

## 3. MRV + Constraint Propagation (`propSearch`)
- Maintains a candidate mask `cand[r][c]` for every empty cell.
- Before guessing, `propagate()` repeats until stable:
  - **Naked single:** empty cell with 1 candidate -> placed immediately.
  - **Hidden single:** digit with only 1 legal cell in a row, column, or 3x3 box -> placed immediately.
  - **Contradiction:** empty cell with 0 candidates, or a missing digit with 0 spots in a unit -> backtrack.
- When forced moves stop, picks the MRV cell, saves `PropState` before guessing, and restores it if the branch fails.

## Complexity & Fairness
- Worst-case time is exponential (`O(9^k)` for `k` empty cells), with recursion stack depth at most 81 (`O(k)` space).
- `solveSudoku` measures only the search loop using `std::chrono::steady_clock` (no UI or animation time included).
- Setting `solutionLimit = 2` stops as soon as a second solution is found to detect multiple-solution puzzles.
