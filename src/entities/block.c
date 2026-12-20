#include "block.h"
#include <stddef.h>

int block_fits(const Block *block, const Board board) {
  for (int cell_index = 0; cell_index < block->cell_count; cell_index++) {
    int column = block->x + block->cells[cell_index].x,
        row = block->y + block->cells[cell_index].y;
    if (column < 0 || column >= BOARD_COLUMNS || row < 0 || row >= BOARD_ROWS ||
        board[row][column])
      return 0;
  }
  return 1;
}

int block_move(Block *block, const Board board, int column_offset,
               int row_offset) {
  Block candidate = *block;
  candidate.x += column_offset;
  candidate.y += row_offset;
  if (!block_fits(&candidate, board))
    return 0;
  *block = candidate;
  return 1;
}

int block_landing(Block block, const Board board) {
  // La primera celda que encuentra un obstáculo limita la caída de toda la
  // pieza.
  int distance = BOARD_ROWS - block.y - 1;
  for (int cell_index = 0; cell_index < block.cell_count && distance > 0;
       cell_index++) {
    Point cell = block.cells[cell_index];
    int column = block.x + cell.x;
    int start_row = block.y + cell.y;
    int free_rows = 0;
    while (free_rows < distance && start_row + free_rows + 1 < BOARD_ROWS &&
           board[start_row + free_rows + 1][column] == EMPTY)
      free_rows++;
    distance = free_rows;
  }
  return block.y + distance;
}

void block_rotate(Block *block, const Board board) {
  Block rotated_block = *block;
  int bottom_row = 0;
  for (int cell_index = 0; cell_index < rotated_block.cell_count; cell_index++)
    if (rotated_block.cells[cell_index].y > bottom_row)
      bottom_row = rotated_block.cells[cell_index].y;
  for (int cell_index = 0; cell_index < rotated_block.cell_count; cell_index++)
    rotated_block.cells[cell_index] =
        (Point){bottom_row - rotated_block.cells[cell_index].y,
                rotated_block.cells[cell_index].x};
  const Point offsets[] = {{0, 0}, {-1, 0}, {1, 0}, {-2, 0}, {0, -1}, {0, -2}};
  for (size_t offset_index = 0;
       offset_index < sizeof offsets / sizeof offsets[0]; offset_index++)
    if (block_move(&rotated_block, board, offsets[offset_index].x,
                   offsets[offset_index].y)) {
      *block = rotated_block;
      return;
    }
}
