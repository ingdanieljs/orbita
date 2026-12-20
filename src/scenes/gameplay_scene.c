#include "render.h"
#include "scene_manager.h"

static void gameplay_enter(SceneManager *manager) {
  scene_notify(manager, MUSIC_ENABLED, 1);
}

static void gameplay_exit(SceneManager *manager) {
  scene_notify(manager, MUSIC_ENABLED, 0);
}

InputResult match_controls(Game *game, InputEvent input, uint64_t now_ms) {
  if (input.command == KEY_MUTE)
    return INPUT_TOGGLE_MUSIC;
  if (input.command == KEY_RESTART ||
      (input.command == CLICK && restart_button_contains(input.x, input.y))) {
    game_restart(game, now_ms);
    return INPUT_REDRAW;
  }
  return INPUT_IGNORED;
}

static InputResult gameplay_input(Game *game, InputEvent input,
                                  uint64_t now_ms) {
  Action action;
  switch (input.command) {
  case KEY_LEFT:
    action = MOVE_LEFT;
    break;
  case KEY_RIGHT:
    action = MOVE_RIGHT;
    break;
  case KEY_UP:
    action = ROTATE;
    break;
  case KEY_DOWN:
    action = SOFT_DROP;
    break;
  case KEY_SPACE:
    action = HARD_DROP;
    break;
  case FOCUS_LOST:
  case KEY_PAUSE:
    action = PAUSE;
    break;
  default:
    return match_controls(game, input, now_ms);
  }
  game_action(game, action, now_ms);
  return INPUT_REDRAW;
}

static void gameplay_render(cairo_t *canvas, const Game *game,
                            int audio_available, int muted) {
  draw_playfield(canvas, game, audio_available, muted, NULL, NULL);
}

const Scene gameplay_scene = {.enter = gameplay_enter,
                              .handle_input = gameplay_input,
                              .update = game_update,
                              .render = gameplay_render,
                              .exit = gameplay_exit};
