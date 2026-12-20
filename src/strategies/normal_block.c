#include "strategies.h"
LockResult place_cells(const Block *block, Board board) {
  int first_row = BOARD_ROWS;
  int last_row = -1;
  for (int cell_index = 0; cell_index < block->cell_count; cell_index++) {
    Point cell = block->cells[cell_index];
    int row = block->y + cell.y;
    board[row][block->x + cell.x] = block->kind;
    if (row < first_row)
      first_row = row;
    if (row > last_row)
      last_row = row;
  }
  return (LockResult){.first_row = first_row,
                      .row_count = last_row - first_row + 1};
}
