import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts
import SudokuLab

Item {
  id: screen

  FileDialog {
    id: openDialog
    title: "Open Sudoku Puzzle (.txt)"
    nameFilters: ["Puzzle text files (*.txt)", "All files (*)"]
    onAccepted: lab.loadPuzzleFile(selectedFile)
  }

  RowLayout {
    anchors.fill: parent
    anchors.margins: 16
    spacing: 16

    ColumnLayout {
      Layout.preferredWidth: 230
      Layout.maximumWidth: 230
      Layout.fillHeight: true
      spacing: 10

      RowLayout {
        Layout.fillWidth: true
        Text {
          text: "PUZZLES"
          color: Theme.textDim
          font.pixelSize: 10
          font.bold: true
        }
        Item {
          Layout.fillWidth: true
        }
        AppButton {
          text: "Open .txt"
          implicitHeight: 24
          fontSize: 10
          enabledButton: !lab.busy
          onClicked: openDialog.open()
        }
      }

      PuzzlePicker {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 120
      }

      RowLayout {
        Layout.fillWidth: true
        spacing: 6
        AppButton {
          Layout.fillWidth: true
          text: "Validate"
          accent: Theme.purple
          implicitHeight: 28
          enabledButton: !lab.busy && !lab.hasReplay
          onClicked: lab.validate()
        }
        AppButton {
          Layout.fillWidth: true
          text: "Clear"
          accent: Theme.orange
          implicitHeight: 28
          enabledButton: !lab.busy
          onClicked: lab.clearBoard()
        }
      }

      Text {
        text: "ALGORITHM"
        color: Theme.textDim
        font.pixelSize: 10
        font.bold: true
      }

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: algoCol.implicitHeight + 8
        radius: 10
        color: Theme.panel
        border.width: 1
        border.color: Theme.border
        opacity: lab.busy ? 0.5 : 1

        readonly property var info: [
          {
            title: "Basic backtracking",
            text: "Row-major order, scans row/col/box for 1–9.",
            color: Theme.orange
          },
          {
            title: "MRV backtracking",
            text: "Bitmasks + fewest-candidate cell first.",
            color: Theme.cyan
          },
          {
            title: "MRV + propagation",
            text: "Naked & hidden singles before guessing.",
            color: Theme.green
          }
        ]

        ColumnLayout {
          id: algoCol
          anchors.fill: parent
          anchors.margins: 4
          spacing: 2

          Repeater {
            model: parent.parent.info
            Rectangle {
              Layout.fillWidth: true
              implicitHeight: itemCol.implicitHeight + 12
              radius: 7
              color: lab.algorithm === index ? Theme.panelAlt : "transparent"

              ColumnLayout {
                id: itemCol
                anchors.fill: parent
                anchors.margins: 7
                spacing: 2

                RowLayout {
                  spacing: 7
                  Rectangle {
                    width: 7
                    height: 7
                    radius: 3.5
                    color: lab.algorithm === index ? modelData.color : Theme.borderStrong
                  }
                  Text {
                    text: modelData.title
                    color: lab.algorithm === index ? Theme.text : Theme.textDim
                    font.pixelSize: 12
                    font.bold: lab.algorithm === index
                  }
                }
                Text {
                  visible: lab.algorithm === index
                  Layout.fillWidth: true
                  Layout.leftMargin: 14
                  text: modelData.text
                  color: Theme.textDim
                  font.pixelSize: 10
                  wrapMode: Text.WordWrap
                }
              }
              MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: if (!lab.busy)
                  lab.algorithm = index
              }
            }
          }
        }
      }

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: 32
        radius: 8
        color: Theme.panel
        border.width: 1
        border.color: lab.checkUnique ? Theme.cyan : Theme.border

        RowLayout {
          anchors.fill: parent
          anchors.leftMargin: 10
          anchors.rightMargin: 10
          Text {
            text: "Check uniqueness (2 sol.)"
            color: lab.checkUnique ? Theme.text : Theme.textDim
            font.pixelSize: 11
          }
          Item {
            Layout.fillWidth: true
          }
          Rectangle {
            width: 14
            height: 14
            radius: 4
            color: lab.checkUnique ? Theme.cyan : "transparent"
            border.width: 1.5
            border.color: lab.checkUnique ? Theme.cyan : Theme.borderStrong
            Text {
              anchors.centerIn: parent
              visible: lab.checkUnique
              text: "✓"
              color: Theme.bg
              font.pixelSize: 10
              font.bold: true
            }
          }
        }
        MouseArea {
          anchors.fill: parent
          cursorShape: Qt.PointingHandCursor
          enabled: !lab.busy
          onClicked: lab.checkUnique = !lab.checkUnique
        }
      }

      AppButton {
        Layout.fillWidth: true
        implicitHeight: 38
        fontSize: 13
        text: lab.busy ? "Cancel" : "Solve"
        accent: lab.busy ? Theme.red : Theme.green
        filled: true
        onClicked: lab.busy ? lab.cancel() : lab.solve()
      }
    }

    ColumnLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      spacing: 10

      RowLayout {
        Layout.fillWidth: true
        spacing: 8

        AppButton {
          id: candToggle
          text: "Candidates"
          checkable: true
          checked: true
          implicitHeight: 28
          accent: Theme.cyan
        }
        AppButton {
          id: heatToggle
          text: "Heatmap"
          checkable: true
          implicitHeight: 28
          accent: Theme.orange
        }

        Item {
          Layout.fillWidth: true
        }

        Text {
          text: lab.message !== "" ? lab.message : lab.hasReplay ? "" : "Click any cell and type 1–9 (0 or Backspace clears)"
          color: lab.message !== "" ? Theme.orange : Theme.textDim
          font.pixelSize: 11
          elide: Text.ElideRight
        }
      }

      SudokuBoard {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 320
        showCandidates: candToggle.checked
        heat: heatToggle.checked
      }

      ReplayBar {
        Layout.fillWidth: true
      }
    }

    SolverStats {
      Layout.preferredWidth: 300
      Layout.maximumWidth: 300
      Layout.fillHeight: true
    }
  }
}
