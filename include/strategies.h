#ifndef STRATEGIES_H
#define STRATEGIES_H
#include "block.h"
LockResult place_cells(const Block *block, Board board);
LockResult clear_column(const Block *block, Board board);
#endif
