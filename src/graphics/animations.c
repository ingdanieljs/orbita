#include "theme.h"
#include <math.h>
void draw_board(cairo_t *canvas, const Game *game) {
  double elapsed_ms =
      game->row_clear.row_count ? (double)game->row_clear.elapsed_ms : 0;
  double fall_progress = fmax(0, (elapsed_ms - FLASH_MS - FADE_MS) / FALL_MS);
  for (int row = 0; row < BOARD_ROWS; row++) {
    int drop_distance =
        game->row_clear.row_count ? game->row_clear.drop_distance[row] : 0;
    int pixel_y = BOARD_TOP + row * CELL_SIZE;
    if (drop_distance < 0) {
      double opacity = fmin(1, (FLASH_MS + FADE_MS - elapsed_ms) / FADE_MS);
      if (opacity <= 0)
        continue;
      rect(canvas, BOARD_LEFT, pixel_y, BOARD_COLUMNS * CELL_SIZE, CELL_SIZE,
           MINT, .32 * opacity);
      for (int column = 0; column < BOARD_COLUMNS; column++) {
        int pixel_x = BOARD_LEFT + column * CELL_SIZE;
        cairo_save(canvas);
        cairo_translate(canvas, pixel_x + CELL_SIZE / 2,
                        pixel_y + CELL_SIZE / 2);
        outline(canvas);
        cairo_clip(canvas);
        rect(canvas, -CELL_SIZE / 2, -CELL_SIZE / 2, CELL_SIZE, CELL_SIZE, MINT,
             opacity);
        rect(canvas, -CELL_SIZE / 2, -CELL_SIZE / 2, CELL_SIZE, CELL_SIZE,
             WHITE, opacity * fmin(1, .25 + .75 * elapsed_ms / FLASH_MS));
        cairo_restore(canvas);
      }
      continue;
    }
    cairo_save(canvas);
    cairo_translate(canvas, 0,
                    drop_distance * CELL_SIZE * fall_progress * fall_progress);
    for (int column = 0; column < BOARD_COLUMNS; column++)
      if (game->board[row][column])
        tile(canvas, BOARD_LEFT + column * CELL_SIZE, pixel_y,
             game->board[row][column], 0);
    cairo_restore(canvas);
  }
}
