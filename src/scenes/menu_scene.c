#include "render.h"
#include "scene_manager.h"

static InputResult menu_input(Game *game, InputEvent input, uint64_t now_ms) {
  if (input.command != KEY_ENTER && input.command != KEY_SPACE &&
      !(input.command == CLICK && play_button_contains(input.x, input.y)))
    return INPUT_IGNORED;
  game_restart(game, now_ms);
  return INPUT_REDRAW;
}

static void menu_render(cairo_t *canvas, const Game *game, int audio_available,
                        int muted) {
  (void)game;
  (void)audio_available;
  (void)muted;
  draw_start_screen(canvas);
}

const Scene menu_scene = {.handle_input = menu_input, .render = menu_render};
