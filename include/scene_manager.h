#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H
#include "game.h"
#include <cairo.h>

typedef enum {
  INPUT_IGNORED,
  INPUT_REDRAW,
  INPUT_TOGGLE_MUSIC,
  INPUT_RESIZE,
  INPUT_QUIT
} InputResult;

typedef enum {
  KEY_ENTER,
  KEY_SPACE,
  KEY_LEFT,
  KEY_RIGHT,
  KEY_DOWN,
  KEY_UP,
  KEY_ROTATE_LEFT,
  KEY_PAUSE,
  KEY_RESTART,
  KEY_MUTE,
  FOCUS_LOST,
  CLICK
} Command;
typedef struct {
  Command command;
  float x, y;
} InputEvent;

// Datos del motor que el panel muestra junto a la partida.
typedef struct {
  int audio_available, muted, best_score;
} Hud;

typedef struct {
  Game game;
} SceneManager;

// La escena activa es Game.screen. Solo la partida tiene update: la gravedad
// no avanza en el menú, la pausa ni el fin del juego.
typedef struct {
  InputResult (*handle_input)(Game *game, InputEvent input, uint64_t now_ms);
  int (*update)(Game *game, uint64_t now_ms);
  void (*render)(cairo_t *canvas, const Game *game, const Hud *hud);
} Scene;

extern const Scene menu_scene, gameplay_scene, pause_scene, game_over_scene;

InputResult scene_input(SceneManager *manager, InputEvent input,
                        uint64_t now_ms);
int scene_update(SceneManager *manager, uint64_t now_ms);
void scene_render(const SceneManager *manager, cairo_t *canvas, const Hud *hud);
InputResult match_controls(Game *game, InputEvent input, uint64_t now_ms);
#endif
