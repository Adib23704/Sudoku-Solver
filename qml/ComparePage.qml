import QtQuick
import QtQuick.Layouts
import SudokuLab

Item {
  id: screen

  property int runs: 5
  property int limitSeconds: 10
  property bool logScale: true

  function clues() {
    var n = 0;
    for (var i = 0; i < 81; i++)
      if (lab.cells[i] !== 0)
        n++;
    return n;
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

      Text {
        text: "PUZZLE"
        color: Theme.textDim
        font.pixelSize: 10
        font.bold: true
      }
      PuzzlePicker {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 120
      }
      Text {
        text: (lab.currentPuzzle !== "" ? lab.currentPuzzle : "custom board") + " · " + screen.clues() + " clues"
        color: Theme.text
        font.pixelSize: 11
      }

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: setCol.implicitHeight + 16
        radius: 10
        color: Theme.panel
        border.width: 1
        border.color: Theme.border

        ColumnLayout {
          id: setCol
          anchors.fill: parent
          anchors.margins: 10
          spacing: 8

          RowLayout {
            Layout.fillWidth: true
            Text {
              text: "Timed runs"
              color: Theme.textDim
              font.pixelSize: 11
              Layout.fillWidth: true
            }
            AppButton {
              text: "-"
              implicitWidth: 26
              implicitHeight: 26
              onClicked: screen.runs = Math.max(1, screen.runs - 1)
            }
            Text {
              text: screen.runs
              color: Theme.cyan
              font.pixelSize: 13
              font.bold: true
              Layout.preferredWidth: 22
              horizontalAlignment: Text.AlignHCenter
            }
            AppButton {
              text: "+"
              implicitWidth: 26
              implicitHeight: 26
              onClicked: screen.runs = Math.min(20, screen.runs + 1)
            }
          }
          RowLayout {
            Layout.fillWidth: true
            Text {
              text: "Timeout (s)"
              color: Theme.textDim
              font.pixelSize: 11
              Layout.fillWidth: true
            }
            AppButton {
              text: "-"
              implicitWidth: 26
              implicitHeight: 26
              onClicked: screen.limitSeconds = Math.max(1, screen.limitSeconds - 5)
            }
            Text {
              text: screen.limitSeconds
              color: Theme.cyan
              font.pixelSize: 13
              font.bold: true
              Layout.preferredWidth: 22
              horizontalAlignment: Text.AlignHCenter
            }
            AppButton {
              text: "+"
              implicitWidth: 26
              implicitHeight: 26
              onClicked: screen.limitSeconds = Math.min(120, screen.limitSeconds + 5)
            }
          }
        }
      }

      AppButton {
        Layout.fillWidth: true
        implicitHeight: 38
        text: lab.busy ? "Cancel" : "Run all three"
        accent: lab.busy ? Theme.red : Theme.green
        filled: true
        onClicked: lab.busy ? lab.cancel() : lab.runComparison(screen.runs, screen.limitSeconds)
      }
      AppButton {
        Layout.fillWidth: true
        implicitHeight: 30
        text: "Export CSV"
        accent: Theme.purple
        enabledButton: !lab.busy && lab.comparison.length > 0
        onClicked: lab.exportCsv()
      }
      Text {
        Layout.fillWidth: true
        visible: lab.busy || lab.message !== ""
        text: lab.busy ? lab.busyText : lab.message
        color: Theme.orange
        font.pixelSize: 11
        wrapMode: Text.WordWrap
      }
      Text {
        Layout.fillWidth: true
        text: "1 warm-up + N timed runs (median). Timing excludes animation."
        color: Theme.textDim
        font.pixelSize: 10
        wrapMode: Text.WordWrap
      }
    }

    ColumnLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      spacing: 12

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: tableCol.implicitHeight + 22
        radius: 10
        color: Theme.panel
        border.width: 1
        border.color: Theme.border

        Column {
          id: tableCol
          anchors.fill: parent
          anchors.margins: 12
          spacing: 6

          readonly property var heads: ["Strategy", "Status", "Recursive calls", "Attempts", "Backtracks", "Forced", "Median time"]
          readonly property var widths: [0.22, 0.12, 0.17, 0.13, 0.13, 0.09, 0.14]

          Row {
            Repeater {
              model: tableCol.heads
              Text {
                width: tableCol.width * tableCol.widths[index]
                text: modelData
                color: Theme.textDim
                font.pixelSize: 11
              }
            }
          }

          Repeater {
            model: lab.comparison
            Row {
              property var r: modelData
              property var cols: [r.algorithm, r.status, r.timedOut ? "-" : Number(r.calls).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "-" : Number(r.attempts).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "-" : Number(r.backtracks).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "-" : Number(r.forced).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "> limit" : (r.medianMs < 1 ? r.medianMs.toFixed(3) : r.medianMs.toFixed(2)) + " ms"]
              Repeater {
                model: cols
                Text {
                  width: tableCol.width * tableCol.widths[index]
                  text: modelData
                  color: index === 0 ? Theme.text : (r.timedOut && index === 1 ? Theme.red : Theme.text)
                  font.pixelSize: 12
                  font.bold: index === 0
                }
              }
            }
          }

          Text {
            visible: lab.comparison.length === 0
            text: "No results yet. Pick a puzzle and press Run all three."
            color: Theme.textDim
            font.pixelSize: 12
          }
        }
      }

      RowLayout {
        spacing: 8
        AppButton {
          text: "Log scale"
          checkable: true
          checked: screen.logScale
          implicitHeight: 28
          accent: Theme.cyan
          onClicked: screen.logScale = checked
        }
        Text {
          text: "Log scale keeps orders-of-magnitude differences visible"
          color: Theme.textDim
          font.pixelSize: 11
        }
      }

      GridLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        columns: 2
        columnSpacing: 12
        rowSpacing: 12

        BarChart {
          Layout.fillWidth: true
          Layout.fillHeight: true
          title: "Execution time (median)"
          field: "medianMs"
          rows: lab.comparison
          logScale: screen.logScale
        }
        BarChart {
          Layout.fillWidth: true
          Layout.fillHeight: true
          title: "Recursive calls"
          field: "calls"
          rows: lab.comparison
          logScale: screen.logScale
        }
        BarChart {
          Layout.fillWidth: true
          Layout.fillHeight: true
          title: "Backtracks"
          field: "backtracks"
          rows: lab.comparison
          logScale: screen.logScale
        }
        BarChart {
          Layout.fillWidth: true
          Layout.fillHeight: true
          title: "Candidate attempts"
          field: "attempts"
          rows: lab.comparison
          logScale: screen.logScale
        }
      }
    }
  }
}
