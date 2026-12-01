import QtQuick
import SudokuLab

Item {
  id: cell

  property int value: 0
  property bool given: false
  property int mask: 0
  property bool showCandidates: true

  property bool isActive: false
  property int kind: 0
  property int eventValue: 0
  property int tick: 0
  property bool editSelected: false

  property real flash: 0

  readonly property bool trying: isActive && kind === 2
  readonly property bool rejected: isActive && kind === 3
  readonly property bool removed: isActive && kind === 6
  readonly property int shownValue: (trying || rejected || removed) ? eventValue : value

  onTickChanged: {
    if (isActive)
      flashAnim.restart();
  }

  Rectangle {
    anchors.fill: parent
    anchors.margins: 0.5
    color: cell.given ? Theme.cellGiven : Theme.cell
    border.width: 1
    border.color: Theme.border

    Rectangle {
      anchors.fill: parent
      color: Theme.kindColor(cell.kind)
      opacity: cell.isActive ? 0.12 + 0.28 * cell.flash : 0
    }
  }

  Rectangle {
    anchors.fill: parent
    anchors.margins: 1
    color: "transparent"
    visible: cell.isActive || cell.editSelected
    border.width: 2
    border.color: cell.isActive ? Theme.kindColor(cell.kind) : Theme.blue
  }

  Text {
    anchors.centerIn: parent
    visible: cell.shownValue !== 0
    text: cell.shownValue
    font.pixelSize: cell.height * 0.52
    font.bold: cell.given
    color: cell.given ? Theme.text : cell.trying ? Theme.blue : cell.rejected ? Theme.red : cell.removed ? Theme.amber : Theme.green
  }

  Grid {
    anchors.fill: parent
    anchors.margins: 3
    columns: 3
    rows: 3
    visible: cell.showCandidates && cell.value === 0 && !cell.trying && !cell.rejected && !cell.removed

    Repeater {
      model: 9
      Item {
        width: (cell.width - 6) / 3
        height: (cell.height - 6) / 3
        Text {
          anchors.centerIn: parent
          text: (cell.mask & (1 << index)) ? (index + 1) : ""
          font.pixelSize: Math.max(7, cell.height * 0.19)
          color: (cell.isActive && cell.eventValue === index + 1) ? Theme.blue : Theme.textDim
        }
      }
    }
  }

  NumberAnimation {
    id: flashAnim
    target: cell
    property: "flash"
    from: 1
    to: 0
    duration: 180
    easing.type: Easing.OutQuad
  }
}
