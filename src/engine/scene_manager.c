#include "scene_manager.h"

static const Scene *const scenes[] = {[START_SCREEN] = &menu_scene,
                                      [GAME_SCREEN] = &gameplay_scene,
                                      [PAUSE_SCREEN] = &pause_scene,
                                      [GAME_OVER_SCREEN] = &game_over_scene};

void scene_notify(SceneManager *manager, EventType event, int value) {
  for (size_t observer_index = 0; observer_index < manager->observer_count;
       observer_index++) {
    const Subscription *observer = &manager->observers[observer_index];
    observer->notify(observer->recipient, event, value);
  }
}

typedef struct {
  GameScreen screen;
  int score, level;
} Snapshot;

static Snapshot snapshot(const Game *game) {
  return (Snapshot){game->screen, game->score, game_level(game)};
}

// Tanto la gravedad como una acción del jugador pueden terminar la partida.
static void publish_changes(SceneManager *manager, Snapshot before) {
  Snapshot after = snapshot(&manager->game);
  const Scene *previous = scenes[before.screen];
  const Scene *current = scenes[after.screen];
  if (previous != current && previous->exit)
    previous->exit(manager);
  if (before.score != after.score)
    scene_notify(manager, SCORE_CHANGED, after.score);
  if (before.level != after.level)
    scene_notify(manager, LEVEL_CHANGED, after.level);
  if (previous != current && current->enter)
    current->enter(manager);
}

InputResult scene_input(SceneManager *manager, InputEvent input,
                        uint64_t now_ms) {
  Snapshot before = snapshot(&manager->game);
  InputResult result =
      scenes[before.screen]->handle_input(&manager->game, input, now_ms);
  publish_changes(manager, before);
  return result;
}

int scene_update(SceneManager *manager, uint64_t now_ms) {
  const Scene *scene = scenes[manager->game.screen];
  if (!scene->update)
    return 0;
  Snapshot before = snapshot(&manager->game);
  if (!scene->update(&manager->game, now_ms))
    return 0;
  publish_changes(manager, before);
  return 1;
}

void scene_render(const SceneManager *manager, cairo_t *canvas,
                  int audio_available, int muted) {
  scenes[manager->game.screen]->render(canvas, &manager->game, audio_available,
                                       muted);
}
