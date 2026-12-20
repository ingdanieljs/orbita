#include "board.h"
#include <string.h>

static int row_is_full(const int row[BOARD_COLUMNS]) {
  for (int column = 0; column < BOARD_COLUMNS; column++)
    if (row[column] == 0)
      return 0;
  return 1;
}

void board_find_full_rows(const Board board, int first_row, int row_count,
                          RowClear *plan) {
  plan->row_count = 0;
  plan->elapsed_ms = 0;
  int last_row = first_row + row_count - 1;
  for (int row = last_row; row >= first_row; row--) {
    int full = row_is_full(board[row]);
    plan->drop_distance[row] = full ? -1 : plan->row_count;
    plan->row_count += full;
  }
  if (!plan->row_count)
    return;
  for (int row = 0; row < first_row; row++)
    plan->drop_distance[row] = plan->row_count;
  for (int row = last_row + 1; row < BOARD_ROWS; row++)
    plan->drop_distance[row] = 0;
}

void board_compact(Board board, const RowClear *plan) {
  for (int row = BOARD_ROWS - 1; row >= 0; row--)
    if (plan->drop_distance[row] > 0)
      memcpy(board[row + plan->drop_distance[row]], board[row],
             sizeof board[row]);
  memset(board, 0, plan->row_count * sizeof board[0]);
}
