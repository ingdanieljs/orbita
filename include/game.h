#ifndef GAME_H
#define GAME_H
#include "block.h"
#include "progression.h"
#include <stdint.h>

enum { FLASH_MS = 150, FADE_MS = 65, FALL_MS = 175 };
// Tiempo que una pieza apoyada espera antes de fijarse. Moverla o girarla lo
// reinicia, hasta MAX_LOCK_RESETS veces por pieza.
enum { LOCK_DELAY_MS = 500, MAX_LOCK_RESETS = 15 };
typedef enum {
  MOVE_LEFT,
  MOVE_RIGHT,
  ROTATE_RIGHT,
  ROTATE_LEFT,
  SOFT_DROP,
  HARD_DROP,
  PAUSE
} Action;
// Sucesos que el motor atiende después de cada orden o actualización, por
// ejemplo para sonar un efecto. El motor los borra al leerlos.
typedef enum {
  GAME_EVENT_LOCK = 1 << 0,
  GAME_EVENT_CLEAR = 1 << 1,
  GAME_EVENT_MOON = 1 << 2,
  GAME_EVENT_LEVEL_UP = 1 << 3,
  GAME_EVENT_GAME_OVER = 1 << 4
} GameEvent;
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
  BlockBag bag;
  int score, total_rows_cleared, turn;
  uint64_t last_update_ms;
  RowClear row_clear;
  // Estado del lock delay de la pieza activa.
  int grounded, lock_resets;
  uint64_t lock_elapsed_ms;
  unsigned events; // GameEvent pendientes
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
