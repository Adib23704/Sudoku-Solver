#include "solvers.hpp"

#include <algorithm>
#include <chrono>

using namespace std;

string algorithmName(Algorithm algo) {
  switch (algo) {
  case Algorithm::Basic:
    return "Basic backtracking";
  case Algorithm::MRV:
    return "MRV backtracking";
  case Algorithm::Propagation:
    return "MRV + propagation";
  }
  return "Unknown";
}

string statusName(SolveStatus status) {
  switch (status) {
  case SolveStatus::Solved:
    return "Solved";
  case SolveStatus::NoSolution:
    return "No solution";
  case SolveStatus::MultipleSolutions:
    return "Multiple solutions";
  case SolveStatus::InvalidPuzzle:
    return "Invalid puzzle";
  case SolveStatus::TimedOut:
    return "Timed out";
  case SolveStatus::Cancelled:
    return "Cancelled";
  }
  return "?";
}

enum class StopReason {
  None,
  Cancelled,
  TimedOut
};

struct RunContext {
  SolveOptions opt;
  SolveResult res;
  StopReason stop = StopReason::None;
  unsigned ticks = 0;
  chrono::steady_clock::time_point startTime;

  double elapsedMs() const {
    return chrono::duration<double, milli>(chrono::steady_clock::now() - startTime).count();
  }

  bool shouldStop() {
    if (stop != StopReason::None) return true;
    if (opt.cancel && opt.cancel->load(memory_order_relaxed)) {
      stop = StopReason::Cancelled;
      return true;
    }
    if (opt.timeLimitMs > 0 && (++ticks % 256) == 0 && elapsedMs() > opt.timeLimitMs) {
      stop = StopReason::TimedOut;
      return true;
    }
    return false;
  }

  bool onSolution(const Board &b) {
    res.solutionsFound++;
    if (res.solutionsFound == 1) res.solution = b;
    addEvent(EventType::SolutionFound);
    return res.solutionsFound >= opt.solutionLimit;
  }

  void addEvent(EventType type, int r = -1, int c = -1, int val = 0, int depth = 0, int mask = 0, PlacementReason why = PlacementReason::Guess) {
    if (!opt.recordEvents) return;
    if (res.events.size() >= opt.maxEvents) {
      res.eventsTruncated = true;
      return;
    }
    res.events.push_back({type, r, c, val, depth, mask, why});
  }
};

bool canPlaceBasic(const Board &b, int r, int c, int d) {
  for (int i = 0; i < 9; i++) {
    if (b[r][i] == d || b[i][c] == d) return false;
  }
  int br = (r / 3) * 3;
  int bc = (c / 3) * 3;
  for (int dr = 0; dr < 3; dr++) {
    for (int dc = 0; dc < 3; dc++) {
      if (b[br + dr][bc + dc] == d) return false;
    }
  }
  return true;
}

bool basicSearch(Board &b, int pos, int depth, RunContext &ctx) {
  ctx.res.stats.recursiveCalls++;
  if (ctx.shouldStop()) return true;

  while (pos < 81 && b[pos / 9][pos % 9] != 0)
    pos++;
  if (pos == 81) return ctx.onSolution(b);

  if (depth > ctx.res.stats.maxDepth) ctx.res.stats.maxDepth = depth;

  int r = pos / 9;
  int c = pos % 9;
  ctx.addEvent(EventType::CellSelected, r, c, 0, depth);

  for (int d = 1; d <= 9; d++) {
    ctx.res.stats.candidateAttempts++;
    ctx.addEvent(EventType::CandidateTried, r, c, d, depth);

    if (!canPlaceBasic(b, r, c, d)) {
      ctx.res.stats.rejectedCandidates++;
      ctx.addEvent(EventType::CandidateRejected, r, c, d, depth);
      continue;
    }

    b[r][c] = d;
    ctx.res.stats.placements++;
    ctx.addEvent(EventType::NumberPlaced, r, c, d, depth);

    if (basicSearch(b, pos + 1, depth + 1, ctx)) return true;

    b[r][c] = 0;
    ctx.res.stats.backtracks++;
    ctx.addEvent(EventType::NumberRemoved, r, c, d, depth);
  }

  ctx.addEvent(EventType::BranchFailed, r, c, 0, depth);
  return false;
}

struct MaskBoard {
  Board b{};
  int rowMask[9]{};
  int colMask[9]{};
  int boxMask[9]{};

  void init(const Board &puzzle) {
    b = puzzle;
    for (int r = 0; r < 9; r++) {
      for (int c = 0; c < 9; c++) {
        if (b[r][c] != 0) {
          int bit = bitOf(b[r][c]);
          rowMask[r] |= bit;
          colMask[c] |= bit;
          boxMask[boxOf(r, c)] |= bit;
        }
      }
    }
  }

  void place(int r, int c, int d) {
    int bit = bitOf(d);
    b[r][c] = d;
    rowMask[r] |= bit;
    colMask[c] |= bit;
    boxMask[boxOf(r, c)] |= bit;
  }

  void remove(int r, int c, int d) {
    int bit = bitOf(d);
    b[r][c] = 0;
    rowMask[r] &= ~bit;
    colMask[c] &= ~bit;
    boxMask[boxOf(r, c)] &= ~bit;
  }
};

bool mrvSearch(MaskBoard &mb, int depth, RunContext &ctx) {
  ctx.res.stats.recursiveCalls++;
  if (ctx.shouldStop()) return true;

  int bestR = -1, bestC = -1;
  int bestCount = 10, bestMask = 0;

  for (int r = 0; r < 9 && bestCount > 0; r++) {
    for (int c = 0; c < 9; c++) {
      if (mb.b[r][c] != 0) continue;
      int mask = ALL_DIGITS & ~(mb.rowMask[r] | mb.colMask[c] | mb.boxMask[boxOf(r, c)]);
      int n = countBits(mask);
      if (n < bestCount) {
        bestCount = n;
        bestR = r;
        bestC = c;
        bestMask = mask;
        if (n == 0) break;
      }
    }
  }

  if (bestR == -1) return ctx.onSolution(mb.b);
  if (depth > ctx.res.stats.maxDepth) ctx.res.stats.maxDepth = depth;

  ctx.addEvent(EventType::CellSelected, bestR, bestC, 0, depth, bestMask);
  ctx.addEvent(EventType::CandidatesUpdated, bestR, bestC, 0, depth, bestMask);

  if (bestCount == 0) {
    ctx.addEvent(EventType::BranchFailed, bestR, bestC, 0, depth);
    return false;
  }

  for (int d = 1; d <= 9; d++) {
    if (!(bestMask & bitOf(d))) continue;

    ctx.res.stats.candidateAttempts++;
    ctx.addEvent(EventType::CandidateTried, bestR, bestC, d, depth);

    mb.place(bestR, bestC, d);
    ctx.res.stats.placements++;
    ctx.addEvent(EventType::NumberPlaced, bestR, bestC, d, depth);

    if (mrvSearch(mb, depth + 1, ctx)) return true;

    mb.remove(bestR, bestC, d);
    ctx.res.stats.backtracks++;
    ctx.addEvent(EventType::NumberRemoved, bestR, bestC, d, depth);
  }

  ctx.addEvent(EventType::BranchFailed, bestR, bestC, 0, depth);
  return false;
}

struct PropState {
  Board b{};
  int cand[9][9]{};
};

bool assignCell(PropState &st, int r, int c, int d, PlacementReason why, int depth, vector<int> &placedStack, RunContext &ctx) {
  st.b[r][c] = d;
  st.cand[r][c] = 0;
  placedStack.push_back(r * 9 + c);

  ctx.res.stats.placements++;
  if (why != PlacementReason::Guess) ctx.res.stats.forcedPlacements++;
  ctx.addEvent(EventType::NumberPlaced, r, c, d, depth, 0, why);

  int bit = bitOf(d);
  bool ok = true;

  for (int i = 0; i < 9; i++) {
    if (st.b[r][i] == 0) {
      st.cand[r][i] &= ~bit;
      if (st.cand[r][i] == 0) ok = false;
    }
    if (st.b[i][c] == 0) {
      st.cand[i][c] &= ~bit;
      if (st.cand[i][c] == 0) ok = false;
    }
  }

  int br = (r / 3) * 3;
  int bc = (c / 3) * 3;
  for (int dr = 0; dr < 3; dr++) {
    for (int dc = 0; dc < 3; dc++) {
      int rr = br + dr, cc = bc + dc;
      if (st.b[rr][cc] == 0) {
        st.cand[rr][cc] &= ~bit;
        if (st.cand[rr][cc] == 0) ok = false;
      }
    }
  }
  return ok;
}

bool checkUnitHiddenSingles(PropState &st, const int cells[9][2], int depth, vector<int> &placedStack, RunContext &ctx, bool &changed) {
  for (int d = 1; d <= 9; d++) {
    int bit = bitOf(d);
    bool exists = false;
    int count = 0;
    int targetR = -1, targetC = -1;

    for (int k = 0; k < 9; k++) {
      int r = cells[k][0], c = cells[k][1];
      if (st.b[r][c] == d) {
        exists = true;
        break;
      }
      if (st.cand[r][c] & bit) {
        count++;
        targetR = r;
        targetC = c;
      }
    }

    if (exists) continue;
    if (count == 0) return false;
    if (count == 1) {
      if (!assignCell(st, targetR, targetC, d, PlacementReason::HiddenSingle, depth, placedStack, ctx)) {
        return false;
      }
      changed = true;
    }
  }
  return true;
}

bool propagate(PropState &st, int depth, vector<int> &placedStack, RunContext &ctx) {
  bool changed = true;
  while (changed) {
    changed = false;

    for (int r = 0; r < 9; r++) {
      for (int c = 0; c < 9; c++) {
        if (st.b[r][c] != 0) continue;
        if (st.cand[r][c] == 0) return false;
        if (countBits(st.cand[r][c]) == 1) {
          int d = firstDigit(st.cand[r][c]);
          if (!assignCell(st, r, c, d, PlacementReason::NakedSingle, depth, placedStack, ctx)) {
            return false;
          }
          changed = true;
        }
      }
    }

    int unit[9][2];
    for (int i = 0; i < 9; i++) {
      for (int k = 0; k < 9; k++) {
        unit[k][0] = i;
        unit[k][1] = k;
      }
      if (!checkUnitHiddenSingles(st, unit, depth, placedStack, ctx, changed)) return false;

      for (int k = 0; k < 9; k++) {
        unit[k][0] = k;
        unit[k][1] = i;
      }
      if (!checkUnitHiddenSingles(st, unit, depth, placedStack, ctx, changed)) return false;

      int br = (i / 3) * 3, bc = (i % 3) * 3;
      for (int k = 0; k < 9; k++) {
        unit[k][0] = br + k / 3;
        unit[k][1] = bc + k % 3;
      }
      if (!checkUnitHiddenSingles(st, unit, depth, placedStack, ctx, changed)) return false;
    }
  }
  return true;
}

bool propSearch(PropState &st, int depth, vector<int> &placedStack, RunContext &ctx) {
  ctx.res.stats.recursiveCalls++;
  if (ctx.shouldStop()) return true;
  if (depth > ctx.res.stats.maxDepth) ctx.res.stats.maxDepth = depth;

  if (!propagate(st, depth, placedStack, ctx)) {
    ctx.addEvent(EventType::BranchFailed, -1, -1, 0, depth);
    return false;
  }

  int bestR = -1, bestC = -1, bestCount = 10;
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (st.b[r][c] != 0) continue;
      int n = countBits(st.cand[r][c]);
      if (n < bestCount) {
        bestCount = n;
        bestR = r;
        bestC = c;
      }
    }
  }

  if (bestR == -1) return ctx.onSolution(st.b);

  int mask = st.cand[bestR][bestC];
  ctx.addEvent(EventType::CellSelected, bestR, bestC, 0, depth, mask);
  ctx.addEvent(EventType::CandidatesUpdated, bestR, bestC, 0, depth, mask);

  for (int d = 1; d <= 9; d++) {
    if (!(mask & bitOf(d))) continue;

    ctx.res.stats.candidateAttempts++;
    ctx.addEvent(EventType::CandidateTried, bestR, bestC, d, depth);

    PropState saved = st;
    size_t mark = placedStack.size();

    bool ok = assignCell(st, bestR, bestC, d, PlacementReason::Guess, depth, placedStack, ctx);
    if (!ok) ctx.res.stats.rejectedCandidates++;
    if (ok && propSearch(st, depth + 1, placedStack, ctx)) return true;

    ctx.res.stats.backtracks++;
    while (placedStack.size() > mark) {
      int idx = placedStack.back();
      placedStack.pop_back();
      ctx.addEvent(EventType::NumberRemoved, idx / 9, idx % 9, st.b[idx / 9][idx % 9], depth);
    }
    st = saved;
  }

  ctx.addEvent(EventType::BranchFailed, bestR, bestC, 0, depth);
  return false;
}

SolveResult solveSudoku(const Board &puzzle, Algorithm algo, const SolveOptions &opt) {
  RunContext ctx;
  ctx.opt = opt;

  string err = validatePuzzle(puzzle);
  if (!err.empty()) {
    ctx.res.status = SolveStatus::InvalidPuzzle;
    ctx.res.message = err;
    return ctx.res;
  }

  ctx.startTime = chrono::steady_clock::now();

  if (algo == Algorithm::Basic) {
    Board work = puzzle;
    basicSearch(work, 0, 0, ctx);
  } else if (algo == Algorithm::MRV) {
    MaskBoard mb;
    mb.init(puzzle);
    mrvSearch(mb, 0, ctx);
  } else {
    PropState st;
    st.b = puzzle;
    auto initial = computeCandidates(puzzle);
    for (int i = 0; i < 81; i++)
      st.cand[i / 9][i % 9] = initial[i];
    vector<int> placedStack;
    propSearch(st, 0, placedStack, ctx);
  }

  ctx.res.timeMs = ctx.elapsedMs();
  ctx.addEvent(EventType::Finished);

  if (ctx.stop == StopReason::Cancelled)
    ctx.res.status = SolveStatus::Cancelled;
  else if (ctx.stop == StopReason::TimedOut)
    ctx.res.status = SolveStatus::TimedOut;
  else if (ctx.res.solutionsFound == 0)
    ctx.res.status = SolveStatus::NoSolution;
  else if (ctx.res.solutionsFound == 1)
    ctx.res.status = SolveStatus::Solved;
  else
    ctx.res.status = SolveStatus::MultipleSolutions;

  return ctx.res;
}

BenchRow benchmarkAlgorithm(Algorithm algo, const Board &puzzle, int runs, double timeLimitMs, const atomic<bool> *cancel) {
  BenchRow row;
  row.algorithm = algorithmName(algo);

  SolveOptions opt;
  opt.solutionLimit = 1;
  opt.recordEvents = false;
  opt.timeLimitMs = timeLimitMs;
  opt.cancel = cancel;

  SolveResult warm = solveSudoku(puzzle, algo, opt);
  row.status = warm.status;
  row.stats = warm.stats;

  if (warm.status == SolveStatus::TimedOut) {
    row.timedOut = true;
    row.medianMs = warm.timeMs;
    return row;
  }
  if (warm.status != SolveStatus::Solved) {
    row.medianMs = warm.timeMs;
    row.runs = 1;
    return row;
  }

  vector<double> times;
  SolveResult last = warm;
  for (int i = 0; i < runs; i++) {
    last = solveSudoku(puzzle, algo, opt);
    if (last.status != SolveStatus::Solved) break;
    times.push_back(last.timeMs);
  }
  if (times.empty()) times.push_back(warm.timeMs);

  sort(times.begin(), times.end());
  row.medianMs = times[times.size() / 2];
  row.runs = static_cast<int>(times.size());
  row.status = last.status;
  row.stats = last.stats;
  row.correct = isValidSolution(warm.solution, puzzle);
  return row;
}
