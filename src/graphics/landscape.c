#include "theme.h"
#include <math.h>
void landscape(cairo_t *canvas, int show_moon) {
  cairo_pattern_t *sky_gradient = cairo_pattern_create_linear(
      0, BOARD_TOP, 0, BOARD_TOP + CELL_SIZE * BOARD_ROWS);
  cairo_pattern_add_color_stop_rgb(sky_gradient, 0, .025, .08, .15);
  cairo_pattern_add_color_stop_rgb(sky_gradient, .62, .09, .26, .31);
  cairo_pattern_add_color_stop_rgb(sky_gradient, 1, .05, .1, .2);
  cairo_set_source(canvas, sky_gradient);
  cairo_paint(canvas);
  cairo_pattern_destroy(sky_gradient);
  for (int star_index = 1; star_index < 105; star_index++)
    disk(canvas, BOARD_LEFT + (star_index * 137) % 324,
         BOARD_TOP + (star_index * star_index * 71 % 443),
         star_index % 7 ? .75 : 1.5, WHITE, .36);
  if (show_moon) {
    disk(canvas, 238, 207, 96, MINT, .035);
    disk(canvas, 238, 207, 80, MINT, .06);
    disk(canvas, 238, 207, 68, 0xb7e2d9, .25);
    for (int crater_index = 0; crater_index < 7; crater_index++)
      disk(canvas, 238 + 42 * cos(crater_index * 7.),
           207 + 43 * sin(crater_index * 7.), 4 + crater_index, 0x123045, .24);
  }
  for (int mountain_layer = 0; mountain_layer < 3; mountain_layer++) {
    ink(canvas, 0x061127, .37 + mountain_layer * .16);
    cairo_move_to(canvas, BOARD_LEFT, 670);
    for (int horizontal_offset = 0; horizontal_offset <= 324;
         horizontal_offset += 3)
      cairo_line_to(canvas, BOARD_LEFT + horizontal_offset,
                    401 + 74 * mountain_layer +
                        42 *
                            sin(horizontal_offset * .021 + mountain_layer * 4) +
                        17 * cos(horizontal_offset * .049 + mountain_layer) +
                        4 * sin(horizontal_offset * .29));
    cairo_line_to(canvas, 346, 670);
    cairo_fill(canvas);
  }
  for (int tree_index = 0; tree_index < 34; tree_index++) {
    int pixel_x = BOARD_LEFT + (tree_index * 79) % 324,
        tree_height = 30 + tree_index * tree_index % 99;
    ink(canvas, 0x04101c, .85);
    for (int branch_layer = 0; branch_layer < 4; branch_layer++) {
      int pixel_y = 670 - tree_height + branch_layer * tree_height / 5,
          branch_width = tree_height * (branch_layer + 3) / 36;
      cairo_move_to(canvas, pixel_x, pixel_y);
      cairo_line_to(canvas, pixel_x - branch_width,
                    pixel_y + tree_height * .45);
      cairo_line_to(canvas, pixel_x + branch_width,
                    pixel_y + tree_height * .45);
      cairo_fill(canvas);
    }
  }
}
