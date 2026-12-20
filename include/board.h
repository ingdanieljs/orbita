#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>

enum { BOARD_COLUMNS = 9, BOARD_ROWS = 18 };
typedef int Board[BOARD_ROWS][BOARD_COLUMNS];
typedef struct {
  int row_count;
  int drop_distance[BOARD_ROWS]; // -1 marca las filas que desaparecen
  uint64_t elapsed_ms;
} RowClear;

void board_find_full_rows(const Board board, int first_row, int row_count,
                          RowClear *plan);
void board_compact(Board board, const RowClear *plan);

#endif
