#include "sudoku.hpp"

#include <fstream>
#include <sstream>

using namespace std;

int countBits(int mask) {
  int count = 0;
  while (mask > 0) {
    mask &= (mask - 1);
    count++;
  }
  return count;
}

int firstDigit(int mask) {
  for (int d = 1; d <= 9; d++) {
    if (mask & bitOf(d)) return d;
  }
  return 0;
}

Board makeEmptyBoard() {
  Board b{};
  for (int r = 0; r < 9; r++) {
    b[r].fill(0);
  }
  return b;
}

int countEmptyCells(const Board &b) {
  int empty = 0;
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (b[r][c] == 0) empty++;
    }
  }
  return empty;
}

bool parseBoardText(const string &text, Board &out, string &err) {
  istringstream in(text);
  string line;
  vector<int> vals;

  while (getline(in, line)) {
    size_t start = line.find_first_not_of(" \t\r");
    if (start == string::npos || line[start] == '#') continue;

    for (char ch : line) {
      if (ch >= '0' && ch <= '9') {
        vals.push_back(ch - '0');
      } else if (ch == '.' || ch == '_') {
        vals.push_back(0);
      } else if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '|' || ch == '-' || ch == '+') {
        continue;
      } else {
        err = string("Unexpected character '") + ch + "' in puzzle file";
        return false;
      }
    }
  }

  if (vals.size() != 81) {
    err = "Expected 81 cells, got " + to_string(vals.size());
    return false;
  }

  for (int i = 0; i < 81; i++) {
    out[i / 9][i % 9] = vals[i];
  }
  return true;
}

bool loadPuzzleFromFile(const string &path, Board &out, string &err) {
  ifstream file(path);
  if (!file.is_open()) {
    err = "Could not open file: " + path;
    return false;
  }
  stringstream ss;
  ss << file.rdbuf();
  return parseBoardText(ss.str(), out, err);
}

string validatePuzzle(const Board &b) {
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (b[r][c] < 0 || b[r][c] > 9) {
        return "Invalid number at R" + to_string(r + 1) + "C" + to_string(c + 1);
      }
    }
  }

  static const char *boxNames[9] = {"top-left", "top-middle", "top-right", "middle-left", "center", "middle-right", "bottom-left", "bottom-middle", "bottom-right"};

  int rowMask[9] = {0}, colMask[9] = {0}, boxMask[9] = {0};

  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      int d = b[r][c];
      if (d == 0) continue;

      int bit = bitOf(d);
      int bx = boxOf(r, c);

      if (rowMask[r] & bit) return "Duplicate " + to_string(d) + " in row " + to_string(r + 1);
      if (colMask[c] & bit) return "Duplicate " + to_string(d) + " in column " + to_string(c + 1);
      if (boxMask[bx] & bit) return "Duplicate " + to_string(d) + " in " + boxNames[bx] + " box";

      rowMask[r] |= bit;
      colMask[c] |= bit;
      boxMask[bx] |= bit;
    }
  }
  return "";
}

bool isValidSolution(const Board &sol, const Board &puzzle) {
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (puzzle[r][c] != 0 && puzzle[r][c] != sol[r][c]) return false;
    }
  }

  int rowMask[9] = {0}, colMask[9] = {0}, boxMask[9] = {0};
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      int d = sol[r][c];
      if (d < 1 || d > 9) return false;
      int bit = bitOf(d);
      rowMask[r] |= bit;
      colMask[c] |= bit;
      boxMask[boxOf(r, c)] |= bit;
    }
  }

  for (int i = 0; i < 9; i++) {
    if (rowMask[i] != ALL_DIGITS || colMask[i] != ALL_DIGITS || boxMask[i] != ALL_DIGITS) {
      return false;
    }
  }
  return true;
}

array<int, 81> computeCandidates(const Board &b) {
  int rowMask[9] = {0}, colMask[9] = {0}, boxMask[9] = {0};
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (b[r][c] == 0) continue;
      int bit = bitOf(b[r][c]);
      rowMask[r] |= bit;
      colMask[c] |= bit;
      boxMask[boxOf(r, c)] |= bit;
    }
  }

  array<int, 81> out{};
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (b[r][c] != 0) {
        out[r * 9 + c] = 0;
      } else {
        out[r * 9 + c] = ALL_DIGITS & ~(rowMask[r] | colMask[c] | boxMask[boxOf(r, c)]);
      }
    }
  }
  return out;
}
