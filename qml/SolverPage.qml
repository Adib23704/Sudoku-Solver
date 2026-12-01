import QtQuick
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

  RowLayout {
    anchors.fill: parent
    anchors.margins: 16
    spacing: 16

    // Left: puzzles + generate + tools + solve
    ColumnLayout {
      Layout.preferredWidth: 228
      Layout.maximumWidth: 228
      Layout.fillHeight: true
      spacing: 10

      Text {
        text: "Puzzle"
        color: Theme.textDim
        font.pixelSize: 11
        font.bold: true
      }

      PuzzlePicker {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 120
      }

      ColumnLayout {
        Layout.fillWidth: true
        spacing: 6

        RowLayout {
          Layout.fillWidth: true
          spacing: 4
          Repeater {
            model: lab.difficultyLabels
            AppButton {
              Layout.fillWidth: true
              text: modelData
              implicitHeight: 24
              fontSize: 11
              checked: lab.difficultyIndex === index
              enabledButton: !lab.busy
              onClicked: lab.difficultyIndex = index
            }
          }
        }

        AppButton {
          Layout.fillWidth: true
          text: "Generate " + lab.boardSize + "x" + lab.boardSize
          implicitHeight: 28
          fontSize: 11
          enabledButton: !lab.busy
          onClicked: lab.generate()
        }
      }

      RowLayout {
        Layout.fillWidth: true
        spacing: 6
        AppButton {
          Layout.fillWidth: true
          text: "Validate"
          implicitHeight: 28
          fontSize: 11
          enabledButton: !lab.busy && !lab.hasReplay
          onClicked: lab.validate()
        }
        AppButton {
          Layout.fillWidth: true
          text: "Hint"
          implicitHeight: 28
          fontSize: 11
          accent: Theme.green
          enabledButton: !lab.busy && !lab.hasReplay
          onClicked: lab.hint()
        }
        AppButton {
          Layout.fillWidth: true
          text: "Clear"
          implicitHeight: 28
          fontSize: 11
          enabledButton: !lab.busy
          onClicked: lab.clearBoard()
        }
      }

      Text {
        text: "Solver: MRV + propagation"
        color: Theme.textDim
        font.pixelSize: 11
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

    // Center: board + playback controls
    ColumnLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      spacing: 10

      Text {
        Layout.fillWidth: true
        readonly property bool replaying: lab.hasReplay && lab.eventIndex < lab.eventCount
        text: lab.busy ? lab.busyText : (replaying ? (lab.playing ? "Playing steps..." : "Paused") : (lab.message !== "" ? lab.message : lab.hasReplay ? "" : ("Click cell: 1-9" + (lab.boardSize === 16 ? ", A-G" : "") + " (0 or Backspace clears)")))
        color: (!replaying && lab.message !== "") ? Theme.amber : Theme.textDim
        font.pixelSize: 11
        elide: Text.ElideRight
      }

      SudokuBoard {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 300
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
          text: lab.busy ? lab.busyText : (lab.action !== "" ? lab.action : (lab.hasReplay ? "Ready" : "Pick or generate a puzzle, then Solve"))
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
            readonly property bool replaying: lab.hasReplay && lab.eventIndex < lab.eventCount
            model: [
              {
                k: "Status",
                v: (lab.busy || lab.playing) ? "Solving..." : (replaying ? "Paused" : (lab.result.status || "-"))
              },
              {
                k: "Recursive calls",
                v: (lab.busy || replaying) ? "-" : screen.n(lab.result.calls)
              },
              {
                k: "Search time",
                v: (lab.busy || replaying) ? "-" : screen.ms(lab.result.timeMs)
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
