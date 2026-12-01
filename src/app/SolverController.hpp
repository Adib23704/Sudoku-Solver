#pragma once
#include <QFutureWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <atomic>
#include <vector>

#include "replay.hpp"
#include "solvers.hpp"
#include "sudoku.hpp"

using namespace std;

class SolverController : public QObject {
  Q_OBJECT

  Q_PROPERTY(int boardSize READ boardSize NOTIFY boardSizeChanged)
  Q_PROPERTY(int boxSize READ boxSize NOTIFY boardSizeChanged)

  Q_PROPERTY(QVariantList cells READ cells NOTIFY viewChanged)
  Q_PROPERTY(QVariantList givens READ givens NOTIFY viewChanged)

  Q_PROPERTY(int activeRow READ activeRow NOTIFY viewChanged)
  Q_PROPERTY(int activeCol READ activeCol NOTIFY viewChanged)
  Q_PROPERTY(int activeKind READ activeKind NOTIFY viewChanged)
  Q_PROPERTY(int activeValue READ activeValue NOTIFY viewChanged)
  Q_PROPERTY(int activeTick READ activeTick NOTIFY viewChanged)
  Q_PROPERTY(bool hintActive READ hintActive NOTIFY viewChanged)
  Q_PROPERTY(QString action READ action NOTIFY viewChanged)

  Q_PROPERTY(QVariantMap liveStats READ liveStats NOTIFY viewChanged)
  Q_PROPERTY(bool hasReplay READ hasReplay NOTIFY viewChanged)
  Q_PROPERTY(int eventIndex READ eventIndex NOTIFY viewChanged)
  Q_PROPERTY(int eventCount READ eventCount NOTIFY viewChanged)

  Q_PROPERTY(QStringList puzzleNames READ puzzleNames NOTIFY puzzleListChanged)
  Q_PROPERTY(QStringList speedLabels READ speedLabels CONSTANT)
  Q_PROPERTY(int speedIndex READ speedIndex WRITE setSpeedIndex NOTIFY speedChanged)
  Q_PROPERTY(QStringList difficultyLabels READ difficultyLabels CONSTANT)
  Q_PROPERTY(int difficultyIndex READ difficultyIndex WRITE setDifficultyIndex NOTIFY difficultyChanged)

  Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
  Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
  Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
  Q_PROPERTY(QString message READ message NOTIFY messageChanged)
  Q_PROPERTY(QString currentPuzzle READ currentPuzzle NOTIFY puzzleChanged)

  Q_PROPERTY(QVariantMap result READ result NOTIFY resultChanged)
  Q_PROPERTY(QVariantList comparison READ comparison NOTIFY comparisonChanged)

public:
  explicit SolverController(QObject *parent = nullptr);

  int boardSize() const { return currentSize; }
  int boxSize() const { return currentSize == 16 ? 4 : 3; }

  QVariantList cells() const { return cellList; }
  QVariantList givens() const { return givenList; }
  int activeRow() const { return aRow; }
  int activeCol() const { return aCol; }
  int activeKind() const { return aKind; }
  int activeValue() const { return aValue; }
  int activeTick() const { return aTick; }
  bool hintActive() const { return hintShown; }
  QString action() const { return actionText; }
  QVariantMap liveStats() const { return live; }
  bool hasReplay() const { return replayLoaded; }
  int eventIndex() const { return replay.position(); }
  int eventCount() const { return replay.size(); }

  QStringList puzzleNames() const { return currentSize == 16 ? puzzles16 : puzzles9; }
  QStringList speedLabels() const;
  int speedIndex() const { return speed; }
  void setSpeedIndex(int s);
  QStringList difficultyLabels() const;
  int difficultyIndex() const { return diffIndex; }
  void setDifficultyIndex(int d);

  bool busy() const { return isBusy; }
  QString busyText() const { return busyMsg; }
  bool playing() const { return timer.isActive(); }
  QString message() const { return msg; }
  QString currentPuzzle() const { return puzzleName; }
  QVariantMap result() const { return resultMap; }
  QVariantList comparison() const { return comparisonList; }

public slots:
  void setBoardSize(int sz);
  void loadPuzzle(const QString &name);
  void clearBoard();
  void setCell(int index, int digit);
  void validate();
  void hint();
  void generate();

  void solve();
  void cancel();
  void play();
  void pause();
  void stepForward();
  void stepBack();
  void restart();
  void seek(int position);
  void backToEditor();

  void runComparison(int runs, int timeLimitSeconds);

signals:
  void boardSizeChanged();
  void puzzleListChanged();
  void viewChanged();
  void speedChanged();
  void difficultyChanged();
  void busyChanged();
  void playingChanged();
  void messageChanged();
  void puzzleChanged();
  void resultChanged();
  void comparisonChanged();

private:
  void setMessage(const QString &m);
  void setBusy(bool b, const QString &text = QString());
  void clearHint();
  void refresh(bool newEvent);
  void tick();
  void finishSolve();
  void finishGenerate();
  void finishComparison();
  QString describe(const SolverEvent &e) const;

  int currentSize = 9;
  Board startBoard{};
  Board finalSolution{};
  bool haveSolution = false;
  bool resultTruncated = false;
  bool hintShown = false;

  EventReplay replay;
  bool replayLoaded = false;

  QStringList puzzles9;
  QStringList puzzles16;
  QString puzzleName;
  int speed = 1;
  int diffIndex = 1;
  double budget = 0;

  bool isBusy = false;
  QString busyMsg;
  QString msg;
  QTimer timer;
  atomic<bool> cancelFlag{false};

  QVariantList cellList, givenList;
  QVariantMap live, resultMap;
  QVariantList comparisonList;
  int aRow = -1, aCol = -1, aKind = 0, aValue = 0, aTick = 0;
  QString actionText;

  QFutureWatcher<SolveResult> solveWatcher;
  QFutureWatcher<GeneratedPuzzle> genWatcher;
  QFutureWatcher<vector<BenchRow>> benchWatcher;
};
