#include "strategies.h"
#include <assert.h>
#include <stdlib.h>
Block block_create(BlockKind kind) {
  static const Block catalog[] = {
      [BAR] = {BAR, 3, {{0, 0}, {1, 0}, {2, 0}}, 3, 0, place_cells},
      [ZIGZAG] =
          {ZIGZAG, 4, {{0, 0}, {1, 0}, {1, 1}, {2, 1}}, 3, 0, place_cells},
      [CORNER] = {CORNER, 3, {{0, 0}, {0, 1}, {1, 1}}, 3, 0, place_cells},
      [SQUARE] =
          {SQUARE, 4, {{0, 0}, {1, 0}, {0, 1}, {1, 1}}, 3, 0, place_cells},
      [CUP] =
          {CUP, 5, {{0, 0}, {0, 1}, {1, 1}, {2, 1}, {2, 0}}, 3, 0, place_cells},
      [TEE] = {TEE, 4, {{0, 0}, {1, 0}, {2, 0}, {1, 1}}, 3, 0, place_cells},
      [PAIR] = {PAIR, 2, {{0, 0}, {1, 0}}, 3, 0, place_cells},
      [MOON] = {MOON, 1, {{0, 0}}, 4, 0, clear_column},
  };
  assert(kind >= BAR && kind <= MOON);
  return catalog[kind];
}

static void refill(BlockBag *bag) {
  for (int index = 0; index < NORMAL_KIND_COUNT; index++)
    bag->kinds[index] = BAR + index;
  // Fisher-Yates.
  for (int index = NORMAL_KIND_COUNT - 1; index > 0; index--) {
    int other = rand() % (index + 1);
    BlockKind kind = bag->kinds[index];
    bag->kinds[index] = bag->kinds[other];
    bag->kinds[other] = kind;
  }
  bag->remaining = NORMAL_KIND_COUNT;
}

Block block_for_turn(int turn, BlockBag *bag) {
  if (turn % MOON_INTERVAL == 0)
    return block_create(MOON);
  if (bag->remaining <= 0)
    refill(bag);
  return block_create(bag->kinds[--bag->remaining]);
}
