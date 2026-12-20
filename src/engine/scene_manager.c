#include "scene_manager.h"

static const Scene *const scenes[] = {[START_SCREEN] = &menu_scene,
                                      [GAME_SCREEN] = &gameplay_scene,
                                      [PAUSE_SCREEN] = &pause_scene,
                                      [GAME_OVER_SCREEN] = &game_over_scene};

InputResult scene_input(SceneManager *manager, InputEvent input,
                        uint64_t now_ms) {
  return scenes[manager->game.screen]->handle_input(&manager->game, input,
                                                    now_ms);
}

int scene_update(SceneManager *manager, uint64_t now_ms) {
  const Scene *scene = scenes[manager->game.screen];
  return scene->update && scene->update(&manager->game, now_ms);
}

void scene_render(const SceneManager *manager, cairo_t *canvas,
                  const Hud *hud) {
  scenes[manager->game.screen]->render(canvas, &manager->game, hud);
}
