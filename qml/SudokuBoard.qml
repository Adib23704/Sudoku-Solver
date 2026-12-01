import QtQuick
import SudokuLab

Item {
  id: board

  property int selected: -1
  readonly property int n: lab.boardSize
  readonly property int box: lab.boxSize
  readonly property bool editable: !lab.hasReplay && !lab.busy

  implicitWidth: 520
  implicitHeight: 520

  readonly property real side: Math.min(width, height)
  readonly property real cellSize: side / n

  focus: true

  Connections {
    target: lab
    function onBoardSizeChanged() {
      board.selected = -1;
    }
  }

  Keys.onPressed: function (event) {
    if (!editable || selected < 0 || selected >= n * n)
      return;
    if (event.key >= Qt.Key_1 && event.key <= Qt.Key_9) {
      lab.setCell(selected, event.key - Qt.Key_0);
    } else if (n === 16 && event.key >= Qt.Key_A && event.key <= Qt.Key_G) {
      lab.setCell(selected, 10 + (event.key - Qt.Key_A));
    } else if (event.key === Qt.Key_0 || event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete) {
      lab.setCell(selected, 0);
    } else if (event.key === Qt.Key_Left && selected % n > 0)
      selected--;
    else if (event.key === Qt.Key_Right && selected % n < n - 1)
      selected++;
    else if (event.key === Qt.Key_Up && selected >= n)
      selected -= n;
    else if (event.key === Qt.Key_Down && selected < n * (n - 1))
      selected += n;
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
      model: board.n * board.n
      SudokuCell {
        x: (index % board.n) * board.cellSize
        y: Math.floor(index / board.n) * board.cellSize
        width: board.cellSize
        height: board.cellSize

        value: lab.cells[index] !== undefined ? lab.cells[index] : 0
        given: lab.givens[index] === true

        isActive: (lab.hasReplay || lab.hintActive) && lab.activeRow >= 0 && index === lab.activeRow * board.n + lab.activeCol
        kind: lab.activeKind
        eventValue: lab.activeValue
        tick: lab.activeTick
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
      model: board.box - 1
      Rectangle {
        x: (index + 1) * board.box * board.cellSize - 1
        y: 0
        width: 2
        height: grid.height
        color: Theme.borderStrong
      }
    }
    Repeater {
      model: board.box - 1
      Rectangle {
        y: (index + 1) * board.box * board.cellSize - 1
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
    }
  }
}
