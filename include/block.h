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

// Bolsa de 7: cada pieza normal sale una vez antes de repetirse, en orden
// aleatorio. Así nunca pasan muchos turnos sin una pieza concreta.
enum { NORMAL_KIND_COUNT = PAIR - BAR + 1 };
typedef struct {
  BlockKind kinds[NORMAL_KIND_COUNT];
  int remaining;
} BlockBag;

typedef enum { CLOCKWISE = 1, COUNTERCLOCKWISE = -1 } Rotation;

Block block_create(BlockKind kind);
// Cada MOON_INTERVAL turnos sale la luna, que no consume la bolsa.
Block block_for_turn(int turn, BlockBag *bag);
int block_fits(const Block *block, const Board board);
int block_move(Block *block, const Board board, int column_offset,
               int row_offset);
// Gira alrededor del centro de la pieza. Devuelve 1 si pudo girar.
int block_rotate(Block *block, const Board board, Rotation rotation);
int block_landing(Block block, const Board board);
#endif
