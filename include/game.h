#ifndef GAME_H
#define GAME_H
#include "block.h"
#include "progression.h"
#include <stdint.h>

enum { FLASH_MS = 150, FADE_MS = 65, FALL_MS = 175 };
typedef enum {
  MOVE_LEFT,
  MOVE_RIGHT,
  ROTATE,
  SOFT_DROP,
  HARD_DROP,
  PAUSE
} Action;
typedef enum {
  START_SCREEN,
  GAME_SCREEN,
  PAUSE_SCREEN,
  GAME_OVER_SCREEN
} GameScreen;
typedef struct {
  GameScreen screen;
  Board board;
  Block active_block, next_block;
  int score, total_rows_cleared, turn;
  uint64_t last_update_ms;
  RowClear row_clear;
} Game;

static inline LevelProgress game_progress(const Game *game) {
  return level_progress(game->total_rows_cleared);
}
static inline GamePace game_pace(const Game *game) {
  return level_pace(game->total_rows_cleared);
}
static inline int game_level(const Game *game) {
  return game_progress(game).level;
}

void game_restart(Game *game, uint64_t now_ms);
void game_action(Game *game, Action action, uint64_t now_ms);
// Devuelve 1 si la actualización cambió la escena.
int game_update(Game *game, uint64_t now_ms);
#endif
