import QtQuick
import QtQuick.Layouts
import SudokuLab

Item {
  id: home
  signal openSolver
  signal openComparison

  ColumnLayout {
    anchors.centerIn: parent
    width: Math.min(parent.width - 96, 760)
    spacing: 24

    ColumnLayout {
      Layout.fillWidth: true
      spacing: 8

      Text {
        Layout.alignment: Qt.AlignHCenter
        text: "Sudoku AI Lab"
        color: Theme.text
        font.pixelSize: 40
        font.bold: true
      }
      Text {
        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: 560
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: "CSE246 Algorithms - three C++17 solvers replayed step-by-step from real search events and benchmarked on the same puzzles."
        color: Theme.textDim
        font.pixelSize: 14
      }
    }

    RowLayout {
      Layout.alignment: Qt.AlignHCenter
      spacing: 12

      AppButton {
        text: "Open Solver"
        accent: Theme.cyan
        filled: true
        fontSize: 14
        implicitHeight: 38
        onClicked: home.openSolver()
      }
      AppButton {
        text: "Compare Algorithms"
        accent: Theme.borderStrong
        fontSize: 14
        implicitHeight: 38
        onClicked: home.openComparison()
      }
    }

    Rectangle {
      Layout.fillWidth: true
      implicitHeight: listCol.implicitHeight + 8
      radius: 12
      color: Theme.panel
      border.width: 1
      border.color: Theme.border

      Column {
        id: listCol
        anchors.fill: parent
        anchors.margins: 4

        Repeater {
          model: [
            {
              t: "Basic backtracking",
              tag: "Baseline",
              c: Theme.orange,
              d: "Row-major order, tests 1–9 by scanning row, column, and 3×3 box. Simple, but explores millions of dead ends on hard grids."
            },
            {
              t: "MRV backtracking",
              tag: "Heuristic",
              c: Theme.cyan,
              d: "Uses 9-bit bitmasks and always selects the empty cell with Minimum Remaining Values, exposing contradictions early."
            },
            {
              t: "MRV + constraint propagation",
              tag: "Optimized",
              c: Theme.green,
              d: "Eliminates peer candidates and fills naked singles & hidden singles before guessing, restoring full state on backtrack."
            }
          ]
          Item {
            width: listCol.width
            height: rowInner.implicitHeight + 24

            Rectangle {
              visible: index > 0
              anchors.top: parent.top
              anchors.left: parent.left
              anchors.right: parent.right
              anchors.leftMargin: 16
              anchors.rightMargin: 16
              height: 1
              color: Theme.border
            }

            RowLayout {
              id: rowInner
              anchors.verticalCenter: parent.verticalCenter
              anchors.left: parent.left
              anchors.right: parent.right
              anchors.leftMargin: 18
              anchors.rightMargin: 18
              spacing: 14

              Rectangle {
                width: 8
                height: 8
                radius: 4
                color: modelData.c
              }

              ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                RowLayout {
                  spacing: 8
                  Text {
                    text: modelData.t
                    color: Theme.text
                    font.pixelSize: 14
                    font.bold: true
                  }
                  Text {
                    text: modelData.tag
                    color: modelData.c
                    font.pixelSize: 11
                  }
                }
                Text {
                  Layout.fillWidth: true
                  text: modelData.d
                  color: Theme.textDim
                  font.pixelSize: 12
                  wrapMode: Text.WordWrap
                }
              }
            }
          }
        }
      }
    }
  }
}
