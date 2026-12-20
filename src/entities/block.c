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

int block_rotate(Block *block, const Board board, Rotation rotation) {
  Block rotated = *block;
  int width = 0, height = 0;
  for (int cell_index = 0; cell_index < block->cell_count; cell_index++) {
    Point cell = block->cells[cell_index];
    if (cell.x + 1 > width)
      width = cell.x + 1;
    if (cell.y + 1 > height)
      height = cell.y + 1;
  }
  for (int cell_index = 0; cell_index < block->cell_count; cell_index++) {
    Point cell = block->cells[cell_index];
    rotated.cells[cell_index] = rotation == CLOCKWISE
                                    ? (Point){height - 1 - cell.y, cell.x}
                                    : (Point){cell.y, width - 1 - cell.x};
  }
  // Mantiene el centro en su sitio. La división trunca hacia cero, así que
  // girar en un sentido y luego en el otro deja la pieza donde estaba.
  rotated.x += (width - height) / 2;
  rotated.y += (height - width) / 2;
  if (rotated.y < 0)
    rotated.y = 0;
  const Point offsets[] = {{0, 0}, {-1, 0}, {1, 0}, {-2, 0},
                           {2, 0}, {0, -1}, {0, -2}};
  for (size_t offset_index = 0;
       offset_index < sizeof offsets / sizeof offsets[0]; offset_index++)
    if (block_move(&rotated, board, offsets[offset_index].x,
                   offsets[offset_index].y)) {
      *block = rotated;
      return 1;
    }
  return 0;
}
