#ifndef RENDER_H
#define RENDER_H
#include "game.h"
#include <cairo.h>

enum {
  CELL_SIZE = 36,
  BOARD_LEFT = 22,
  BOARD_TOP = 22,
  WINDOW_WIDTH = 586,
  WINDOW_HEIGHT = 692
};

int play_button_contains(double pixel_x, double pixel_y);
int restart_button_contains(double pixel_x, double pixel_y);
void draw_start_screen(cairo_t *canvas);
void draw_playfield(cairo_t *canvas, const Game *game, int audio_available,
                    int music_muted, const char *overlay, const char *hint);

#endif
