import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts
import SudokuLab

Item {
  id: screen

  function n(v) {
    return v === undefined ? "-" : Number(v).toLocaleString(Qt.locale("en_US"), "f", 0);
  }
  function ms(v) {
    return v === undefined ? "-" : (v < 1 ? v.toFixed(3) : v.toFixed(2)) + " ms";
  }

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

    // Left: puzzles + algorithm + solve
    ColumnLayout {
      Layout.preferredWidth: 215
      Layout.maximumWidth: 215
      Layout.fillHeight: true
      spacing: 10

      RowLayout {
        Layout.fillWidth: true
        Text {
          text: "Puzzle"
          color: Theme.textDim
          font.pixelSize: 11
          font.bold: true
        }
        Item {
          Layout.fillWidth: true
        }
        AppButton {
          text: "Open .txt"
          implicitHeight: 24
          fontSize: 11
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
          implicitHeight: 28
          enabledButton: !lab.busy && !lab.hasReplay
          onClicked: lab.validate()
        }
        AppButton {
          Layout.fillWidth: true
          text: "Clear"
          implicitHeight: 28
          enabledButton: !lab.busy
          onClicked: lab.clearBoard()
        }
      }

      Text {
        text: "Algorithm"
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
      }

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: algoCol.implicitHeight + 8
        radius: 6
        color: Theme.panel
        border.width: 1
        border.color: Theme.border
        opacity: lab.busy ? 0.5 : 1

        ColumnLayout {
          id: algoCol
          anchors.fill: parent
          anchors.margins: 4
          spacing: 2

          Repeater {
            model: lab.algorithmNames
            Rectangle {
              Layout.fillWidth: true
              implicitHeight: 28
              radius: 4
              color: lab.algorithm === index ? Theme.panelAlt : "transparent"

              RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 8
                Rectangle {
                  width: 7
                  height: 7
                  radius: 3.5
                  color: lab.algorithm === index ? Theme.blue : Theme.borderStrong
                }
                Text {
                  text: modelData
                  color: lab.algorithm === index ? Theme.text : Theme.textDim
                  font.pixelSize: 12
                  font.bold: lab.algorithm === index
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

      AppButton {
        Layout.fillWidth: true
        implicitHeight: 28
        text: lab.checkUnique ? "Uniqueness check: ON" : "Uniqueness check: OFF"
        checked: lab.checkUnique
        enabledButton: !lab.busy
        onClicked: lab.checkUnique = !lab.checkUnique
      }

      AppButton {
        Layout.fillWidth: true
        implicitHeight: 36
        fontSize: 13
        text: lab.busy ? "Cancel" : "Solve"
        accent: lab.busy ? Theme.red : Theme.green
        primary: true
        onClicked: lab.busy ? lab.cancel() : lab.solve()
      }
    }

    // Center: board + simple playback controls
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
          implicitHeight: 26
        }
        Item {
          Layout.fillWidth: true
        }
        Text {
          text: lab.message !== "" ? lab.message : lab.hasReplay ? "" : "Click a cell and type 1-9 (0 or Backspace clears)"
          color: lab.message !== "" ? Theme.amber : Theme.textDim
          font.pixelSize: 11
          elide: Text.ElideRight
        }
      }

      SudokuBoard {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 300
        showCandidates: candToggle.checked
      }

      RowLayout {
        Layout.fillWidth: true
        spacing: 6

        AppButton {
          text: lab.playing ? "Pause" : "Play"
          primary: lab.hasReplay
          enabledButton: lab.hasReplay && !lab.busy
          onClicked: lab.playing ? lab.pause() : lab.play()
        }
        AppButton {
          text: "|<"
          enabledButton: lab.hasReplay && !lab.busy
          onClicked: lab.restart()
        }
        AppButton {
          text: "<"
          enabledButton: lab.hasReplay && !lab.busy
          onClicked: lab.stepBack()
        }
        AppButton {
          text: ">"
          enabledButton: lab.hasReplay && !lab.busy
          onClicked: lab.stepForward()
        }

        Text {
          text: lab.hasReplay ? (lab.eventIndex + " / " + lab.eventCount) : "0 / 0"
          color: Theme.textDim
          font.pixelSize: 11
          Layout.leftMargin: 4
        }

        Item {
          Layout.fillWidth: true
        }

        Repeater {
          model: lab.speedLabels
          AppButton {
            text: modelData
            implicitHeight: 28
            fontSize: 11
            checked: lab.speedIndex === index
            onClicked: lab.speedIndex = index
          }
        }

        AppButton {
          text: "Edit"
          accent: Theme.amber
          enabledButton: lab.hasReplay && !lab.busy
          onClicked: lab.backToEditor()
        }
      }
    }

    // Right: current step + clean stats table
    ColumnLayout {
      Layout.preferredWidth: 250
      Layout.maximumWidth: 250
      Layout.fillHeight: true
      spacing: 10

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: opText.implicitHeight + 20
        radius: 6
        color: Theme.panel
        border.width: 1
        border.color: Theme.border

        Text {
          id: opText
          anchors.fill: parent
          anchors.margins: 10
          text: lab.busy ? lab.busyText : lab.hasReplay ? (lab.action !== "" ? lab.action : "Ready") : "Pick a puzzle and press Solve"
          color: Theme.text
          font.pixelSize: 12
          wrapMode: Text.WordWrap
        }
      }

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: statsCol.implicitHeight + 20
        radius: 6
        color: Theme.panel
        border.width: 1
        border.color: Theme.border

        ColumnLayout {
          id: statsCol
          anchors.fill: parent
          anchors.margins: 10
          spacing: 8

          Text {
            text: "Metrics"
            color: Theme.textDim
            font.pixelSize: 11
            font.bold: true
          }

          Repeater {
            model: [
              {
                k: "Status",
                v: lab.result.status || "-"
              },
              {
                k: "Recursive calls",
                v: screen.n(lab.result.calls)
              },
              {
                k: "Search time",
                v: screen.ms(lab.result.timeMs)
              },
              {
                k: "Attempts (live)",
                v: lab.hasReplay ? screen.n(lab.liveStats.tried) : screen.n(lab.result.attempts)
              },
              {
                k: "Backtracks",
                v: lab.hasReplay ? screen.n(lab.liveStats.backtracks) : screen.n(lab.result.backtracks)
              },
              {
                k: "Forced singles",
                v: lab.hasReplay ? screen.n(lab.liveStats.forced) : screen.n(lab.result.forced)
              }
            ]
            RowLayout {
              Layout.fillWidth: true
              Text {
                text: modelData.k
                color: Theme.textDim
                font.pixelSize: 12
              }
              Item {
                Layout.fillWidth: true
              }
              Text {
                text: modelData.v
                color: Theme.text
                font.pixelSize: 12
                font.bold: true
              }
            }
          }

          Text {
            visible: lab.result.truncated === true
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.amber
            font.pixelSize: 10
            text: "Replay capped at " + screen.n(lab.result.events) + " events; totals above are exact."
          }
        }
      }

      Item {
        Layout.fillHeight: true
      }
    }
  }
}
