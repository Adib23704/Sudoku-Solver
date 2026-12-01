#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "SolverController.hpp"

using namespace std;

int main(int argc, char *argv[]) {
  QGuiApplication app(argc, argv);
  app.setApplicationName("Sudoku AI Lab");

  SolverController controller;

  QQmlApplicationEngine engine;
  engine.rootContext()->setContextProperty("lab", &controller);

  QObject::connect(
      &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
      []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);
  engine.load(QUrl("qrc:/SudokuLab/Main.qml"));

  return app.exec();
}
