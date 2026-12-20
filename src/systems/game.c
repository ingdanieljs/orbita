#include "game.h"
#include "gravity.h"
#include "scoring.h"

static void spawn_next_block(Game *game, uint64_t now_ms) {
  game->active_block = game->next_block;
  game->turn++;
  game->next_block = block_for_turn(game->turn + 1);
  if (!block_fits(&game->active_block, game->board))
    game->screen = GAME_OVER_SCREEN;
  game->last_update_ms = now_ms;
}

void game_restart(Game *game, uint64_t now_ms) {
  *game = (Game){.screen = GAME_SCREEN, .next_block = block_for_turn(1)};
  spawn_next_block(game, now_ms);
}

static void lock_active_block(Game *game, uint64_t now_ms) {
  const Block *block = &game->active_block;
  LockResult result = block->on_lock(block, game->board);
  game->score += result.points;
  board_find_full_rows(game->board, result.first_row, result.row_count,
                       &game->row_clear);
  if (!game->row_clear.row_count) {
    spawn_next_block(game, now_ms);
    return;
  }
  game->last_update_ms = now_ms;
}

static void advance_row_clear(Game *game, uint64_t now_ms) {
  game->row_clear.elapsed_ms += now_ms - game->last_update_ms;
  game->last_update_ms = now_ms;
  if (game->row_clear.elapsed_ms < FLASH_MS + FADE_MS + FALL_MS)
    return;
  board_compact(game->board, &game->row_clear);
  game->score += score_rows(game->row_clear.row_count, game_level(game));
  game->total_rows_cleared += game->row_clear.row_count;
  game->row_clear.row_count = 0;
  spawn_next_block(game, now_ms);
}

void game_action(Game *game, Action action, uint64_t now_ms) {
  if (game->screen == START_SCREEN || game->screen == GAME_OVER_SCREEN)
    return;
  if (action == PAUSE) {
    game->screen = game->screen == PAUSE_SCREEN ? GAME_SCREEN : PAUSE_SCREEN;
    game->last_update_ms = now_ms;
    return;
  }
  if (game->screen == PAUSE_SCREEN || game->row_clear.row_count)
    return;
  Block *block = &game->active_block;
  switch (action) {
  case MOVE_LEFT:
  case MOVE_RIGHT:
    block_move(block, game->board, action == MOVE_LEFT ? -1 : 1, 0);
    break;
  case ROTATE:
    block_rotate(block, game->board);
    break;
  case SOFT_DROP:
    if (block_move(block, game->board, 0, 1))
      game->score += SOFT_DROP_POINTS;
    break;
  case HARD_DROP: {
    int row = block_landing(*block, game->board);
    game->score += HARD_DROP_POINTS * (row - block->y);
    block->y = row;
    lock_active_block(game, now_ms);
    break;
  }
  case PAUSE:
    break;
  }
}

int game_update(Game *game, uint64_t now_ms) {
  if (game->screen != GAME_SCREEN)
    return 0;
  if (game->row_clear.row_count) {
    advance_row_clear(game, now_ms);
    return 1;
  }
  GravityResult result = gravity_step(game, now_ms);
  if (result == GRAVITY_LANDED)
    lock_active_block(game, now_ms);
  return result != GRAVITY_WAITING;
}
