#include "SolverController.hpp"

#include <QDir>
#include <QFile>
#include <QtConcurrent>

using namespace std;

static const double eventsPerSecond[] = {8, 48, 0};
static const char *speedNames[] = {"Slow", "Fast", "Instant"};
static const char *diffNames[] = {"Easy", "Med", "Hard", "Ext"};
static const int INSTANT = 2;

enum Kind {
  KindNone = 0,
  KindSelected,
  KindTrying,
  KindRejected,
  KindPlaced,
  KindForced,
  KindRemoved,
  KindDeadEnd,
  KindSolved
};

SolverController::SolverController(QObject *parent) : QObject(parent) {
  startBoard = makeEmptyBoard(9);

  QDir root(":/puzzles");
  const QStringList dirs = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
  for (const QString &d : dirs) {
    QDir sub(root.filePath(d));
    const QStringList files = sub.entryList(QStringList() << "*.txt", QDir::Files, QDir::Name);
    for (const QString &f : files) {
      QString entry = d + "/" + f.left(f.size() - 4);
      if (d == "16x16")
        puzzles16 << entry;
      else
        puzzles9 << entry;
    }
  }

  timer.setInterval(30);
  connect(&timer, &QTimer::timeout, this, &SolverController::tick);
  connect(&solveWatcher, &QFutureWatcher<SolveResult>::finished, this, &SolverController::finishSolve);
  connect(&genWatcher, &QFutureWatcher<GeneratedPuzzle>::finished, this, &SolverController::finishGenerate);
  connect(&benchWatcher, &QFutureWatcher<vector<BenchRow>>::finished, this, &SolverController::finishComparison);

  refresh(false);
}

QStringList SolverController::speedLabels() const {
  QStringList list;
  for (const char *s : speedNames)
    list << s;
  return list;
}

void SolverController::setSpeedIndex(int s) {
  if (s == speed || s < 0 || s > INSTANT) return;
  speed = s;
  emit speedChanged();
}

QStringList SolverController::difficultyLabels() const {
  QStringList list;
  for (const char *d : diffNames)
    list << d;
  return list;
}

void SolverController::setDifficultyIndex(int d) {
  if (d == diffIndex || d < 0 || d > 3) return;
  diffIndex = d;
  emit difficultyChanged();
}

void SolverController::setMessage(const QString &m) {
  msg = m;
  emit messageChanged();
}

void SolverController::setBusy(bool b, const QString &text) {
  isBusy = b;
  busyMsg = text;
  emit busyChanged();
}

void SolverController::clearHint() {
  hintShown = false;
  aKind = KindNone;
  aRow = aCol = -1;
  aValue = 0;
  actionText.clear();
}

void SolverController::setBoardSize(int sz) {
  if (isBusy || (sz != 9 && sz != 16) || sz == currentSize) return;
  backToEditor();
  currentSize = sz;
  startBoard = makeEmptyBoard(currentSize);
  puzzleName.clear();
  comparisonList.clear();
  emit comparisonChanged();
  emit boardSizeChanged();
  emit puzzleListChanged();

  const QStringList &list = puzzleNames();
  if (!list.isEmpty()) {
    loadPuzzle(list.first());
  } else {
    emit puzzleChanged();
    setMessage(QString());
    refresh(false);
  }
}

void SolverController::backToEditor() {
  timer.stop();
  emit playingChanged();
  replayLoaded = false;
  replay = EventReplay();
  haveSolution = false;
  clearHint();
  resultMap.clear();
  emit resultChanged();
  refresh(false);
}

void SolverController::loadPuzzle(const QString &name) {
  if (isBusy) return;
  QFile f(":/puzzles/" + name + ".txt");
  if (!f.open(QIODevice::ReadOnly)) {
    setMessage("Could not open puzzle " + name);
    return;
  }
  Board b;
  string err;
  if (!parseBoardText(f.readAll().toStdString(), b, err)) {
    setMessage(QString::fromStdString(err));
    return;
  }
  backToEditor();
  if (b.size != currentSize) {
    currentSize = b.size;
    emit boardSizeChanged();
    emit puzzleListChanged();
  }
  startBoard = b;
  puzzleName = name;
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::clearBoard() {
  if (isBusy) return;
  backToEditor();
  startBoard = makeEmptyBoard(currentSize);
  puzzleName.clear();
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::setCell(int index, int digit) {
  if (isBusy || replayLoaded) return;
  if (index < 0 || index >= startBoard.totalCells() || digit < 0 || digit > currentSize) return;
  clearHint();
  startBoard.cells[index] = digit;
  puzzleName.clear();
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::validate() {
  if (isBusy || replayLoaded) return;
  clearHint();
  string err = validatePuzzle(startBoard);
  if (!err.empty()) {
    setMessage(QString::fromStdString(err));
    refresh(false);
    return;
  }
  int clues = startBoard.totalCells() - countEmptyCells(startBoard);

  SolveOptions opt;
  opt.solutionLimit = 2;
  opt.timeLimitMs = 2000;
  SolveResult r = solveSudoku(startBoard, Algorithm::Propagation, opt);

  QString text = QString("Valid %1x%1 (%2 clues). ").arg(currentSize).arg(clues);
  if (r.status == SolveStatus::Solved) {
    PuzzleRating rating = ratePuzzleDifficulty(startBoard, r.stats);
    text += QString("Unique solution - Rated: %1.").arg(QString::fromStdString(rating.label));
  } else if (r.status == SolveStatus::MultipleSolutions) {
    text += "Multiple solutions.";
  } else if (r.status == SolveStatus::NoSolution) {
    text += "No solution exists.";
  } else {
    text += "Timed out while checking uniqueness.";
  }
  setMessage(text);
  refresh(false);
}

void SolverController::hint() {
  if (isBusy || replayLoaded) return;
  HintResult h = computeHint(startBoard);
  if (!h.available) {
    clearHint();
    setMessage(QString::fromStdString(h.message));
    refresh(false);
    return;
  }

  startBoard.at(h.row, h.col) = h.value;
  hintShown = true;
  aRow = h.row;
  aCol = h.col;
  aValue = h.value;
  aKind = (h.reason == PlacementReason::Guess) ? KindPlaced : KindForced;
  actionText = QString::fromStdString(h.message);
  setMessage(actionText);
  refresh(true);
}

void SolverController::generate() {
  if (isBusy) return;
  backToEditor();
  setMessage(QString());

  cancelFlag = false;
  Difficulty target = static_cast<Difficulty>(diffIndex);
  int sz = currentSize;
  setBusy(true, QString("Generating %1 %2x%2 puzzle...").arg(QString::fromStdString(difficultyName(target))).arg(sz));

  genWatcher.setFuture(QtConcurrent::run([sz, target, this]() {
    return generatePuzzle(sz, target, &cancelFlag);
  }));
}

void SolverController::finishGenerate() {
  GeneratedPuzzle g = genWatcher.result();
  setBusy(false);
  if (!g.ok) {
    setMessage(QString::fromStdString(g.message));
    return;
  }

  startBoard = g.puzzle;
  puzzleName = QString("generated (%1)").arg(QString::fromStdString(g.rating.label));
  emit puzzleChanged();
  actionText = QString::fromStdString(g.message);
  setMessage(actionText);
  refresh(false);
}

void SolverController::solve() {
  if (isBusy) return;

  string err = validatePuzzle(startBoard);
  if (!err.empty()) {
    setMessage(QString::fromStdString(err));
    return;
  }
  if (replayLoaded) backToEditor();
  clearHint();
  setMessage(QString());

  cancelFlag = false;
  setBusy(true, "Solving with MRV + propagation...");

  Board puzzle = startBoard;
  solveWatcher.setFuture(QtConcurrent::run([puzzle, this]() {
    SolveOptions opt;
    opt.solutionLimit = 1;
    opt.recordEvents = true;
    opt.timeLimitMs = 20000;
    opt.cancel = &cancelFlag;
    SolveResult r = solveSudoku(puzzle, Algorithm::Propagation, opt);

    if (r.status == SolveStatus::Solved) {
      SolveOptions checkOpt;
      checkOpt.solutionLimit = 2;
      checkOpt.timeLimitMs = 2000;
      checkOpt.cancel = &cancelFlag;
      SolveResult uniq = solveSudoku(puzzle, Algorithm::Propagation, checkOpt);
      if (uniq.status == SolveStatus::MultipleSolutions) {
        r.status = SolveStatus::MultipleSolutions;
        r.solutionsFound = uniq.solutionsFound;
      }
    }
    return r;
  }));
}

void SolverController::cancel() {
  cancelFlag = true;
}

void SolverController::finishSolve() {
  SolveResult r = solveWatcher.result();
  setBusy(false);

  resultMap.clear();
  resultMap["algorithm"] = "MRV + propagation";
  resultMap["status"] = QString::fromStdString(statusName(r.status));
  resultMap["solutions"] = r.solutionsFound;
  resultMap["calls"] = static_cast<qlonglong>(r.stats.recursiveCalls);
  resultMap["attempts"] = static_cast<qlonglong>(r.stats.candidateAttempts);
  resultMap["rejected"] = static_cast<qlonglong>(r.stats.rejectedCandidates);
  resultMap["placements"] = static_cast<qlonglong>(r.stats.placements);
  resultMap["forced"] = static_cast<qlonglong>(r.stats.forcedPlacements);
  resultMap["backtracks"] = static_cast<qlonglong>(r.stats.backtracks);
  resultMap["maxDepth"] = r.stats.maxDepth;
  resultMap["timeMs"] = r.timeMs;
  resultMap["truncated"] = r.eventsTruncated;
  resultMap["events"] = static_cast<int>(r.events.size());
  emit resultChanged();

  haveSolution = r.solutionsFound > 0;
  finalSolution = r.solution;
  resultTruncated = r.eventsTruncated;

  if (r.status == SolveStatus::TimedOut)
    setMessage("Stopped after 20s time limit.");
  else if (r.status == SolveStatus::Cancelled)
    setMessage("Cancelled.");
  else if (r.status == SolveStatus::NoSolution)
    setMessage("No solution exists.");
  else if (r.status == SolveStatus::MultipleSolutions)
    setMessage("Multiple solutions exist (showing first solution).");
  else if (r.eventsTruncated)
    setMessage("Search exceeded event cap; showing first 250,000 events.");
  else if (r.status == SolveStatus::Solved) {
    PuzzleRating rating = ratePuzzleDifficulty(startBoard, r.stats);
    setMessage(QString("Solved - unique solution (%1).").arg(QString::fromStdString(rating.label)));
  }

  replay.load(startBoard, r.events);
  replayLoaded = true;
  budget = 0;
  refresh(false);

  if (speed == INSTANT) {
    replay.seek(replay.size());
    refresh(true);
  } else {
    play();
  }
}

void SolverController::play() {
  if (!replayLoaded) return;
  if (replay.position() >= replay.size()) replay.seek(0);
  budget = 0;
  timer.start();
  emit playingChanged();
}

void SolverController::pause() {
  timer.stop();
  emit playingChanged();
}

void SolverController::tick() {
  if (speed == INSTANT) {
    replay.seek(replay.size());
  } else {
    budget += eventsPerSecond[speed] * timer.interval() / 1000.0;
    int steps = static_cast<int>(budget);
    budget -= steps;
    if (steps > 0) replay.seek(replay.position() + steps);
  }
  refresh(true);

  if (replay.position() >= replay.size()) {
    timer.stop();
    emit playingChanged();
  }
}

void SolverController::stepForward() {
  if (!replayLoaded) return;
  pause();
  replay.stepForward();
  refresh(true);
}

void SolverController::stepBack() {
  if (!replayLoaded) return;
  pause();
  replay.stepBack();
  refresh(true);
}

void SolverController::restart() {
  if (!replayLoaded) return;
  pause();
  replay.seek(0);
  refresh(false);
}

void SolverController::seek(int position) {
  if (!replayLoaded) return;
  replay.seek(position);
  refresh(true);
}

QString SolverController::describe(const SolverEvent &e) const {
  QString cell = QString("R%1C%2").arg(e.row + 1).arg(e.col + 1);
  QString val = QString::fromStdString(digitText(e.value));
  switch (e.type) {
  case EventType::CellSelected:
    if (e.candidateMask)
      return QString("Selected %1 (%2 candidates)").arg(cell).arg(countBits(e.candidateMask));
    return QString("Selected %1").arg(cell);
  case EventType::CandidatesUpdated:
    return QString("%1 has %2 candidate(s)").arg(cell).arg(countBits(e.candidateMask));
  case EventType::CandidateTried:
    return QString("Trying %1 in %2").arg(val).arg(cell);
  case EventType::CandidateRejected:
    return QString("%1 conflicts in %2").arg(val).arg(cell);
  case EventType::NumberPlaced:
    if (e.reason == PlacementReason::NakedSingle)
      return QString("Naked single: placed %1 in %2").arg(val).arg(cell);
    if (e.reason == PlacementReason::HiddenSingle)
      return QString("Hidden single: placed %1 in %2").arg(val).arg(cell);
    return QString("Placed %1 in %2").arg(val).arg(cell);
  case EventType::NumberRemoved:
    return QString("Backtracking: removed %1 from %2").arg(val).arg(cell);
  case EventType::BranchFailed:
    if (e.row >= 0) return QString("Dead end at %1").arg(cell);
    return QString("Contradiction during propagation");
  case EventType::SolutionFound:
    return "Solution found";
  case EventType::Finished:
    return "Finished";
  }
  return QString();
}

void SolverController::refresh(bool newEvent) {
  Board shown = startBoard;
  const ReplayState *st = nullptr;
  if (replayLoaded) {
    st = &replay.state();
    shown = st->board;
    if (replay.position() >= replay.size() && haveSolution)
      shown = finalSolution;
  }

  cellList.clear();
  givenList.clear();
  int total = shown.totalCells();
  for (int i = 0; i < total; i++) {
    cellList << shown.cells[i];
    bool isHintCell = hintShown && !replayLoaded && i == aRow * currentSize + aCol;
    givenList << (startBoard.cells[i] != 0 && !isHintCell);
  }

  if (replayLoaded) {
    aKind = KindNone;
    aRow = aCol = -1;
    aValue = 0;
    actionText.clear();

    const SolverEvent *e = replay.lastEvent();
    if (e) {
      aRow = e->row;
      aCol = e->col;
      aValue = e->value;
      actionText = describe(*e);
      switch (e->type) {
      case EventType::CellSelected:
      case EventType::CandidatesUpdated:
        aKind = KindSelected;
        break;
      case EventType::CandidateTried:
        aKind = KindTrying;
        break;
      case EventType::CandidateRejected:
        aKind = KindRejected;
        break;
      case EventType::NumberPlaced:
        aKind = (e->reason == PlacementReason::Guess) ? KindPlaced : KindForced;
        break;
      case EventType::NumberRemoved:
        aKind = KindRemoved;
        break;
      case EventType::BranchFailed:
        aKind = KindDeadEnd;
        break;
      case EventType::SolutionFound:
        aKind = KindSolved;
        break;
      case EventType::Finished:
        aKind = haveSolution ? KindSolved : KindNone;
        break;
      }
    }
  } else if (!hintShown) {
    aKind = KindNone;
    aRow = aCol = -1;
    aValue = 0;
  }
  if (newEvent) aTick++;

  live.clear();
  if (st) {
    live["tried"] = static_cast<qlonglong>(st->tried);
    live["rejected"] = static_cast<qlonglong>(st->rejected);
    live["placed"] = static_cast<qlonglong>(st->placed);
    live["forced"] = static_cast<qlonglong>(st->forced);
    live["backtracks"] = static_cast<qlonglong>(st->backtracks);
  }

  emit viewChanged();
}

void SolverController::runComparison(int runs, int timeLimitSeconds) {
  if (isBusy) return;
  string err = validatePuzzle(startBoard);
  if (!err.empty()) {
    setMessage(QString::fromStdString(err));
    return;
  }
  setMessage(QString());
  cancelFlag = false;
  setBusy(true, "Benchmarking all three algorithms...");

  Board puzzle = startBoard;
  double limit = timeLimitSeconds * 1000.0;
  benchWatcher.setFuture(QtConcurrent::run([puzzle, runs, limit, this]() {
    vector<BenchRow> rows;
    for (Algorithm a : {Algorithm::Basic, Algorithm::MRV, Algorithm::Propagation}) {
      rows.push_back(benchmarkAlgorithm(a, puzzle, runs, limit, &cancelFlag));
    }
    return rows;
  }));
}

void SolverController::finishComparison() {
  vector<BenchRow> rows = benchWatcher.result();
  setBusy(false);

  comparisonList.clear();
  for (const BenchRow &row : rows) {
    QVariantMap m;
    m["algorithm"] = QString::fromStdString(row.algorithm);
    m["status"] =
        row.timedOut ? QString("Timed out") : QString::fromStdString(statusName(row.status));
    m["timedOut"] = row.timedOut;
    m["calls"] = static_cast<qlonglong>(row.stats.recursiveCalls);
    m["attempts"] = static_cast<qlonglong>(row.stats.candidateAttempts);
    m["rejected"] = static_cast<qlonglong>(row.stats.rejectedCandidates);
    m["backtracks"] = static_cast<qlonglong>(row.stats.backtracks);
    m["forced"] = static_cast<qlonglong>(row.stats.forcedPlacements);
    m["depth"] = row.stats.maxDepth;
    m["medianMs"] = row.medianMs;
    m["runs"] = row.runs;
    comparisonList << m;
  }
  emit comparisonChanged();
}
