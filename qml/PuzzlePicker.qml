import QtQuick
import QtQuick.Layouts
import SudokuLab

Rectangle {
  id: root
  color: Theme.panel
  radius: 6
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
      radius: 4
      color: lab.currentPuzzle === modelData ? Theme.panelAlt : "transparent"

      Text {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 8
        text: modelData
        color: lab.currentPuzzle === modelData ? Theme.blue : Theme.textDim
        font.pixelSize: 11
        font.bold: lab.currentPuzzle === modelData
      }
      MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: lab.loadPuzzle(modelData)
      }
    }
  }
}
