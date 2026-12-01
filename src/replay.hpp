#pragma once
#include <vector>

#include "solvers.hpp"
#include "sudoku.hpp"

using namespace std;

struct GuessStep {
  int row;
  int col;
  int value;
};

struct ReplayState {
  Board board{};
  vector<GuessStep> path;
  long long tried = 0;
  long long rejected = 0;
  long long placed = 0;
  long long forced = 0;
  long long backtracks = 0;
  int depth = 0;
  vector<int> failsAtDepth;
};

class EventReplay {
public:
  void load(const Board &start, const vector<SolverEvent> &evs);

  int size() const { return static_cast<int>(events.size()); }
  int position() const { return pos; }
  const ReplayState &state() const { return current; }
  const SolverEvent *lastEvent() const;

  void seek(int newPos);
  bool stepForward();
  bool stepBack();

private:
  static constexpr int SNAP_EVERY = 256;

  void apply(ReplayState &st, const SolverEvent &e) const;

  vector<SolverEvent> events;
  vector<ReplayState> snapshots;
  ReplayState current;
  int pos = 0;
};
