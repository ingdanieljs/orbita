#include "game.h"
#include "gravity.h"
#include "scoring.h"

static void spawn_next_block(Game *game, uint64_t now_ms) {
  game->active_block = game->next_block;
  game->turn++;
  game->grounded = game->lock_resets = 0;
  game->lock_elapsed_ms = 0;
  game->last_update_ms = now_ms;
  // Si la pieza nueva no cabe, la partida termina con ella como pieza activa
  // y sin avanzar la vista previa, para que se vea qué pieza chocó.
  if (!block_fits(&game->active_block, game->board)) {
    game->screen = GAME_OVER_SCREEN;
    game->events |= GAME_EVENT_GAME_OVER;
    return;
  }
  game->next_block = block_for_turn(game->turn + 1, &game->bag);
}

void game_restart(Game *game, uint64_t now_ms) {
  *game = (Game){.screen = GAME_SCREEN};
  game->next_block = block_for_turn(1, &game->bag);
  spawn_next_block(game, now_ms);
}

static int block_grounded(const Game *game) {
  Block below = game->active_block;
  return !block_move(&below, game->board, 0, 1);
}

// Mover o girar una pieza apoyada le da otro plazo completo, con un límite.
static void moved_active_block(Game *game, int was_grounded) {
  if (!was_grounded || game->lock_resets >= MAX_LOCK_RESETS)
    return;
  game->lock_resets++;
  game->lock_elapsed_ms = 0;
}

static void lock_active_block(Game *game, uint64_t now_ms) {
  const Block *block = &game->active_block;
  LockResult result = block->on_lock(block, game->board);
  game->score += result.points;
  game->events |= block->kind == MOON ? GAME_EVENT_MOON : GAME_EVENT_LOCK;
  board_find_full_rows(game->board, result.first_row, result.row_count,
                       &game->row_clear);
  if (game->row_clear.row_count)
    game->events |= GAME_EVENT_CLEAR;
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
  int level = game_level(game);
  game->score += score_rows(game->row_clear.row_count, level);
  game->total_rows_cleared += game->row_clear.row_count;
  if (game_level(game) > level)
    game->events |= GAME_EVENT_LEVEL_UP;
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
  int was_grounded = block_grounded(game);
  switch (action) {
  case MOVE_LEFT:
  case MOVE_RIGHT:
    if (block_move(block, game->board, action == MOVE_LEFT ? -1 : 1, 0))
      moved_active_block(game, was_grounded);
    break;
  case ROTATE_RIGHT:
  case ROTATE_LEFT:
    if (block_rotate(block, game->board,
                     action == ROTATE_RIGHT ? CLOCKWISE : COUNTERCLOCKWISE))
      moved_active_block(game, was_grounded);
    break;
  case SOFT_DROP:
    if (block_move(block, game->board, 0, 1)) {
      game->score += SOFT_DROP_POINTS;
      game->lock_elapsed_ms = 0;
    }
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
  if (block_grounded(game)) {
    // El plazo cuenta desde que la pieza toca, no desde el último paso de
    // gravedad, y la pausa no lo consume.
    if (game->grounded)
      game->lock_elapsed_ms += now_ms - game->last_update_ms;
    game->grounded = 1;
    game->last_update_ms = now_ms;
    if (game->lock_elapsed_ms < LOCK_DELAY_MS)
      return 0;
    lock_active_block(game, now_ms);
    return 1;
  }
  game->grounded = 0;
  if (gravity_step(game, now_ms) == GRAVITY_WAITING)
    return 0;
  game->lock_elapsed_ms = 0;
  return 1;
}
