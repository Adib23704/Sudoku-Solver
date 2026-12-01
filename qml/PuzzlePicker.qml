import QtQuick
import SudokuLab

Rectangle {
  id: root
  color: Theme.panel
  radius: 10
  border.width: 1
  border.color: Theme.border

  ListView {
    id: list
    anchors.fill: parent
    anchors.margins: 4
    clip: true
    model: lab.puzzleNames
    spacing: 1

    delegate: Rectangle {
      width: list.width
      height: 24
      radius: 5
      color: lab.currentPuzzle === modelData ? Theme.panelAlt : mouse.containsMouse ? Qt.rgba(1, 1, 1, 0.04) : "transparent"

      Text {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 8
        text: modelData
        color: lab.currentPuzzle === modelData ? Theme.cyan : Theme.textDim
        font.pixelSize: 11
        font.bold: lab.currentPuzzle === modelData
      }
      MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: lab.loadPuzzle(modelData)
      }
    }
  }
}
