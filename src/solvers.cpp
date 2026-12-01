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

string difficultyName(Difficulty diff) {
  switch (diff) {
  case Difficulty::Easy:
    return "Easy";
  case Difficulty::Medium:
    return "Medium";
  case Difficulty::Hard:
    return "Hard";
  case Difficulty::Extreme:
    return "Extreme";
  }
  return "Unknown";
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
  int n = b.size;
  for (int i = 0; i < n; i++) {
    if (b.at(r, i) == d || b.at(i, c) == d) return false;
  }
  int br = (r / b.box) * b.box;
  int bc = (c / b.box) * b.box;
  for (int dr = 0; dr < b.box; dr++) {
    for (int dc = 0; dc < b.box; dc++) {
      if (b.at(br + dr, bc + dc) == d) return false;
    }
  }
  return true;
}

bool basicSearch(Board &b, int pos, int depth, RunContext &ctx) {
  ctx.res.stats.recursiveCalls++;
  if (ctx.shouldStop()) return true;

  int n = b.size;
  int total = b.totalCells();
  while (pos < total && b.cells[pos] != 0)
    pos++;
  if (pos == total) return ctx.onSolution(b);

  if (depth > ctx.res.stats.maxDepth) ctx.res.stats.maxDepth = depth;

  int r = pos / n;
  int c = pos % n;
  ctx.addEvent(EventType::CellSelected, r, c, 0, depth);

  for (int d = 1; d <= n; d++) {
    ctx.res.stats.candidateAttempts++;
    ctx.addEvent(EventType::CandidateTried, r, c, d, depth);

    if (!canPlaceBasic(b, r, c, d)) {
      ctx.res.stats.rejectedCandidates++;
      ctx.addEvent(EventType::CandidateRejected, r, c, d, depth);
      continue;
    }

    b.at(r, c) = d;
    ctx.res.stats.placements++;
    ctx.addEvent(EventType::NumberPlaced, r, c, d, depth);

    if (basicSearch(b, pos + 1, depth + 1, ctx)) return true;

    b.at(r, c) = 0;
    ctx.res.stats.backtracks++;
    ctx.addEvent(EventType::NumberRemoved, r, c, d, depth);
  }

  ctx.addEvent(EventType::BranchFailed, r, c, 0, depth);
  return false;
}

struct MaskBoard {
  Board b;
  int rowMask[MAX_GRID]{};
  int colMask[MAX_GRID]{};
  int boxMask[MAX_GRID]{};

  void init(const Board &puzzle) {
    b = puzzle;
    int n = b.size;
    for (int r = 0; r < n; r++) {
      for (int c = 0; c < n; c++) {
        int d = b.at(r, c);
        if (d != 0) {
          int bit = bitOf(d);
          rowMask[r] |= bit;
          colMask[c] |= bit;
          boxMask[b.boxOf(r, c)] |= bit;
        }
      }
    }
  }

  void place(int r, int c, int d) {
    int bit = bitOf(d);
    b.at(r, c) = d;
    rowMask[r] |= bit;
    colMask[c] |= bit;
    boxMask[b.boxOf(r, c)] |= bit;
  }

  void remove(int r, int c, int d) {
    int bit = bitOf(d);
    b.at(r, c) = 0;
    rowMask[r] &= ~bit;
    colMask[c] &= ~bit;
    boxMask[b.boxOf(r, c)] &= ~bit;
  }
};

bool mrvSearch(MaskBoard &mb, int depth, RunContext &ctx) {
  ctx.res.stats.recursiveCalls++;
  if (ctx.shouldStop()) return true;

  int n = mb.b.size;
  int full = mb.b.allDigitsMask();
  int bestR = -1, bestC = -1;
  int bestCount = n + 1, bestMask = 0;

  for (int r = 0; r < n && bestCount > 0; r++) {
    for (int c = 0; c < n; c++) {
      if (mb.b.at(r, c) != 0) continue;
      int mask = full & ~(mb.rowMask[r] | mb.colMask[c] | mb.boxMask[mb.b.boxOf(r, c)]);
      int cnt = countBits(mask);
      if (cnt < bestCount) {
        bestCount = cnt;
        bestR = r;
        bestC = c;
        bestMask = mask;
        if (cnt == 0) break;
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

  for (int d = 1; d <= n; d++) {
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
  Board b;
  int cand[MAX_CELLS]{};

  int &candAt(int r, int c) { return cand[r * b.size + c]; }
  int candAt(int r, int c) const { return cand[r * b.size + c]; }
};

bool assignCell(PropState &st, int r, int c, int d, PlacementReason why, int depth, vector<int> &placedStack, RunContext &ctx) {
  int n = st.b.size;
  st.b.at(r, c) = d;
  st.candAt(r, c) = 0;
  placedStack.push_back(r * n + c);

  ctx.res.stats.placements++;
  if (why != PlacementReason::Guess) ctx.res.stats.forcedPlacements++;
  ctx.addEvent(EventType::NumberPlaced, r, c, d, depth, 0, why);

  int bit = bitOf(d);
  bool ok = true;

  for (int i = 0; i < n; i++) {
    if (st.b.at(r, i) == 0) {
      int &m = st.candAt(r, i);
      m &= ~bit;
      if (m == 0) ok = false;
    }
    if (st.b.at(i, c) == 0) {
      int &m = st.candAt(i, c);
      m &= ~bit;
      if (m == 0) ok = false;
    }
  }

  int br = (r / st.b.box) * st.b.box;
  int bc = (c / st.b.box) * st.b.box;
  for (int dr = 0; dr < st.b.box; dr++) {
    for (int dc = 0; dc < st.b.box; dc++) {
      int rr = br + dr, cc = bc + dc;
      if (st.b.at(rr, cc) == 0) {
        int &m = st.candAt(rr, cc);
        m &= ~bit;
        if (m == 0) ok = false;
      }
    }
  }
  return ok;
}

bool checkUnitHiddenSingles(PropState &st, const int cells[MAX_GRID][2], int depth, vector<int> &placedStack, RunContext &ctx, bool &changed) {
  int n = st.b.size;
  for (int d = 1; d <= n; d++) {
    int bit = bitOf(d);
    bool exists = false;
    int count = 0;
    int targetR = -1, targetC = -1;

    for (int k = 0; k < n; k++) {
      int r = cells[k][0], c = cells[k][1];
      if (st.b.at(r, c) == d) {
        exists = true;
        break;
      }
      if (st.candAt(r, c) & bit) {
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
          int d = firstDigit(m, n);
          if (!assignCell(st, r, c, d, PlacementReason::NakedSingle, depth, placedStack, ctx)) {
            return false;
          }
          changed = true;
        }
      }
    }

    int unit[MAX_GRID][2];
    for (int i = 0; i < n; i++) {
      for (int k = 0; k < n; k++) {
        unit[k][0] = i;
        unit[k][1] = k;
      }
      if (!checkUnitHiddenSingles(st, unit, depth, placedStack, ctx, changed)) return false;

      for (int k = 0; k < n; k++) {
        unit[k][0] = k;
        unit[k][1] = i;
      }
      if (!checkUnitHiddenSingles(st, unit, depth, placedStack, ctx, changed)) return false;

      int br = (i / box) * box, bc = (i % box) * box;
      for (int k = 0; k < n; k++) {
        unit[k][0] = br + k / box;
        unit[k][1] = bc + k % box;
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

  int n = st.b.size;
  int bestR = -1, bestC = -1, bestCount = n + 1;
  for (int r = 0; r < n && bestCount > 0; r++) {
    for (int c = 0; c < n; c++) {
      if (st.b.at(r, c) != 0) continue;
      int cnt = countBits(st.candAt(r, c));
      if (cnt < bestCount) {
        bestCount = cnt;
        bestR = r;
        bestC = c;
        if (cnt == 0) break;
      }
    }
  }

  if (bestR == -1) return ctx.onSolution(st.b);

  int mask = st.candAt(bestR, bestC);
  ctx.addEvent(EventType::CellSelected, bestR, bestC, 0, depth, mask);
  ctx.addEvent(EventType::CandidatesUpdated, bestR, bestC, 0, depth, mask);

  for (int d = 1; d <= n; d++) {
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
      int rr = idx / n, cc = idx % n;
      ctx.addEvent(EventType::NumberRemoved, rr, cc, st.b.at(rr, cc), depth);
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
    int total = puzzle.totalCells();
    for (int i = 0; i < total; i++)
      st.cand[i] = initial[i];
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
