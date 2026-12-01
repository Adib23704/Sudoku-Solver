#pragma once
#include <QFutureWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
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

  Q_PROPERTY(QVariantList cells READ cells NOTIFY viewChanged)
  Q_PROPERTY(QVariantList givens READ givens NOTIFY viewChanged)
  Q_PROPERTY(QVariantList candidates READ candidates NOTIFY viewChanged)

  Q_PROPERTY(int activeRow READ activeRow NOTIFY viewChanged)
  Q_PROPERTY(int activeCol READ activeCol NOTIFY viewChanged)
  Q_PROPERTY(int activeKind READ activeKind NOTIFY viewChanged)
  Q_PROPERTY(int activeValue READ activeValue NOTIFY viewChanged)
  Q_PROPERTY(int activeTick READ activeTick NOTIFY viewChanged)
  Q_PROPERTY(QString action READ action NOTIFY viewChanged)

  Q_PROPERTY(QVariantMap liveStats READ liveStats NOTIFY viewChanged)
  Q_PROPERTY(QVariantList path READ path NOTIFY viewChanged)
  Q_PROPERTY(QVariantList failsByDepth READ failsByDepth NOTIFY viewChanged)
  Q_PROPERTY(bool hasReplay READ hasReplay NOTIFY viewChanged)
  Q_PROPERTY(int eventIndex READ eventIndex NOTIFY viewChanged)
  Q_PROPERTY(int eventCount READ eventCount NOTIFY viewChanged)

  Q_PROPERTY(QStringList puzzleNames READ puzzleNames CONSTANT)
  Q_PROPERTY(QStringList algorithmNames READ algorithmNames CONSTANT)
  Q_PROPERTY(QStringList speedLabels READ speedLabels CONSTANT)
  Q_PROPERTY(int algorithm READ algorithm WRITE setAlgorithm NOTIFY algorithmChanged)
  Q_PROPERTY(int speedIndex READ speedIndex WRITE setSpeedIndex NOTIFY speedChanged)
  Q_PROPERTY(bool checkUnique READ checkUnique WRITE setCheckUnique NOTIFY checkUniqueChanged)

  Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
  Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
  Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
  Q_PROPERTY(QString message READ message NOTIFY messageChanged)
  Q_PROPERTY(QString currentPuzzle READ currentPuzzle NOTIFY puzzleChanged)

  Q_PROPERTY(QVariantMap result READ result NOTIFY resultChanged)
  Q_PROPERTY(QVariantList comparison READ comparison NOTIFY comparisonChanged)

public:
  explicit SolverController(QObject *parent = nullptr);

  QVariantList cells() const { return cellList; }
  QVariantList givens() const { return givenList; }
  QVariantList candidates() const { return candidateList; }
  int activeRow() const { return aRow; }
  int activeCol() const { return aCol; }
  int activeKind() const { return aKind; }
  int activeValue() const { return aValue; }
  int activeTick() const { return aTick; }
  QString action() const { return actionText; }
  QVariantMap liveStats() const { return live; }
  QVariantList path() const { return pathList; }
  QVariantList failsByDepth() const { return failList; }
  bool hasReplay() const { return replayLoaded; }
  int eventIndex() const { return replay.position(); }
  int eventCount() const { return replay.size(); }

  QStringList puzzleNames() const { return puzzles; }
  QStringList algorithmNames() const;
  QStringList speedLabels() const;
  int algorithm() const { return algoIndex; }
  void setAlgorithm(int a);
  int speedIndex() const { return speed; }
  void setSpeedIndex(int s);
  bool checkUnique() const { return uniqueCheck; }
  void setCheckUnique(bool u);

  bool busy() const { return isBusy; }
  QString busyText() const { return busyMsg; }
  bool playing() const { return timer.isActive(); }
  QString message() const { return msg; }
  QString currentPuzzle() const { return puzzleName; }
  QVariantMap result() const { return resultMap; }
  QVariantList comparison() const { return comparisonList; }

public slots:
  void loadPuzzle(const QString &name);
  void loadPuzzleFile(const QUrl &fileUrl);
  void clearBoard();
  void setCell(int index, int digit);
  void validate();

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
  QString exportCsv();

signals:
  void viewChanged();
  void algorithmChanged();
  void speedChanged();
  void checkUniqueChanged();
  void busyChanged();
  void playingChanged();
  void messageChanged();
  void puzzleChanged();
  void resultChanged();
  void comparisonChanged();

private:
  void setMessage(const QString &m);
  void setBusy(bool b, const QString &text = QString());
  void refresh(bool newEvent);
  void tick();
  void finishSolve();
  void finishComparison();
  QString describe(const SolverEvent &e) const;

  Board startBoard{};
  Board finalSolution{};
  bool haveSolution = false;
  bool resultTruncated = false;

  EventReplay replay;
  bool replayLoaded = false;

  QStringList puzzles;
  QString puzzleName;
  int algoIndex = 2;
  int speed = 2;
  bool uniqueCheck = false;
  double budget = 0;

  bool isBusy = false;
  QString busyMsg;
  QString msg;
  QTimer timer;
  atomic<bool> cancelFlag{false};

  QVariantList cellList, givenList, candidateList, pathList, failList;
  QVariantMap live, resultMap;
  QVariantList comparisonList;
  vector<BenchRow> lastBench;
  int aRow = -1, aCol = -1, aKind = 0, aValue = 0, aTick = 0;
  QString actionText;

  QFutureWatcher<SolveResult> solveWatcher;
  QFutureWatcher<vector<BenchRow>> benchWatcher;
};
