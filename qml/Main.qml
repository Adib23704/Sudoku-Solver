import QtQuick
import QtQuick.Layouts
import QtQuick.Window
import SudokuLab

Window {
  id: win
  width: 1320
  height: 820
  minimumWidth: 1080
  minimumHeight: 680
  visible: true
  title: "Sudoku AI Lab"
  color: Theme.bg

  property int page: 0

  ColumnLayout {
    anchors.fill: parent
    spacing: 0

    Rectangle {
      Layout.fillWidth: true
      implicitHeight: 50
      color: Theme.panel

      Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
      }

      RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 12

        Text {
          text: "SUDOKU AI LAB"
          color: Theme.text
          font.pixelSize: 14
          font.bold: true
          font.letterSpacing: 1.8
        }

        Item {
          Layout.preferredWidth: 12
        }

        Rectangle {
          implicitHeight: 32
          implicitWidth: navRow.implicitWidth + 6
          radius: 8
          color: Theme.bg
          border.width: 1
          border.color: Theme.border

          Row {
            id: navRow
            anchors.centerIn: parent
            spacing: 2

            Repeater {
              model: ["Overview", "Solver", "Compare"]
              Rectangle {
                width: navTxt.implicitWidth + 24
                height: 26
                radius: 6
                color: win.page === index ? Theme.panelAlt : "transparent"

                Text {
                  id: navTxt
                  anchors.centerIn: parent
                  text: modelData
                  color: win.page === index ? Theme.cyan : Theme.textDim
                  font.pixelSize: 12
                  font.bold: win.page === index
                }
                MouseArea {
                  anchors.fill: parent
                  cursorShape: Qt.PointingHandCursor
                  onClicked: win.page = index
                }
              }
            }
          }
        }

        Item {
          Layout.fillWidth: true
        }

        Text {
          text: lab.algorithmNames[lab.algorithm] + (lab.currentPuzzle !== "" ? "  ·  " + lab.currentPuzzle : "")
          color: Theme.textDim
          font.pixelSize: 12
        }

        Rectangle {
          implicitHeight: 24
          implicitWidth: statusRow.implicitWidth + 16
          radius: 12
          color: Theme.bg
          border.width: 1
          border.color: Theme.border

          Row {
            id: statusRow
            anchors.centerIn: parent
            spacing: 6
            Rectangle {
              width: 7
              height: 7
              radius: 3.5
              anchors.verticalCenter: parent.verticalCenter
              color: lab.busy ? Theme.orange : lab.playing ? Theme.green : lab.hasReplay ? Theme.cyan : Theme.textDim
            }
            Text {
              text: lab.busy ? "Working" : lab.playing ? "Playing" : lab.hasReplay ? "Paused" : "Ready"
              color: Theme.text
              font.pixelSize: 11
            }
          }
        }
      }
    }

    StackLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      currentIndex: win.page

      HomePage {
        onOpenSolver: win.page = 1
        onOpenComparison: win.page = 2
      }
      SolverPage {}
      ComparePage {}
    }
  }
}
