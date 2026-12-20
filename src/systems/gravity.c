#include "gravity.h"

GravityResult gravity_step(Game *game, uint64_t now_ms) {
  if (now_ms - game->last_update_ms < game_pace(game).gravity_ms)
    return GRAVITY_WAITING;
  game->last_update_ms = now_ms;
  return block_move(&game->active_block, game->board, 0, 1) ? GRAVITY_MOVED
                                                            : GRAVITY_LANDED;
}
