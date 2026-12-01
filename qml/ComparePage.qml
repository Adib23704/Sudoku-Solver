import QtQuick
import QtQuick.Layouts
import SudokuLab

Item {
  id: screen

  property string chartField: "calls"
  property bool logScale: true

  RowLayout {
    anchors.fill: parent
    anchors.margins: 16
    spacing: 16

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

      AppButton {
        Layout.fillWidth: true
        implicitHeight: 36
        text: lab.busy ? "Cancel" : "Run Comparison"
        accent: lab.busy ? Theme.red : Theme.green
        primary: true
        onClicked: lab.busy ? lab.cancel() : lab.runComparison(5, 10)
      }
      Text {
        Layout.fillWidth: true
        text: "5 timed runs + 1 warm-up, 10s limit. Timing excludes UI."
        color: Theme.textDim
        font.pixelSize: 10
        wrapMode: Text.WordWrap
      }
    }

    ColumnLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      spacing: 12

      Text {
        visible: lab.message !== ""
        Layout.fillWidth: true
        text: lab.message
        color: Theme.amber
        font.pixelSize: 11
        elide: Text.ElideRight
      }

      Rectangle {
        Layout.fillWidth: true
        implicitHeight: tableCol.implicitHeight + 22
        radius: 6
        color: Theme.panel
        border.width: 1
        border.color: Theme.border

        Column {
          id: tableCol
          anchors.fill: parent
          anchors.margins: 12
          spacing: 8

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
              property var cols: [r.algorithm, r.status, r.timedOut ? "-" : Number(r.calls).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "-" : Number(r.attempts).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "-" : Number(r.backtracks).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "-" : Number(r.forced).toLocaleString(Qt.locale("en_US"), "f", 0), r.timedOut ? "> 10s" : (r.medianMs < 1 ? r.medianMs.toFixed(3) : r.medianMs.toFixed(2)) + " ms"]
              Repeater {
                model: cols
                Text {
                  width: tableCol.width * tableCol.widths[index]
                  text: modelData
                  color: r.timedOut && index === 1 ? Theme.red : Theme.text
                  font.pixelSize: 12
                  font.bold: index === 0
                }
              }
            }
          }

          Text {
            visible: lab.comparison.length === 0
            text: "Pick a puzzle and press Run Comparison."
            color: Theme.textDim
            font.pixelSize: 12
          }
        }
      }

      RowLayout {
        spacing: 8
        AppButton {
          text: "Recursive calls"
          checked: screen.chartField === "calls"
          onClicked: screen.chartField = "calls"
        }
        AppButton {
          text: "Execution time"
          checked: screen.chartField === "medianMs"
          onClicked: screen.chartField = "medianMs"
        }
        Item {
          Layout.fillWidth: true
        }
        AppButton {
          text: "Log scale"
          checkable: true
          checked: screen.logScale
          onClicked: screen.logScale = checked
        }
      }

      BarChart {
        Layout.fillWidth: true
        Layout.fillHeight: true
        title: screen.chartField === "calls" ? "Recursive calls" : "Median execution time"
        field: screen.chartField
        rows: lab.comparison
        logScale: screen.logScale
      }
    }
  }
}
