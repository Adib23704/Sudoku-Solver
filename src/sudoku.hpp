#pragma once
#include <array>
#include <string>
#include <vector>

using namespace std;

using Board = array<array<int, 9>, 9>;

constexpr int ALL_DIGITS = 0x1FF;

inline int boxOf(int r, int c) {
  return (r / 3) * 3 + (c / 3);
}
inline int bitOf(int d) {
  return 1 << (d - 1);
}

int countBits(int mask);
int firstDigit(int mask);

Board makeEmptyBoard();
int countEmptyCells(const Board &b);

bool parseBoardText(const string &text, Board &out, string &err);
bool loadPuzzleFromFile(const string &path, Board &out, string &err);

string validatePuzzle(const Board &b);

bool isValidSolution(const Board &sol, const Board &puzzle);

array<int, 81> computeCandidates(const Board &b);
