import QtQuick
import SudokuLab

Rectangle {
  id: root
  property string text: ""
  property color accent: Theme.cyan
  property bool checkable: false
  property bool checked: false
  property bool filled: false
  property bool enabledButton: true
  property int fontSize: 12
  signal clicked

  implicitWidth: label.implicitWidth + 24
  implicitHeight: 32
  radius: 7
  opacity: enabledButton ? 1.0 : 0.35
  color: filled ? (mouse.containsMouse && enabledButton ? Qt.lighter(accent, 1.12) : accent) : checked ? Qt.rgba(accent.r, accent.g, accent.b, 0.16) : (mouse.containsMouse && enabledButton ? Theme.panelAlt : Theme.panel)
  border.width: filled ? 0 : 1
  border.color: checked || (mouse.containsMouse && enabledButton) ? accent : Theme.border

  Behavior on color {
    ColorAnimation {
      duration: 120
    }
  }

  Text {
    id: label
    anchors.centerIn: parent
    text: root.text
    color: root.filled ? Theme.bg : (root.checked ? root.accent : Theme.text)
    font.pixelSize: root.fontSize
    font.bold: root.filled || root.checked
  }

  MouseArea {
    id: mouse
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: root.enabledButton ? Qt.PointingHandCursor : Qt.ArrowCursor
    onClicked: {
      if (!root.enabledButton)
        return;
      if (root.checkable)
        root.checked = !root.checked;
      root.clicked();
    }
  }
}
