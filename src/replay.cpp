#include "replay.hpp"

using namespace std;

void EventReplay::apply(ReplayState &st, const SolverEvent &e) const {
  switch (e.type) {
  case EventType::CandidateTried:
    st.tried++;
    break;
  case EventType::CandidateRejected:
    st.rejected++;
    break;
  case EventType::NumberPlaced:
    st.board[e.row][e.col] = e.value;
    st.placed++;
    if (e.reason == PlacementReason::Guess) {
      st.path.push_back({e.row, e.col, e.value});
    } else {
      st.forced++;
    }
    st.depth = static_cast<int>(st.path.size());
    break;
  case EventType::NumberRemoved:
    st.board[e.row][e.col] = 0;
    if (!st.path.empty() && st.path.back().row == e.row && st.path.back().col == e.col) {
      st.path.pop_back();
      st.backtracks++;
    }
    st.depth = static_cast<int>(st.path.size());
    break;
  case EventType::BranchFailed:
    if (static_cast<int>(st.failsAtDepth.size()) <= e.depth) {
      st.failsAtDepth.resize(e.depth + 1, 0);
    }
    st.failsAtDepth[e.depth]++;
    break;
  default:
    break;
  }
}

void EventReplay::load(const Board &start, const vector<SolverEvent> &evs) {
  events = evs;
  snapshots.clear();

  ReplayState st;
  st.board = start;
  snapshots.push_back(st);

  for (size_t i = 0; i < events.size(); i++) {
    apply(st, events[i]);
    if ((i + 1) % SNAP_EVERY == 0) snapshots.push_back(st);
  }

  current = snapshots[0];
  pos = 0;
}

const SolverEvent *EventReplay::lastEvent() const {
  if (pos == 0) return nullptr;
  return &events[pos - 1];
}

void EventReplay::seek(int newPos) {
  if (newPos < 0) newPos = 0;
  if (newPos > static_cast<int>(events.size())) newPos = static_cast<int>(events.size());
  if (snapshots.empty()) return;

  if (newPos < pos || newPos - pos > SNAP_EVERY) {
    int k = newPos / SNAP_EVERY;
    current = snapshots[k];
    pos = k * SNAP_EVERY;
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
