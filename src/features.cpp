#include "solvers.hpp"

#include <algorithm>
#include <chrono>
#include <numeric>
#include <random>

using namespace std;

bool solvableByNakedSingles(Board b) {
  int n = b.size;
  bool changed = true;
  while (changed) {
    changed = false;
    auto cands = computeCandidates(b);
    for (int r = 0; r < n; r++) {
      for (int c = 0; c < n; c++) {
        if (b.at(r, c) != 0) continue;
        int m = cands[r * n + c];
        if (m == 0) return false;
        if (countBits(m) == 1) {
          b.at(r, c) = firstDigit(m, n);
          changed = true;
        }
      }
    }
  }
  return countEmptyCells(b) == 0;
}

PuzzleRating ratePuzzleDifficulty(const Board &puzzle, const SolverStats &stats) {
  PuzzleRating r;
  r.clues = puzzle.totalCells() - countEmptyCells(puzzle);
  r.recursiveCalls = stats.recursiveCalls;
  r.backtracks = stats.backtracks;
  r.forcedPlacements = stats.forcedPlacements;

  int n = puzzle.size;
  if (stats.recursiveCalls <= 1 && stats.backtracks == 0) {
    if (solvableByNakedSingles(puzzle)) {
      r.difficulty = Difficulty::Easy;
    } else {
      r.difficulty = Difficulty::Medium;
    }
  } else if (stats.recursiveCalls <= (n == 16 ? 25 : 20)) {
    r.difficulty = Difficulty::Hard;
  } else {
    r.difficulty = Difficulty::Extreme;
  }

  r.label = difficultyName(r.difficulty);
  return r;
}

struct GenState {
  Board b;
  int cand[MAX_CELLS]{};

  int &candAt(int r, int c) { return cand[r * b.size + c]; }
  int candAt(int r, int c) const { return cand[r * b.size + c]; }
};

bool genAssign(GenState &st, int r, int c, int d) {
  int n = st.b.size;
  st.b.at(r, c) = d;
  st.candAt(r, c) = 0;
  int bit = bitOf(d);

  for (int i = 0; i < n; i++) {
    if (st.b.at(r, i) == 0 && (st.candAt(r, i) &= ~bit) == 0) return false;
    if (st.b.at(i, c) == 0 && (st.candAt(i, c) &= ~bit) == 0) return false;
  }

  int br = (r / st.b.box) * st.b.box;
  int bc = (c / st.b.box) * st.b.box;
  for (int dr = 0; dr < st.b.box; dr++) {
    for (int dc = 0; dc < st.b.box; dc++) {
      int rr = br + dr, cc = bc + dc;
      if (st.b.at(rr, cc) == 0 && (st.candAt(rr, cc) &= ~bit) == 0) return false;
    }
  }
  return true;
}

bool genPropagate(GenState &st) {
  int n = st.b.size;
  int box = st.b.box;
  bool changed = true;

  while (changed) {
    changed = false;
    for (int r = 0; r < n; r++) {
      for (int c = 0; c < n; c++) {
        if (st.b.at(r, c) != 0) continue;
        int m = st.candAt(r, c);
        if (m == 0) return false;
        if (countBits(m) == 1) {
          if (!genAssign(st, r, c, firstDigit(m, n))) return false;
          changed = true;
        }
      }
    }

    for (int i = 0; i < n; i++) {
      for (int type = 0; type < 3; type++) {
        for (int d = 1; d <= n; d++) {
          int bit = bitOf(d);
          bool exists = false;
          int count = 0, tr = -1, tc = -1;
          int br = (i / box) * box, bc = (i % box) * box;

          for (int k = 0; k < n; k++) {
            int r = (type == 0) ? i : (type == 1) ? k
                                                  : (br + k / box);
            int c = (type == 0) ? k : (type == 1) ? i
                                                  : (bc + k % box);
            if (st.b.at(r, c) == d) {
              exists = true;
              break;
            }
            if (st.candAt(r, c) & bit) {
              count++;
              tr = r;
              tc = c;
            }
          }
          if (exists) continue;
          if (count == 0) return false;
          if (count == 1) {
            if (!genAssign(st, tr, tc, d)) return false;
            changed = true;
          }
        }
      }
    }
  }
  return true;
}

bool genSearchRandom(GenState &st, mt19937 &rng, int &stepsLeft) {
  if (stepsLeft-- <= 0) return false;
  if (!genPropagate(st)) return false;

  int n = st.b.size;
  int bestR = -1, bestC = -1, bestCount = n + 1;
  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      if (st.b.at(r, c) != 0) continue;
      int cnt = countBits(st.candAt(r, c));
      if (cnt < bestCount) {
        bestCount = cnt;
        bestR = r;
        bestC = c;
      }
    }
  }

  if (bestR == -1) return true;

  vector<int> digits;
  int mask = st.candAt(bestR, bestC);
  for (int d = 1; d <= n; d++) {
    if (mask & bitOf(d)) digits.push_back(d);
  }
  shuffle(digits.begin(), digits.end(), rng);

  for (int d : digits) {
    GenState saved = st;
    if (genAssign(st, bestR, bestC, d) && genSearchRandom(st, rng, stepsLeft)) return true;
    st = saved;
  }
  return false;
}

Board makeSolvedBoard(int size, mt19937 &rng, const atomic<bool> *cancel) {
  for (int attempt = 0; attempt < 20; attempt++) {
    if (cancel && cancel->load(memory_order_relaxed)) break;

    Board b = makeEmptyBoard(size);
    vector<int> digits(size);
    iota(digits.begin(), digits.end(), 1);

    // Seed non-overlapping diagonal boxes first for fast randomized diversity.
    for (int diag = 0; diag < b.box; diag++) {
      shuffle(digits.begin(), digits.end(), rng);
      int start = diag * b.box;
      int idx = 0;
      for (int dr = 0; dr < b.box; dr++) {
        for (int dc = 0; dc < b.box; dc++) {
          b.at(start + dr, start + dc) = digits[idx++];
        }
      }
    }

    GenState st;
    st.b = b;
    auto cands = computeCandidates(b);
    for (int i = 0; i < b.totalCells(); i++)
      st.cand[i] = cands[i];

    int budget = (size == 16) ? 600 : 1200;
    if (genSearchRandom(st, rng, budget)) return st.b;
  }
  return makeEmptyBoard(size);
}

GeneratedPuzzle generatePuzzle(int size, Difficulty target, const atomic<bool> *cancel) {
  GeneratedPuzzle out;
  size = (size == 16) ? 16 : 9;
  random_device rd;
  mt19937 rng(rd());
  auto deadline = chrono::steady_clock::now() + chrono::milliseconds(size == 16 ? 3500 : 2500);

  // Clue floor per grid size and target difficulty.
  int minClues = 22;
  if (size == 9) {
    if (target == Difficulty::Easy)
      minClues = 38;
    else if (target == Difficulty::Medium)
      minClues = 27;
    else if (target == Difficulty::Hard)
      minClues = 23;
    else
      minClues = 17;
  } else {
    if (target == Difficulty::Easy)
      minClues = 136;
    else if (target == Difficulty::Medium)
      minClues = 110;
    else if (target == Difficulty::Hard)
      minClues = 98;
    else
      minClues = 76;
  }

  int maxPasses = (target == Difficulty::Easy) ? 2 : (target == Difficulty::Medium) ? 6
                                                 : (target == Difficulty::Hard)     ? (size == 16 ? 4 : 12)
                                                                                    : (size == 16 ? 6 : 35);
  int bestMatchDist = 999;
  long long bestHardScore = -1;

  for (int pass = 0; pass < maxPasses; pass++) {
    if (cancel && cancel->load(memory_order_relaxed)) {
      out.message = "Cancelled.";
      return out;
    }
    if (pass > 0 && chrono::steady_clock::now() >= deadline) break;

    Board work = makeSolvedBoard(size, rng, cancel);
    if (countEmptyCells(work) > 0) continue;

    int total = work.totalCells();
    vector<int> order(total);
    iota(order.begin(), order.end(), 0);
    shuffle(order.begin(), order.end(), rng);

    int clues = total;
    for (int idx : order) {
      if (clues <= minClues) break;
      if (cancel && cancel->load(memory_order_relaxed)) {
        out.message = "Cancelled.";
        return out;
      }
      if (chrono::steady_clock::now() >= deadline) break;

      int backup = work.cells[idx];
      work.cells[idx] = 0;

      SolveOptions opt;
      opt.solutionLimit = 2;
      opt.timeLimitMs = (size == 16) ? 55.0 : 25.0;
      opt.cancel = cancel;
      SolveResult chk = solveSudoku(work, Algorithm::Propagation, opt);

      if (chk.status == SolveStatus::Cancelled) {
        out.message = "Cancelled.";
        return out;
      }
      if (chk.status == SolveStatus::Solved) {
        clues--;
      } else {
        work.cells[idx] = backup;
      }
    }

    SolveOptions evalOpt;
    evalOpt.solutionLimit = 2;
    evalOpt.timeLimitMs = 2000;
    evalOpt.cancel = cancel;
    SolveResult eval = solveSudoku(work, Algorithm::Propagation, evalOpt);
    if (eval.status != SolveStatus::Solved) continue;

    PuzzleRating rating = ratePuzzleDifficulty(work, eval.stats);
    int dist = abs(static_cast<int>(rating.difficulty) - static_cast<int>(target));
    long long hardScore = eval.stats.recursiveCalls * 100 + eval.stats.backtracks * 50 - rating.clues;

    bool better = false;
    if (!out.ok || dist < bestMatchDist) {
      better = true;
    } else if (dist == bestMatchDist) {
      if (target == Difficulty::Hard || target == Difficulty::Extreme)
        better = hardScore > bestHardScore;
      else
        better = rating.clues > out.rating.clues;
    }

    if (better) {
      out.ok = true;
      out.puzzle = work;
      out.rating = rating;
      bestMatchDist = dist;
      bestHardScore = hardScore;
      if (rating.difficulty == target) break;
    }
  }

  if (out.ok) {
    out.message = "Generated " + out.rating.label + " " + to_string(size) + "x" + to_string(size) + " (" + to_string(out.rating.clues) + " clues, " + to_string(out.rating.recursiveCalls) + " calls, " + to_string(out.rating.backtracks) + " backtracks).";
  } else {
    out.message = "Could not generate a unique puzzle in time.";
  }
  return out;
}

HintResult computeHint(const Board &puzzle) {
  HintResult hint;
  string err = validatePuzzle(puzzle);
  if (!err.empty()) {
    hint.message = err;
    return hint;
  }
  if (countEmptyCells(puzzle) == 0) {
    hint.message = "Board is already solved.";
    return hint;
  }

  int n = puzzle.size;
  int box = puzzle.box;
  auto cands = computeCandidates(puzzle);

  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      if (puzzle.at(r, c) != 0) continue;
      if (cands[r * n + c] == 0) {
        hint.message = "Dead end at R" + to_string(r + 1) + "C" + to_string(c + 1) + " — no valid digits.";
        return hint;
      }
    }
  }

  // 1. Prefer an obvious naked single first.
  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      if (puzzle.at(r, c) != 0) continue;
      int m = cands[r * n + c];
      if (countBits(m) == 1) {
        int d = firstDigit(m, n);
        hint.available = true;
        hint.row = r;
        hint.col = c;
        hint.value = d;
        hint.reason = PlacementReason::NakedSingle;
        hint.candidateCount = 1;
        hint.message = "Hint: R" + to_string(r + 1) + "C" + to_string(c + 1) + " = " + digitText(d) + " (only candidate — naked single)";
        return hint;
      }
    }
  }

  // 2. Next check hidden singles in each row, column, and box.
  static const char *unitNames[3] = {"row", "column", "box"};
  for (int type = 0; type < 3; type++) {
    for (int i = 0; i < n; i++) {
      int br = (i / box) * box, bc = (i % box) * box;
      for (int d = 1; d <= n; d++) {
        int bit = bitOf(d);
        bool exists = false;
        int count = 0, tr = -1, tc = -1;
        for (int k = 0; k < n; k++) {
          int r = (type == 0) ? i : (type == 1) ? k
                                                : (br + k / box);
          int c = (type == 0) ? k : (type == 1) ? i
                                                : (bc + k % box);
          if (puzzle.at(r, c) == d) {
            exists = true;
            break;
          }
          if (cands[r * n + c] & bit) {
            count++;
            tr = r;
            tc = c;
          }
        }
        if (!exists && count == 1) {
          hint.available = true;
          hint.row = tr;
          hint.col = tc;
          hint.value = d;
          hint.reason = PlacementReason::HiddenSingle;
          hint.candidateCount = countBits(cands[tr * n + tc]);
          hint.message = "Hint: R" + to_string(tr + 1) + "C" + to_string(tc + 1) + " = " + digitText(d) + " (only place in " + unitNames[type] + " " + to_string(i + 1) + " — hidden single)";
          return hint;
        }
      }
    }
  }

  // 3. Otherwise solve and reveal the MRV cell with fewest candidates.
  SolveOptions opt;
  opt.solutionLimit = 2;
  opt.timeLimitMs = 5000;
  SolveResult solved = solveSudoku(puzzle, Algorithm::Propagation, opt);
  if (solved.status == SolveStatus::NoSolution) {
    hint.message = "No solution exists from the current digits.";
    return hint;
  }
  if (solved.status == SolveStatus::TimedOut) {
    hint.message = "Hint search timed out.";
    return hint;
  }

  int bestR = -1, bestC = -1, bestCount = n + 1;
  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      if (puzzle.at(r, c) != 0) continue;
      int cnt = countBits(cands[r * n + c]);
      if (cnt < bestCount) {
        bestCount = cnt;
        bestR = r;
        bestC = c;
      }
    }
  }

  hint.available = true;
  hint.row = bestR;
  hint.col = bestC;
  hint.value = solved.solution.at(bestR, bestC);
  hint.reason = PlacementReason::Guess;
  hint.candidateCount = bestCount;
  hint.message = "Hint: R" + to_string(bestR + 1) + "C" + to_string(bestC + 1) + " = " + digitText(hint.value) + " (MRV cell with " + to_string(bestCount) + " candidates)";
  if (solved.status == SolveStatus::MultipleSolutions) {
    hint.message += " [multiple solutions]";
  }
  return hint;
}
