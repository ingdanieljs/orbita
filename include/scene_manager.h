#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H
#include "game.h"
#include <cairo.h>
#include <stddef.h>

typedef enum {
  INPUT_IGNORED,
  INPUT_REDRAW,
  INPUT_TOGGLE_MUSIC,
  INPUT_QUIT
} InputResult;

typedef enum {
  KEY_ENTER,
  KEY_SPACE,
  KEY_LEFT,
  KEY_RIGHT,
  KEY_DOWN,
  KEY_UP,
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

typedef enum { SCORE_CHANGED, LEVEL_CHANGED, MUSIC_ENABLED } EventType;
typedef void (*Observer)(void *recipient, EventType event, int value);
typedef struct {
  Observer notify;
  void *recipient;
} Subscription;

typedef struct {
  Game game;
  const Subscription *observers;
  size_t observer_count;
} SceneManager;

typedef struct {
  void (*enter)(SceneManager *manager);
  InputResult (*handle_input)(Game *game, InputEvent input, uint64_t now_ms);
  int (*update)(Game *game, uint64_t now_ms);
  void (*render)(cairo_t *canvas, const Game *game, int audio_available,
                 int muted);
  void (*exit)(SceneManager *manager);
} Scene;

extern const Scene menu_scene, gameplay_scene, pause_scene, game_over_scene;

void scene_notify(SceneManager *manager, EventType event, int value);
InputResult scene_input(SceneManager *manager, InputEvent input,
                        uint64_t now_ms);
int scene_update(SceneManager *manager, uint64_t now_ms);
void scene_render(const SceneManager *manager, cairo_t *canvas,
                  int audio_available, int muted);
InputResult match_controls(Game *game, InputEvent input, uint64_t now_ms);
#endif
