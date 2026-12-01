#pragma once
#include <atomic>
#include <string>
#include <vector>

#include "sudoku.hpp"

using namespace std;

enum class Algorithm {
  Basic = 0,
  MRV = 1,
  Propagation = 2
};

string algorithmName(Algorithm algo);

enum class SolveStatus {
  Solved,
  NoSolution,
  MultipleSolutions,
  InvalidPuzzle,
  TimedOut,
  Cancelled
};

string statusName(SolveStatus status);

enum class Difficulty {
  Easy = 0,
  Medium = 1,
  Hard = 2,
  Extreme = 3
};

string difficultyName(Difficulty diff);

enum class EventType {
  CellSelected,
  CandidatesUpdated,
  CandidateTried,
  CandidateRejected,
  NumberPlaced,
  NumberRemoved,
  BranchFailed,
  SolutionFound,
  Finished
};

enum class PlacementReason {
  Guess,
  NakedSingle,
  HiddenSingle
};

struct SolverEvent {
  EventType type = EventType::Finished;
  int row = -1;
  int col = -1;
  int value = 0;
  int depth = 0;
  int candidateMask = 0;
  PlacementReason reason = PlacementReason::Guess;
};

struct SolverStats {
  long long recursiveCalls = 0;
  long long candidateAttempts = 0;
  long long rejectedCandidates = 0;
  long long placements = 0;
  long long forcedPlacements = 0;
  long long backtracks = 0;
  int maxDepth = 0;
};

struct SolveOptions {
  int solutionLimit = 1;
  bool recordEvents = false;
  size_t maxEvents = 250000;
  double timeLimitMs = 0;
  const atomic<bool> *cancel = nullptr;
};

struct SolveResult {
  SolveStatus status = SolveStatus::NoSolution;
  Board solution{};
  int solutionsFound = 0;
  SolverStats stats;
  double timeMs = 0;
  string message;
  vector<SolverEvent> events;
  bool eventsTruncated = false;
};

struct BenchRow {
  string algorithm;
  SolveStatus status = SolveStatus::NoSolution;
  SolverStats stats;
  double medianMs = 0;
  int runs = 0;
  bool timedOut = false;
  bool correct = false;
};

struct PuzzleRating {
  Difficulty difficulty = Difficulty::Easy;
  string label;
  int clues = 0;
  long long recursiveCalls = 0;
  long long backtracks = 0;
  long long forcedPlacements = 0;
};

struct GeneratedPuzzle {
  bool ok = false;
  Board puzzle;
  PuzzleRating rating;
  string message;
};

struct HintResult {
  bool available = false;
  int row = -1;
  int col = -1;
  int value = 0;
  PlacementReason reason = PlacementReason::Guess;
  int candidateCount = 0;
  string message;
};

SolveResult solveSudoku(const Board &puzzle, Algorithm algo, const SolveOptions &opt);

BenchRow benchmarkAlgorithm(Algorithm algo, const Board &puzzle, int runs, double timeLimitMs, const atomic<bool> *cancel = nullptr);

PuzzleRating ratePuzzleDifficulty(const Board &puzzle, const SolverStats &stats);
GeneratedPuzzle generatePuzzle(int size, Difficulty target, const atomic<bool> *cancel = nullptr);
HintResult computeHint(const Board &puzzle);
