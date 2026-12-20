#include "scoring.h"
#include "strategies.h"
LockResult clear_column(const Block *block, Board board) {
  int points = 0;
  for (int row = 0; row < BOARD_ROWS; row++) {
    if (board[row][block->x])
      points += MOON_CELL_POINTS;
    board[row][block->x] = EMPTY;
  }
  return (LockResult){.points = points};
}
