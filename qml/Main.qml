import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import SudokuLab

Window {
  id: win
  width: 1180
  height: 760
  minimumWidth: 960
  minimumHeight: 620
  visible: true
  title: "Sudoku Solver — CSE246"
  color: Theme.bg

  property int page: 0   // 0 solver, 1 compare

  ColumnLayout {
    anchors.fill: parent
    spacing: 0

    Rectangle {
      Layout.fillWidth: true
      implicitHeight: 46
      color: Theme.panel

      Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
      }

      RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 10

        Text {
          text: "Sudoku Solver"
          color: Theme.text
          font.pixelSize: 15
          font.bold: true
        }

        Item {
          Layout.preferredWidth: 10
        }

        AppButton {
          text: "Solver"
          checked: win.page === 0
          implicitHeight: 28
          onClicked: win.page = 0
        }
        AppButton {
          text: "Compare"
          checked: win.page === 1
          implicitHeight: 28
          onClicked: win.page = 1
        }

        Item {
          Layout.preferredWidth: 8
        }

        AppButton {
          text: "9x9"
          checked: lab.boardSize === 9
          enabledButton: !lab.busy
          implicitHeight: 28
          onClicked: lab.setBoardSize(9)
        }
        AppButton {
          text: "16x16"
          checked: lab.boardSize === 16
          enabledButton: !lab.busy
          implicitHeight: 28
          onClicked: lab.setBoardSize(16)
        }

        Item {
          Layout.fillWidth: true
        }

        Text {
          text: (win.page === 0 ? "MRV + propagation" : "Basic vs MRV vs Propagation") + (lab.currentPuzzle !== "" ? "  |  " + lab.currentPuzzle : "")
          color: Theme.textDim
          font.pixelSize: 12
        }
      }
    }

    StackLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      currentIndex: win.page

      SolverPage {}
      ComparePage {}
    }
  }
}
