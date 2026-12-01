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

int firstDigit(int mask, int maxDigits) {
  for (int d = 1; d <= maxDigits; d++) {
    if (mask & bitOf(d)) return d;
  }
  return 0;
}

string digitText(int d) {
  if (d >= 1 && d <= 9) return to_string(d);
  if (d >= 10 && d <= 16) return string(1, static_cast<char>('A' + (d - 10)));
  return ".";
}

Board makeEmptyBoard(int size) {
  Board b;
  b.size = (size == 16) ? 16 : 9;
  b.box = (b.size == 16) ? 4 : 3;
  b.cells.fill(0);
  return b;
}

int countEmptyCells(const Board &b) {
  int empty = 0;
  int total = b.totalCells();
  for (int i = 0; i < total; i++) {
    if (b.cells[i] == 0) empty++;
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
      } else if (ch >= 'A' && ch <= 'G') {
        vals.push_back(10 + (ch - 'A'));
      } else if (ch >= 'a' && ch <= 'g') {
        vals.push_back(10 + (ch - 'a'));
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

  if (vals.size() != 81 && vals.size() != 256) {
    err = "Expected 81 or 256 cells, got " + to_string(vals.size());
    return false;
  }

  out = makeEmptyBoard(vals.size() == 256 ? 16 : 9);
  for (int i = 0; i < out.totalCells(); i++) {
    if (vals[i] > out.size) {
      err = "Digit " + digitText(vals[i]) + " is out of range for a " + to_string(out.size) + "x" + to_string(out.size) + " grid";
      return false;
    }
    out.cells[i] = vals[i];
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
  if ((b.size != 9 && b.size != 16) || b.box * b.box != b.size) {
    return "Unsupported board dimensions";
  }

  int rowMask[MAX_GRID]{}, colMask[MAX_GRID]{}, boxMask[MAX_GRID]{};

  for (int r = 0; r < b.size; r++) {
    for (int c = 0; c < b.size; c++) {
      int d = b.at(r, c);
      if (d < 0 || d > b.size) {
        return "Invalid symbol at R" + to_string(r + 1) + "C" + to_string(c + 1);
      }
      if (d == 0) continue;

      int bit = bitOf(d);
      int bx = b.boxOf(r, c);

      if (rowMask[r] & bit) return "Duplicate " + digitText(d) + " in row " + to_string(r + 1);
      if (colMask[c] & bit) return "Duplicate " + digitText(d) + " in column " + to_string(c + 1);
      if (boxMask[bx] & bit) return "Duplicate " + digitText(d) + " in box " + to_string(bx + 1);

      rowMask[r] |= bit;
      colMask[c] |= bit;
      boxMask[bx] |= bit;
    }
  }
  return "";
}

bool isValidSolution(const Board &sol, const Board &puzzle) {
  if (sol.size != puzzle.size) return false;
  int n = sol.size;

  for (int i = 0; i < sol.totalCells(); i++) {
    if (puzzle.cells[i] != 0 && puzzle.cells[i] != sol.cells[i]) return false;
  }

  int rowMask[MAX_GRID]{}, colMask[MAX_GRID]{}, boxMask[MAX_GRID]{};
  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      int d = sol.at(r, c);
      if (d < 1 || d > n) return false;
      int bit = bitOf(d);
      rowMask[r] |= bit;
      colMask[c] |= bit;
      boxMask[sol.boxOf(r, c)] |= bit;
    }
  }

  int full = sol.allDigitsMask();
  for (int i = 0; i < n; i++) {
    if (rowMask[i] != full || colMask[i] != full || boxMask[i] != full) {
      return false;
    }
  }
  return true;
}

array<int, MAX_CELLS> computeCandidates(const Board &b) {
  int n = b.size;
  int rowMask[MAX_GRID]{}, colMask[MAX_GRID]{}, boxMask[MAX_GRID]{};
  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      int d = b.at(r, c);
      if (d == 0) continue;
      int bit = bitOf(d);
      rowMask[r] |= bit;
      colMask[c] |= bit;
      boxMask[b.boxOf(r, c)] |= bit;
    }
  }

  int full = b.allDigitsMask();
  array<int, MAX_CELLS> out{};
  for (int r = 0; r < n; r++) {
    for (int c = 0; c < n; c++) {
      if (b.at(r, c) != 0) {
        out[r * n + c] = 0;
      } else {
        out[r * n + c] = full & ~(rowMask[r] | colMask[c] | boxMask[b.boxOf(r, c)]);
      }
    }
  }
  return out;
}
