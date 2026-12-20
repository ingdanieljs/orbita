#include "render.h"
#include "scene_manager.h"

static void game_over_render(cairo_t *canvas, const Game *game,
                             int audio_available, int muted) {
  draw_playfield(canvas, game, audio_available, muted, "FIN DEL JUEGO",
                 "R  Reiniciar");
}

const Scene game_over_scene = {.handle_input = match_controls,
                               .render = game_over_render};
