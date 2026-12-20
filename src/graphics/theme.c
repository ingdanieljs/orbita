#include "theme.h"
#include <math.h>
static const unsigned colors[] = {[BAR] = 0x54d7ff,    [ZIGZAG] = 0x65f1cd,
                                  [CORNER] = 0xffab62, [SQUARE] = 0xaf94ff,
                                  [CUP] = 0x639dff,    [TEE] = 0xf28ac8,
                                  [PAIR] = 0xff747e,   [MOON] = GOLD};
void ink(cairo_t *canvas, unsigned color, double opacity) {
  cairo_set_source_rgba(canvas, (color >> 16) / 255., (color >> 8 & 255) / 255.,
                        (color & 255) / 255., opacity);
}
void rect(cairo_t *canvas, int pixel_x, int pixel_y, int width, int height,
          unsigned color, double opacity) {
  ink(canvas, color, opacity);
  cairo_rectangle(canvas, pixel_x, pixel_y, width, height);
  cairo_fill(canvas);
}
void disk(cairo_t *canvas, double pixel_x, double pixel_y, double radius,
          unsigned color, double opacity) {
  ink(canvas, color, opacity);
  cairo_arc(canvas, pixel_x, pixel_y, radius, 0, TAU);
  cairo_fill(canvas);
}
static void font(cairo_t *canvas, int size) {
  cairo_select_font_face(canvas, FONT_FAMILY, CAIRO_FONT_SLANT_NORMAL,
                         CAIRO_FONT_WEIGHT_BOLD);
  cairo_set_font_size(canvas, size);
}
cairo_text_extents_t text_bounds(cairo_t *canvas, int size, const char *text) {
  cairo_text_extents_t bounds;
  font(canvas, size);
  cairo_text_extents(canvas, text, &bounds);
  return bounds;
}
void label(cairo_t *canvas, int pixel_x, int pixel_y, int size, unsigned color,
           const char *text) {
  font(canvas, size);
  ink(canvas, color, 1);
  cairo_move_to(canvas, pixel_x, pixel_y);
  cairo_show_text(canvas, text);
}
void outline(cairo_t *canvas) {
  const double quarter = TAU / 4;
  cairo_new_sub_path(canvas);
  cairo_arc(canvas, 9, -9, 7, -quarter, 0);
  cairo_arc(canvas, 9, 9, 7, 0, quarter);
  cairo_arc(canvas, -9, 9, 7, quarter, 2 * quarter);
  cairo_arc(canvas, -9, -9, 7, 2 * quarter, 3 * quarter);
  cairo_close_path(canvas);
}

void star(cairo_t *canvas, double x, double y, double radius) {
  cairo_save(canvas);
  cairo_translate(canvas, x, y);
  cairo_scale(canvas, radius * .78, radius);
  cairo_move_to(canvas, 0, -1);
  for (int star_point = 0; star_point < 4; star_point++) {
    cairo_curve_to(canvas, .12, -.25, .2, -.12, 1, 0);
    cairo_rotate(canvas, TAU / 4);
  }
  cairo_fill(canvas);
  cairo_restore(canvas);
}

void emblem(cairo_t *canvas, BlockKind kind) {
  ink(canvas, WHITE, .95);
  cairo_set_line_width(canvas, 1.5);
  switch (kind) {
  case BAR:
    cairo_save(canvas);
    cairo_rotate(canvas, -.48);
    disk(canvas, 0, 0, 5, WHITE, .95);
    cairo_scale(canvas, 1, .31);
    cairo_arc(canvas, 0, 0, 10, 0, TAU);
    cairo_set_line_width(canvas, 2.8);
    cairo_stroke(canvas);
    cairo_restore(canvas);
    break;
  case ZIGZAG:
    star(canvas, -2, 1, 8);
    star(canvas, 5, -5, 3);
    break;
  case CORNER:
    disk(canvas, 0, 0, 4, WHITE, .95);
    for (int sun_ray = 0; sun_ray < 8; sun_ray++) {
      cairo_move_to(canvas, 0, 6);
      cairo_line_to(canvas, 0, 9);
      cairo_rotate(canvas, TAU / 8);
    }
    cairo_stroke(canvas);
    break;
  case SQUARE:
    cairo_move_to(canvas, 0, -8);
    cairo_line_to(canvas, 6, 0);
    cairo_line_to(canvas, 0, 8);
    cairo_line_to(canvas, -6, 0);
    cairo_close_path(canvas);
    cairo_stroke(canvas);
    disk(canvas, 0, 0, 1.7, WHITE, 1);
    break;
  case CUP:
    cairo_arc(canvas, 0, 0, 7, .2, 5);
    cairo_stroke(canvas);
    disk(canvas, 6, -4, 2, WHITE, 1);
    disk(canvas, 0, 0, 3, WHITE, 1);
    break;
  case TEE:
    for (int spoke_pair = 0; spoke_pair < 3; spoke_pair++) {
      cairo_move_to(canvas, -8, 0);
      cairo_line_to(canvas, 8, 0);
      cairo_rotate(canvas, TAU / 6);
    }
    cairo_stroke(canvas);
    break;
  case PAIR:
    disk(canvas, -4, 3, 3.5, WHITE, 1);
    disk(canvas, 4, -3, 3.5, WHITE, 1);
    break;
  case MOON:
    ink(canvas, GOLD, 1);
    cairo_arc(canvas, 0, 0, 11, 0, TAU * 3 / 4);
    cairo_arc_negative(canvas, 3, -3, sqrt(73), atan2(-8, -3), atan2(3, 8));
    cairo_fill(canvas);
    star(canvas, 5, -5, 5);
    break;
  case EMPTY:
    break;
  }
}

void tile(cairo_t *canvas, int pixel_x, int pixel_y, BlockKind kind,
          int is_ghost) {
  unsigned color = colors[kind];
  cairo_save(canvas);
  cairo_translate(canvas, pixel_x + CELL_SIZE / 2, pixel_y + CELL_SIZE / 2);
  outline(canvas);
  ink(canvas, is_ghost || kind != MOON ? color : 0x203555, is_ghost ? .14 : 1);
  cairo_fill_preserve(canvas);
  if (!is_ghost) {
    cairo_pattern_t *shade = cairo_pattern_create_linear(-6, -16, 6, 16);
    cairo_pattern_add_color_stop_rgba(shade, 0, .05, .15, .29, .16);
    cairo_pattern_add_color_stop_rgba(shade, 1, .02, .05, .18, .75);
    cairo_set_source(canvas, shade);
    cairo_fill_preserve(canvas);
    cairo_pattern_destroy(shade);
  }
  ink(canvas, color, is_ghost ? .85 : 1);
  cairo_set_line_width(canvas, is_ghost ? 1 : 1.6);
  cairo_stroke(canvas);
  if (!is_ghost) {
    disk(canvas, -10, -9, 1, WHITE, .6);
    disk(canvas, 10, 9, .8, WHITE, .55);
    emblem(canvas, kind);
  }
  cairo_restore(canvas);
}
