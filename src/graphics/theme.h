#ifndef THEME_H
#define THEME_H
#include "render.h"
// Todo el texto usa esta familia. Si no está instalada, fontconfig elige otra
// monoespaciada, pero las flechas y las medidas pueden variar.
#define FONT_FAMILY "DejaVu Sans Mono"
#define TAU 6.283185307179586
enum { WHITE = 0xeaffff, FADE = 0x94bbca, MINT = 0x64f5ce, GOLD = 0xffdf86 };
void ink(cairo_t *canvas, unsigned color, double opacity);
void rect(cairo_t *canvas, int pixel_x, int pixel_y, int width, int height,
          unsigned color, double opacity);
void disk(cairo_t *canvas, double pixel_x, double pixel_y, double radius,
          unsigned color, double opacity);
void label(cairo_t *canvas, int pixel_x, int pixel_y, int size, unsigned color,
           const char *text);
cairo_text_extents_t text_bounds(cairo_t *canvas, int size, const char *text);
void outline(cairo_t *canvas);
void star(cairo_t *canvas, double x, double y, double radius);
void emblem(cairo_t *canvas, BlockKind kind);
void tile(cairo_t *canvas, int pixel_x, int pixel_y, BlockKind kind,
          int is_ghost);
void landscape(cairo_t *canvas, int show_moon);
void draw_board(cairo_t *canvas, const Game *game);
#endif
