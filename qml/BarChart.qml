import QtQuick
import SudokuLab

Rectangle {
  id: chart
  property string title: ""
  property string field: "calls"
  property bool logScale: true
  property var rows: []

  color: Theme.panel
  radius: 10
  border.width: 1
  border.color: Theme.border
  implicitHeight: 150

  readonly property var colors: [Theme.orange, Theme.cyan, Theme.green]

  function maxValue() {
    var m = 0;
    for (var i = 0; i < rows.length; i++)
      if (!rows[i].timedOut)
        m = Math.max(m, rows[i][field]);
    return m;
  }
  function fraction(v) {
    var m = maxValue();
    if (m <= 0)
      return 0;
    if (logScale)
      return Math.log(v + 1) / Math.log(m + 1);
    return v / m;
  }
  function fmt(v) {
    if (field === "medianMs")
      return (v < 1 ? v.toFixed(3) : v.toFixed(2)) + " ms";
    return Number(v).toLocaleString(Qt.locale("en_US"), "f", 0);
  }

  Column {
    anchors.fill: parent
    anchors.margins: 12
    spacing: 8

    Text {
      text: chart.title + (chart.logScale ? " (log)" : "")
      color: Theme.text
      font.pixelSize: 12
      font.bold: true
    }

    Repeater {
      model: chart.rows
      Item {
        width: parent.width
        height: 26

        Text {
          width: 124
          anchors.verticalCenter: parent.verticalCenter
          text: modelData.algorithm
          color: Theme.textDim
          font.pixelSize: 11
          elide: Text.ElideRight
        }

        Item {
          x: 130
          width: parent.width - 130
          height: parent.height

          Rectangle {
            id: bar
            anchors.verticalCenter: parent.verticalCenter
            width: modelData.timedOut ? parent.width : Math.max(3, parent.width * chart.fraction(modelData[chart.field]))
            height: 18
            radius: 4
            color: modelData.timedOut ? Theme.red : chart.colors[index]
            opacity: modelData.timedOut ? 0.35 : 0.85
            Behavior on width {
              NumberAnimation {
                duration: 350
                easing.type: Easing.OutCubic
              }
            }
          }
          Text {
            anchors.verticalCenter: parent.verticalCenter
            x: Math.min(bar.width + 6, parent.width - width - 4)
            text: modelData.timedOut ? "timed out" : chart.fmt(modelData[chart.field])
            color: x < bar.width ? Theme.bg : Theme.text
            font.pixelSize: 11
            font.bold: x < bar.width
          }
        }
      }
    }
  }
}
