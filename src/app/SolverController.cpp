#include "SolverController.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>
#include <QtConcurrent>

using namespace std;

static const double eventsPerSecond[] = {2.5, 5, 12, 24, 48, 192, 768, 0};
static const char *speedNames[] = {"0.25x", "0.5x", "1x", "2x", "4x", "16x", "64x", "Instant"};
static const int INSTANT = 7;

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
  startBoard = makeEmptyBoard();

  QDir root(":/puzzles");
  const QStringList dirs = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
  for (const QString &d : dirs) {
    QDir sub(root.filePath(d));
    const QStringList files = sub.entryList(QStringList() << "*.txt", QDir::Files, QDir::Name);
    for (const QString &f : files)
      puzzles << d + "/" + f.left(f.size() - 4);
  }

  timer.setInterval(30);
  connect(&timer, &QTimer::timeout, this, &SolverController::tick);
  connect(&solveWatcher, &QFutureWatcher<SolveResult>::finished, this, &SolverController::finishSolve);
  connect(&benchWatcher, &QFutureWatcher<vector<BenchRow>>::finished, this, &SolverController::finishComparison);

  refresh(false);
}

QStringList SolverController::algorithmNames() const {
  return {"Basic backtracking", "MRV backtracking", "MRV + propagation"};
}

QStringList SolverController::speedLabels() const {
  QStringList list;
  for (const char *s : speedNames)
    list << s;
  return list;
}

void SolverController::setAlgorithm(int a) {
  if (a == algoIndex || a < 0 || a > 2) return;
  algoIndex = a;
  emit algorithmChanged();
}

void SolverController::setSpeedIndex(int s) {
  if (s == speed || s < 0 || s > INSTANT) return;
  speed = s;
  emit speedChanged();
}

void SolverController::setCheckUnique(bool u) {
  if (u == uniqueCheck) return;
  uniqueCheck = u;
  emit checkUniqueChanged();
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

void SolverController::backToEditor() {
  timer.stop();
  emit playingChanged();
  replayLoaded = false;
  replay = EventReplay();
  haveSolution = false;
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
  startBoard = b;
  puzzleName = name;
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::loadPuzzleFile(const QUrl &fileUrl) {
  if (isBusy) return;
  QString local = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();
  if (local.isEmpty()) return;

  Board b;
  string err;
  if (!loadPuzzleFromFile(local.toStdString(), b, err)) {
    setMessage(QString::fromStdString(err));
    return;
  }
  backToEditor();
  startBoard = b;
  puzzleName = QFileInfo(local).fileName();
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::clearBoard() {
  if (isBusy) return;
  backToEditor();
  startBoard = makeEmptyBoard();
  puzzleName.clear();
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::setCell(int index, int digit) {
  if (isBusy || replayLoaded) return;
  if (index < 0 || index > 80 || digit < 0 || digit > 9) return;
  startBoard[index / 9][index % 9] = digit;
  puzzleName.clear();
  emit puzzleChanged();
  setMessage(QString());
  refresh(false);
}

void SolverController::validate() {
  string err = validatePuzzle(startBoard);
  if (!err.empty()) {
    setMessage(QString::fromStdString(err));
    return;
  }
  int clues = 81 - countEmptyCells(startBoard);

  SolveOptions opt;
  opt.solutionLimit = 2;
  opt.timeLimitMs = 2000;
  SolveResult r = solveSudoku(startBoard, Algorithm::Propagation, opt);

  QString text = QString("Valid grid (%1 clues). ").arg(clues);
  if (r.status == SolveStatus::Solved)
    text += "Unique solution.";
  else if (r.status == SolveStatus::MultipleSolutions)
    text += "Multiple solutions.";
  else if (r.status == SolveStatus::NoSolution)
    text += "No solution exists.";
  else
    text += "Timed out while checking uniqueness.";
  setMessage(text);
}

void SolverController::solve() {
  if (isBusy) return;

  string err = validatePuzzle(startBoard);
  if (!err.empty()) {
    setMessage(QString::fromStdString(err));
    return;
  }
  if (replayLoaded) backToEditor();
  setMessage(QString());

  cancelFlag = false;
  setBusy(true, "Running " + algorithmNames().at(algoIndex) + "...");

  Board puzzle = startBoard;
  Algorithm algo = static_cast<Algorithm>(algoIndex);
  int limit = uniqueCheck ? 2 : 1;
  solveWatcher.setFuture(QtConcurrent::run([puzzle, algo, limit, this]() {
    SolveOptions opt;
    opt.solutionLimit = limit;
    opt.recordEvents = true;
    opt.timeLimitMs = 20000;
    opt.cancel = &cancelFlag;
    return solveSudoku(puzzle, algo, opt);
  }));
}

void SolverController::cancel() {
  cancelFlag = true;
}

void SolverController::finishSolve() {
  SolveResult r = solveWatcher.result();
  setBusy(false);

  resultMap.clear();
  resultMap["algorithm"] = algorithmNames().at(algoIndex);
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
    setMessage("Multiple solutions found (stopped at 2).");
  else if (r.eventsTruncated)
    setMessage("Search exceeded event cap; showing first 250,000 events.");
  else if (r.status == SolveStatus::Solved && uniqueCheck)
    setMessage("Unique solution verified.");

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
  switch (e.type) {
  case EventType::CellSelected:
    if (e.candidateMask)
      return QString("Selected %1 (%2 candidates)").arg(cell).arg(countBits(e.candidateMask));
    return QString("Selected %1").arg(cell);
  case EventType::CandidatesUpdated:
    return QString("%1 has %2 candidate(s)").arg(cell).arg(countBits(e.candidateMask));
  case EventType::CandidateTried:
    return QString("Trying %1 in %2").arg(e.value).arg(cell);
  case EventType::CandidateRejected:
    return QString("%1 conflicts in %2").arg(e.value).arg(cell);
  case EventType::NumberPlaced:
    if (e.reason == PlacementReason::NakedSingle)
      return QString("Naked single: placed %1 in %2").arg(e.value).arg(cell);
    if (e.reason == PlacementReason::HiddenSingle)
      return QString("Hidden single: placed %1 in %2").arg(e.value).arg(cell);
    return QString("Placed %1 in %2").arg(e.value).arg(cell);
  case EventType::NumberRemoved:
    return QString("Backtracking: removed %1 from %2").arg(e.value).arg(cell);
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
    if (replay.position() >= replay.size() && resultTruncated && haveSolution)
      shown = finalSolution;
  }

  cellList.clear();
  givenList.clear();
  candidateList.clear();
  array<int, 81> cand = computeCandidates(shown);
  for (int i = 0; i < 81; i++) {
    cellList << shown[i / 9][i % 9];
    givenList << (startBoard[i / 9][i % 9] != 0);
    candidateList << cand[i];
  }

  aKind = KindNone;
  aRow = aCol = -1;
  aValue = 0;
  actionText.clear();

  const SolverEvent *e = replayLoaded ? replay.lastEvent() : nullptr;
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
  if (newEvent) aTick++;

  live.clear();
  pathList.clear();
  failList.clear();
  if (st) {
    live["tried"] = static_cast<qlonglong>(st->tried);
    live["rejected"] = static_cast<qlonglong>(st->rejected);
    live["placed"] = static_cast<qlonglong>(st->placed);
    live["forced"] = static_cast<qlonglong>(st->forced);
    live["backtracks"] = static_cast<qlonglong>(st->backtracks);
    live["depth"] = st->depth;
    for (const GuessStep &d : st->path) {
      QVariantMap m;
      m["row"] = d.row;
      m["col"] = d.col;
      m["value"] = d.value;
      pathList << m;
    }
    for (int n : st->failsAtDepth)
      failList << n;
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
  lastBench = benchWatcher.result();
  setBusy(false);

  comparisonList.clear();
  for (const BenchRow &row : lastBench) {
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

QString SolverController::exportCsv() {
  if (lastBench.empty()) {
    setMessage("Run a comparison first.");
    return QString();
  }
  QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
  if (dir.isEmpty()) dir = QDir::homePath();
  QString path = dir + "/sudoku-ai-lab-results.csv";

  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
    setMessage("Could not write " + path);
    return QString();
  }
  QTextStream out(&f);
  out << "puzzle,algorithm,status,recursive_calls,candidate_attempts,rejected,"
         "backtracks,forced,max_depth,median_ms,runs\n";
  QString name = puzzleName.isEmpty() ? QString("custom") : puzzleName;
  for (const BenchRow &r : lastBench) {
    out << name << ',' << QString::fromStdString(r.algorithm) << ','
        << (r.timedOut ? QString("timeout") : QString::fromStdString(statusName(r.status)))
        << ',';
    if (r.timedOut)
      out << ",,,,,";
    else
      out << r.stats.recursiveCalls << ',' << r.stats.candidateAttempts << ','
          << r.stats.rejectedCandidates << ',' << r.stats.backtracks << ','
          << r.stats.forcedPlacements << ',' << r.stats.maxDepth;
    out << ',' << r.medianMs << ',' << r.runs << '\n';
  }
  setMessage("Saved to " + path);
  return path;
}
