#include "replay.hpp"

using namespace std;

void EventReplay::apply(ReplayState &st, const SolverEvent &e) const {
  int n = st.board.size;
  switch (e.type) {
  case EventType::CandidateTried:
    st.tried++;
    break;
  case EventType::CandidateRejected:
    st.rejected++;
    break;
  case EventType::NumberPlaced:
    st.board.at(e.row, e.col) = e.value;
    st.placed++;
    if (e.reason == PlacementReason::Guess) {
      st.guessCells.push_back(e.row * n + e.col);
    } else {
      st.forced++;
    }
    break;
  case EventType::NumberRemoved:
    st.board.at(e.row, e.col) = 0;
    if (!st.guessCells.empty() && st.guessCells.back() == e.row * n + e.col) {
      st.guessCells.pop_back();
      st.backtracks++;
    }
    break;
  default:
    break;
  }
}

void EventReplay::load(const Board &start, const vector<SolverEvent> &evs) {
  startBoard = start;
  events = evs;
  current = ReplayState{};
  current.board = startBoard;
  pos = 0;
}

const SolverEvent *EventReplay::lastEvent() const {
  if (pos == 0) return nullptr;
  return &events[pos - 1];
}

void EventReplay::seek(int newPos) {
  if (newPos < 0) newPos = 0;
  if (newPos > static_cast<int>(events.size())) newPos = static_cast<int>(events.size());

  if (newPos < pos) {
    current = ReplayState{};
    current.board = startBoard;
    pos = 0;
  }
  while (pos < newPos) {
    apply(current, events[pos]);
    pos++;
  }
}

bool EventReplay::stepForward() {
  if (pos >= static_cast<int>(events.size())) return false;
  seek(pos + 1);
  return true;
}

bool EventReplay::stepBack() {
  if (pos <= 0) return false;
  seek(pos - 1);
  return true;
}
