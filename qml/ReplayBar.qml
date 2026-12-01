import QtQuick
import QtQuick.Layouts
import SudokuLab

ColumnLayout {
  id: root
  spacing: 8

  RowLayout {
    Layout.fillWidth: true
    spacing: 6

    AppButton {
      text: lab.busy ? "Cancel" : (lab.playing ? "Pause" : "Play")
      accent: lab.busy ? Theme.red : Theme.cyan
      filled: !lab.busy && lab.hasReplay
      enabledButton: lab.busy || lab.hasReplay
      onClicked: lab.busy ? lab.cancel() : (lab.playing ? lab.pause() : lab.play())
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

    Item {
      Layout.fillWidth: true
      implicitHeight: 24
      opacity: lab.hasReplay ? 1 : 0.35

      Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 5
        radius: 2.5
        color: Theme.panelAlt

        Rectangle {
          width: lab.eventCount > 0 ? parent.width * lab.eventIndex / lab.eventCount : 0
          height: parent.height
          radius: 2.5
          color: Theme.cyan
        }
      }
      Rectangle {
        x: lab.eventCount > 0 ? (track.width - width) * lab.eventIndex / lab.eventCount : 0
        anchors.verticalCenter: parent.verticalCenter
        width: 12
        height: 12
        radius: 6
        color: Theme.text
      }
      MouseArea {
        anchors.fill: parent
        enabled: lab.hasReplay && !lab.busy
        function jump(mx) {
          var f = Math.max(0, Math.min(1, mx / width));
          lab.pause();
          lab.seek(Math.round(f * lab.eventCount));
        }
        onPressed: function (m) {
          jump(m.x);
        }
        onPositionChanged: function (m) {
          if (pressed)
            jump(m.x);
        }
      }
    }

    Text {
      text: lab.hasReplay ? (lab.eventIndex + " / " + lab.eventCount) : "0 / 0"
      color: Theme.textDim
      font.pixelSize: 11
      Layout.minimumWidth: 64
      horizontalAlignment: Text.AlignRight
    }

    AppButton {
      text: "Edit"
      accent: Theme.orange
      enabledButton: lab.hasReplay && !lab.busy
      onClicked: lab.backToEditor()
    }
  }

  RowLayout {
    Layout.fillWidth: true
    spacing: 8

    Text {
      text: "Speed"
      color: Theme.textDim
      font.pixelSize: 11
    }

    Rectangle {
      Layout.fillWidth: true
      implicitHeight: 28
      radius: 7
      color: Theme.panel
      border.width: 1
      border.color: Theme.border

      RowLayout {
        anchors.fill: parent
        anchors.margins: 2
        spacing: 2

        Repeater {
          model: lab.speedLabels
          Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 5
            color: lab.speedIndex === index ? Theme.panelAlt : "transparent"

            Text {
              anchors.centerIn: parent
              text: modelData
              color: lab.speedIndex === index ? Theme.cyan : Theme.textDim
              font.pixelSize: 11
              font.bold: lab.speedIndex === index
            }
            MouseArea {
              anchors.fill: parent
              cursorShape: Qt.PointingHandCursor
              onClicked: lab.speedIndex = index
            }
          }
        }
      }
    }
  }
}
