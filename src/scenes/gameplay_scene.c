#include "render.h"
#include "scene_manager.h"
#include <stddef.h>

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
    action = ROTATE_RIGHT;
    break;
  case KEY_ROTATE_LEFT:
    action = ROTATE_LEFT;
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

static void gameplay_render(cairo_t *canvas, const Game *game, const Hud *hud) {
  draw_playfield(canvas, game, hud, NULL, NULL);
}

const Scene gameplay_scene = {.handle_input = gameplay_input,
                              .update = game_update,
                              .render = gameplay_render};
