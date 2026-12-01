pragma Singleton
import QtQuick

QtObject {
  readonly property color bg: "#12151c"
  readonly property color panel: "#1a1f29"
  readonly property color panelAlt: "#222938"
  readonly property color border: "#2b3344"
  readonly property color borderStrong: "#4f5d7a"

  readonly property color cell: "#151922"
  readonly property color cellGiven: "#202736"

  readonly property color text: "#e8ecf4"
  readonly property color textDim: "#8f9bb3"

  readonly property color blue: "#4da3ff"
  readonly property color green: "#3fb978"
  readonly property color red: "#e05d6f"
  readonly property color amber: "#d99b38"

  // Matches Kind enum in SolverController.cpp
  function kindColor(kind) {
    switch (kind) {
    case 1:
    case 2:
      return blue;
    case 3:
    case 7:
      return red;
    case 4:
    case 5:
    case 8:
      return green;
    case 6:
      return amber;
    }
    return "transparent";
  }
}
