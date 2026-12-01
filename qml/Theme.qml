pragma Singleton
import QtQuick

QtObject {
  readonly property color bg: "#090d16"
  readonly property color panel: "#101624"
  readonly property color panelAlt: "#161f33"
  readonly property color border: "#1f2b47"
  readonly property color borderStrong: "#4b5c8a"

  readonly property color cell: "#0d1322"
  readonly property color cellGiven: "#162038"

  readonly property color text: "#eef2ff"
  readonly property color textDim: "#8593b8"

  readonly property color cyan: "#38bdf8"
  readonly property color purple: "#818cf8"
  readonly property color green: "#34d399"
  readonly property color teal: "#2dd4bf"
  readonly property color red: "#fb7185"
  readonly property color orange: "#fbbf24"

  function kindColor(kind) {
    switch (kind) {
    case 1:
      return cyan;
    case 2:
      return cyan;
    case 3:
      return red;
    case 4:
      return green;
    case 5:
      return teal;
    case 6:
      return orange;
    case 7:
      return red;
    case 8:
      return green;
    }
    return "transparent";
  }
}
