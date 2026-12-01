import QtQuick
import SudokuLab

Rectangle {
  id: root
  property string text: ""
  property color accent: Theme.blue
  property bool checkable: false
  property bool checked: false
  property bool primary: false
  property bool enabledButton: true
  property int fontSize: 12
  signal clicked

  implicitWidth: label.implicitWidth + 20
  implicitHeight: 30
  radius: 5
  opacity: enabledButton ? 1.0 : 0.4
  color: primary ? (mouse.containsMouse && enabledButton ? Qt.lighter(accent, 1.1) : accent) : checked ? Qt.rgba(accent.r, accent.g, accent.b, 0.16) : (mouse.containsMouse && enabledButton ? Theme.panelAlt : Theme.panel)
  border.width: primary ? 0 : 1
  border.color: checked || (mouse.containsMouse && enabledButton) ? accent : Theme.border

  Text {
    id: label
    anchors.centerIn: parent
    text: root.text
    color: root.primary ? Theme.bg : (root.checked ? root.accent : Theme.text)
    font.pixelSize: root.fontSize
    font.bold: root.primary || root.checked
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
