#ifndef BLOCK_H
#define BLOCK_H

#include "board.h"

enum { MOON_INTERVAL = 8 };
typedef struct {
  int x, y;
} Point;
typedef enum {
  EMPTY,
  BAR,
  ZIGZAG,
  CORNER,
  SQUARE,
  CUP,
  TEE,
  PAIR,
  MOON
} BlockKind;

typedef struct Block Block;
// Rango de filas que podrían haberse completado. Sin adiciones, row_count es
// cero.
typedef struct {
  int points, first_row, row_count;
} LockResult;
typedef LockResult (*LockStrategy)(const Block *block, Board board);
struct Block {
  BlockKind kind;
  int cell_count;
  Point cells[5];
  int x, y;
  LockStrategy on_lock;
};

Block block_create(BlockKind kind);
Block block_for_turn(int turn);
int block_fits(const Block *block, const Board board);
int block_move(Block *block, const Board board, int column_offset,
               int row_offset);
void block_rotate(Block *block, const Board board);
int block_landing(Block block, const Board board);
#endif
