import QtQuick
import SudokuLab

Item {
  id: board

  property bool showCandidates: true
  property bool heat: false
  property int selected: -1
  property int solvedWaveTick: 0
  readonly property bool editable: !lab.hasReplay && !lab.busy

  implicitWidth: 560
  implicitHeight: 560

  readonly property real side: Math.min(width, height)
  readonly property real cellSize: side / 9

  focus: true

  Connections {
    target: lab
    function onViewChanged() {
      if (lab.activeKind === 8)
        board.solvedWaveTick++;
    }
  }

  Keys.onPressed: function (event) {
    if (!editable || selected < 0)
      return;
    if (event.key >= Qt.Key_1 && event.key <= Qt.Key_9) {
      lab.setCell(selected, event.key - Qt.Key_0);
    } else if (event.key === Qt.Key_0 || event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete) {
      lab.setCell(selected, 0);
    } else if (event.key === Qt.Key_Left && selected % 9 > 0)
      selected--;
    else if (event.key === Qt.Key_Right && selected % 9 < 8)
      selected++;
    else if (event.key === Qt.Key_Up && selected >= 9)
      selected -= 9;
    else if (event.key === Qt.Key_Down && selected < 72)
      selected += 9;
    else
      return;
    event.accepted = true;
  }

  Item {
    id: grid
    width: board.side
    height: board.side
    anchors.centerIn: parent

    Repeater {
      model: 81
      SudokuCell {
        x: (index % 9) * board.cellSize
        y: Math.floor(index / 9) * board.cellSize
        width: board.cellSize
        height: board.cellSize

        cellIndex: index
        value: lab.cells[index]
        given: lab.givens[index]
        mask: lab.candidates[index]
        showCandidates: board.showCandidates
        heat: board.heat

        isActive: lab.hasReplay && lab.activeRow >= 0 && index === lab.activeRow * 9 + lab.activeCol
        kind: lab.activeKind
        eventValue: lab.activeValue
        tick: lab.activeTick
        solvedWaveTick: board.solvedWaveTick

        inActivePeer: lab.hasReplay && lab.activeRow >= 0 && (Math.floor(index / 9) === lab.activeRow || (index % 9) === lab.activeCol || (Math.floor(lab.activeRow / 3) * 3 + Math.floor(lab.activeCol / 3)) === (Math.floor(index / 27) * 3 + Math.floor((index % 9) / 3)))
        editSelected: board.editable && board.selected === index

        MouseArea {
          anchors.fill: parent
          onClicked: {
            board.selected = index;
            board.forceActiveFocus();
          }
        }
      }
    }

    Repeater {
      model: 2
      Rectangle {
        x: (index + 1) * 3 * board.cellSize - 1
        y: 0
        width: 2
        height: grid.height
        color: Theme.borderStrong
      }
    }
    Repeater {
      model: 2
      Rectangle {
        y: (index + 1) * 3 * board.cellSize - 1
        x: 0
        height: 2
        width: grid.width
        color: Theme.borderStrong
      }
    }
    Rectangle {
      anchors.fill: parent
      color: "transparent"
      border.width: 2
      border.color: Theme.borderStrong
      radius: 4
    }
  }
}
