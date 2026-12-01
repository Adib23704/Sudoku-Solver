#pragma once
#include <array>
#include <string>
#include <vector>

using namespace std;

constexpr int MAX_GRID = 16;
constexpr int MAX_CELLS = 256;

struct Board {
  int size = 9;
  int box = 3;
  array<int, MAX_CELLS> cells{};

  int totalCells() const { return size * size; }
  int allDigitsMask() const { return (1 << size) - 1; }
  int boxOf(int r, int c) const { return (r / box) * box + (c / box); }
  int at(int r, int c) const { return cells[r * size + c]; }
  int &at(int r, int c) { return cells[r * size + c]; }
};

inline int bitOf(int d) {
  return 1 << (d - 1);
}

int countBits(int mask);
int firstDigit(int mask, int maxDigits = MAX_GRID);
string digitText(int d);

Board makeEmptyBoard(int size = 9);
int countEmptyCells(const Board &b);

bool parseBoardText(const string &text, Board &out, string &err);
bool loadPuzzleFromFile(const string &path, Board &out, string &err);

string validatePuzzle(const Board &b);

bool isValidSolution(const Board &sol, const Board &puzzle);

array<int, MAX_CELLS> computeCandidates(const Board &b);
