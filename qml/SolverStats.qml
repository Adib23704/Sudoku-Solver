import QtQuick
import QtQuick.Layouts
import SudokuLab

ColumnLayout {
  id: root
  spacing: 10
  property int traceTab: 0

  function n(v) {
    return v === undefined ? "0" : Number(v).toLocaleString(Qt.locale("en_US"), "f", 0);
  }
  function ms(v) {
    return v === undefined ? "-" : (v < 1 ? v.toFixed(3) : v.toFixed(2)) + " ms";
  }

  Rectangle {
    Layout.fillWidth: true
    implicitHeight: opRow.implicitHeight + 20
    radius: 10
    color: Theme.panel
    border.width: 1
    border.color: lab.hasReplay ? Theme.kindColor(lab.activeKind) : Theme.border

    RowLayout {
      id: opRow
      anchors.fill: parent
      anchors.margins: 10
      spacing: 10

      Rectangle {
        width: 8
        height: 8
        radius: 4
        color: lab.busy ? Theme.orange : lab.hasReplay ? Theme.kindColor(lab.activeKind) : Theme.borderStrong
      }
      Text {
        Layout.fillWidth: true
        text: lab.busy ? lab.busyText : lab.hasReplay ? (lab.action !== "" ? lab.action : "Ready to play") : "Select a puzzle or type digits, then press Solve"
        color: Theme.text
        font.pixelSize: 12
        wrapMode: Text.WordWrap
      }
    }
  }

  Rectangle {
    Layout.fillWidth: true
    implicitHeight: resCol.implicitHeight + 18
    radius: 10
    color: Theme.panel
    border.width: 1
    border.color: Theme.border
    visible: lab.result.status !== undefined

    ColumnLayout {
      id: resCol
      anchors.fill: parent
      anchors.margins: 10
      spacing: 6

      RowLayout {
        Layout.fillWidth: true
        Text {
          text: lab.result.algorithm || ""
          color: Theme.textDim
          font.pixelSize: 11
        }
        Item {
          Layout.fillWidth: true
        }
        Text {
          text: lab.result.status || ""
          color: lab.result.status === "Solved" ? Theme.green : lab.result.status === "Multiple solutions" ? Theme.cyan : Theme.orange
          font.pixelSize: 11
          font.bold: true
        }
      }

      RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Column {
          Layout.fillWidth: true
          Text {
            text: "Recursive calls"
            color: Theme.textDim
            font.pixelSize: 10
          }
          Text {
            text: root.n(lab.result.calls)
            color: Theme.text
            font.pixelSize: 15
            font.bold: true
          }
        }
        Column {
          Layout.fillWidth: true
          Text {
            text: "Search time"
            color: Theme.textDim
            font.pixelSize: 10
          }
          Text {
            text: root.ms(lab.result.timeMs)
            color: Theme.cyan
            font.pixelSize: 15
            font.bold: true
          }
        }
        Column {
          Layout.fillWidth: true
          Text {
            text: "Max depth"
            color: Theme.textDim
            font.pixelSize: 10
          }
          Text {
            text: lab.result.maxDepth !== undefined ? lab.result.maxDepth : "0"
            color: Theme.purple
            font.pixelSize: 15
            font.bold: true
          }
        }
      }

      Text {
        visible: lab.result.truncated === true
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.orange
        font.pixelSize: 10
        text: "Log capped at " + root.n(lab.result.events) + " events; engine totals above are exact."
      }
    }
  }

  GridLayout {
    columns: 2
    columnSpacing: 8
    rowSpacing: 8
    Layout.fillWidth: true

    Repeater {
      model: [
        {
          label: "Attempts",
          val: root.n(lab.liveStats.tried),
          sub: (lab.liveStats.rejected > 0 ? root.n(lab.liveStats.rejected) + " rej" : ""),
          color: Theme.cyan
        },
        {
          label: "Backtracks",
          val: root.n(lab.liveStats.backtracks),
          sub: "",
          color: Theme.orange
        },
        {
          label: "Forced singles",
          val: root.n(lab.liveStats.forced),
          sub: "",
          color: Theme.teal
        },
        {
          label: "Guess depth",
          val: root.n(lab.liveStats.depth),
          sub: (lab.liveStats.placed > 0 ? root.n(lab.liveStats.placed) + " placed" : ""),
          color: Theme.purple
        }
      ]
      Rectangle {
        Layout.fillWidth: true
        implicitHeight: 54
        radius: 8
        color: Theme.panel
        border.width: 1
        border.color: Theme.border

        Column {
          anchors.verticalCenter: parent.verticalCenter
          anchors.left: parent.left
          anchors.leftMargin: 12
          spacing: 1
          Text {
            text: modelData.label
            color: Theme.textDim
            font.pixelSize: 10
          }
          Row {
            spacing: 6
            Text {
              id: valTxt
              text: modelData.val
              color: modelData.color
              font.pixelSize: 17
              font.bold: true
            }
            Text {
              visible: modelData.sub !== ""
              anchors.baseline: valTxt.baseline
              text: modelData.sub
              color: Theme.textDim
              font.pixelSize: 10
            }
          }
        }
      }
    }
  }

  Rectangle {
    Layout.fillWidth: true
    Layout.fillHeight: true
    implicitHeight: 150
    radius: 10
    color: Theme.panel
    border.width: 1
    border.color: Theme.border

    ColumnLayout {
      anchors.fill: parent
      anchors.margins: 10
      spacing: 8

      RowLayout {
        Layout.fillWidth: true
        spacing: 6

        Repeater {
          model: ["Guess path", "Dead ends by depth"]
          Rectangle {
            implicitHeight: 24
            implicitWidth: tabLbl.implicitWidth + 16
            radius: 6
            color: root.traceTab === index ? Theme.panelAlt : "transparent"

            Text {
              id: tabLbl
              anchors.centerIn: parent
              text: modelData
              color: root.traceTab === index ? Theme.cyan : Theme.textDim
              font.pixelSize: 11
              font.bold: root.traceTab === index
            }
            MouseArea {
              anchors.fill: parent
              cursorShape: Qt.PointingHandCursor
              onClicked: root.traceTab = index
            }
          }
        }
        Item {
          Layout.fillWidth: true
        }
        Text {
          text: root.traceTab === 0 ? ("depth " + (lab.liveStats.depth || 0)) : ""
          color: Theme.textDim
          font.pixelSize: 10
        }
      }

      Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: root.traceTab === 0
        clip: true

        Text {
          anchors.centerIn: parent
          visible: lab.path.length === 0
          text: "No active guesses"
          color: Theme.textDim
          font.pixelSize: 11
        }

        Flow {
          anchors.fill: parent
          spacing: 4
          Repeater {
            model: lab.path.length > 36 ? lab.path.slice(lab.path.length - 36) : lab.path
            Rectangle {
              width: chip.implicitWidth + 10
              height: 20
              radius: 4
              color: index === (lab.path.length > 36 ? 35 : lab.path.length - 1) ? Qt.rgba(0.22, 0.74, 0.97, 0.22) : Theme.panelAlt
              border.width: 1
              border.color: Theme.border
              Text {
                id: chip
                anchors.centerIn: parent
                text: "R" + (modelData.row + 1) + "C" + (modelData.col + 1) + "=" + modelData.value
                color: Theme.text
                font.pixelSize: 10
              }
            }
          }
        }
      }

      Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: root.traceTab === 1

        property int maxFails: {
          var m = 1;
          for (var i = 0; i < lab.failsByDepth.length; i++)
            m = Math.max(m, lab.failsByDepth[i]);
          return m;
        }

        Text {
          anchors.centerIn: parent
          visible: lab.failsByDepth.length === 0
          text: "No dead ends recorded"
          color: Theme.textDim
          font.pixelSize: 11
        }

        Row {
          anchors.fill: parent
          spacing: 2
          visible: lab.failsByDepth.length > 0

          Repeater {
            model: lab.failsByDepth.length > 32 ? lab.failsByDepth.slice(0, 32) : lab.failsByDepth
            Item {
              width: Math.max(4, (parent.width - 64) / 32)
              height: parent.height
              Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: Math.max(2, parent.height * modelData / parent.parent.maxFails)
                color: Theme.red
                opacity: 0.8
                radius: 1.5
              }
            }
          }
        }
      }
    }
  }
}
