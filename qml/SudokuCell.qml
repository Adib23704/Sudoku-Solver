import QtQuick
import SudokuLab

Item {
  id: cell

  property int cellIndex: 0
  property int value: 0
  property bool given: false
  property int mask: 0
  property bool showCandidates: true
  property bool heat: false

  property bool isActive: false
  property int kind: 0
  property int eventValue: 0
  property int tick: 0
  property int solvedWaveTick: 0

  property bool inActivePeer: false
  property bool editSelected: false

  property real flash: 0
  property real waveFlash: 0
  property real pop: 1.0
  property real digitFade: 1.0
  property real nudgeX: 0

  readonly property bool trying: isActive && kind === 2
  readonly property bool rejected: isActive && kind === 3
  readonly property bool removed: isActive && kind === 6
  readonly property int shownValue: (trying || rejected || removed) ? eventValue : value

  function candidateCount() {
    var n = 0;
    for (var i = 0; i < 9; i++)
      if (mask & (1 << i))
        n++;
    return n;
  }

  onTickChanged: {
    pop = 1.0;
    digitFade = 1.0;
    nudgeX = 0;
    if (!isActive)
      return;
    flashAnim.restart();
    if (kind === 4 || kind === 5)
      popAnim.restart();
    else if (kind === 3)
      rejectAnim.restart();
    else if (kind === 6)
      removeAnim.restart();
  }

  onSolvedWaveTickChanged: {
    if (solvedWaveTick > 0)
      waveAnim.restart();
  }

  Rectangle {
    anchors.fill: parent
    anchors.margins: 0.5
    radius: 2
    color: cell.given ? Theme.cellGiven : Theme.cell
    border.width: 1
    border.color: Theme.border

    Rectangle {
      anchors.fill: parent
      radius: parent.radius
      visible: cell.heat && cell.value === 0
      color: Theme.orange
      opacity: cell.mask === 0 ? 0.0 : 0.48 * (1 - (cell.candidateCount() - 1) / 8)
    }

    Rectangle {
      anchors.fill: parent
      radius: parent.radius
      color: Theme.cyan
      opacity: cell.inActivePeer && !cell.isActive ? 0.045 : 0
    }

    Rectangle {
      anchors.fill: parent
      radius: parent.radius
      color: Theme.kindColor(cell.kind)
      opacity: cell.isActive ? 0.10 + 0.42 * cell.flash : 0
    }

    Rectangle {
      anchors.fill: parent
      radius: parent.radius
      color: Theme.green
      opacity: cell.waveFlash
    }
  }

  Rectangle {
    anchors.fill: parent
    anchors.margins: 1
    radius: 3
    color: "transparent"
    visible: cell.isActive || cell.editSelected
    border.width: 2
    border.color: cell.isActive ? Theme.kindColor(cell.kind) : Theme.cyan
  }

  Text {
    anchors.centerIn: parent
    anchors.horizontalCenterOffset: cell.nudgeX
    visible: cell.shownValue !== 0
    text: cell.shownValue
    scale: cell.pop
    opacity: cell.digitFade
    font.pixelSize: cell.height * 0.54
    font.bold: cell.given || cell.isActive
    font.italic: cell.trying
    color: cell.given ? Theme.text : cell.trying ? Theme.cyan : cell.rejected ? Theme.red : cell.removed ? Theme.orange : (cell.isActive && cell.kind === 5) ? Theme.teal : Theme.green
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
          font.bold: cell.isActive && cell.eventValue === index + 1
          color: (cell.isActive && cell.eventValue === index + 1) ? Theme.cyan : Theme.textDim
        }
      }
    }
  }

  Text {
    anchors.right: parent.right
    anchors.top: parent.top
    anchors.margins: 3
    font.pixelSize: Math.max(8, cell.height * 0.18)
    font.bold: true
    color: Theme.kindColor(cell.kind)
    visible: cell.isActive && (cell.kind === 5 || cell.kind === 7)
    text: cell.kind === 5 ? "F" : "!"
  }

  NumberAnimation {
    id: flashAnim
    target: cell
    property: "flash"
    from: 1
    to: 0
    duration: 320
    easing.type: Easing.OutCubic
  }

  SequentialAnimation {
    id: popAnim
    NumberAnimation {
      target: cell
      property: "pop"
      from: 0.85
      to: 1.28
      duration: 90
      easing.type: Easing.OutQuad
    }
    NumberAnimation {
      target: cell
      property: "pop"
      to: 1.0
      duration: 150
      easing.type: Easing.OutBack
    }
  }

  SequentialAnimation {
    id: rejectAnim
    NumberAnimation {
      target: cell
      property: "nudgeX"
      to: -4
      duration: 40
    }
    NumberAnimation {
      target: cell
      property: "nudgeX"
      to: 4
      duration: 50
    }
    NumberAnimation {
      target: cell
      property: "nudgeX"
      to: 0
      duration: 45
    }
  }

  ParallelAnimation {
    id: removeAnim
    NumberAnimation {
      target: cell
      property: "pop"
      from: 1.05
      to: 0.6
      duration: 220
      easing.type: Easing.OutQuad
    }
    NumberAnimation {
      target: cell
      property: "digitFade"
      from: 1.0
      to: 0.25
      duration: 220
    }
  }

  SequentialAnimation {
    id: waveAnim
    PauseAnimation {
      duration: (Math.floor(cell.cellIndex / 9) + (cell.cellIndex % 9)) * 22
    }
    ParallelAnimation {
      NumberAnimation {
        target: cell
        property: "waveFlash"
        from: 0.50
        to: 0.0
        duration: 340
        easing.type: Easing.OutCubic
      }
      SequentialAnimation {
        NumberAnimation {
          target: cell
          property: "pop"
          to: 1.14
          duration: 110
          easing.type: Easing.OutQuad
        }
        NumberAnimation {
          target: cell
          property: "pop"
          to: 1.0
          duration: 160
          easing.type: Easing.OutBack
        }
      }
    }
  }
}
