#include "render.h"
#include "scene_manager.h"

static InputResult pause_input(Game *game, InputEvent input, uint64_t now_ms) {
  if (input.command != KEY_PAUSE)
    return match_controls(game, input, now_ms);
  game_action(game, PAUSE, now_ms);
  return INPUT_REDRAW;
}

static void pause_render(cairo_t *canvas, const Game *game, int audio_available,
                         int muted) {
  draw_playfield(canvas, game, audio_available, muted, "   EN PAUSA",
                 "P  Continuar");
}

const Scene pause_scene = {.handle_input = pause_input, .render = pause_render};
