#pragma once
#include <vector>

#include "solvers.hpp"
#include "sudoku.hpp"

using namespace std;

struct ReplayState {
  Board board{};
  vector<int> guessCells;
  long long tried = 0;
  long long rejected = 0;
  long long placed = 0;
  long long forced = 0;
  long long backtracks = 0;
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
  void apply(ReplayState &st, const SolverEvent &e) const;

  Board startBoard{};
  vector<SolverEvent> events;
  ReplayState current;
  int pos = 0;
};
