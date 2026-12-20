#include "theme.h"
#include <math.h>
#include <stdio.h>

enum {
  RESTART_LEFT = 374,
  RESTART_TOP = 619,
  RESTART_WIDTH = 182,
  RESTART_HEIGHT = 51
};

int restart_button_contains(double pixel_x, double pixel_y) {
  return pixel_x >= RESTART_LEFT && pixel_x < RESTART_LEFT + RESTART_WIDTH &&
         pixel_y >= RESTART_TOP && pixel_y < RESTART_TOP + RESTART_HEIGHT;
}

static void draw_block(cairo_t *canvas, const Block *block, int origin_x,
                       int origin_y, int is_ghost) {
  for (int cell_index = 0; cell_index < block->cell_count; cell_index++) {
    Point cell = block->cells[cell_index];
    tile(canvas, origin_x + cell.x * CELL_SIZE, origin_y + cell.y * CELL_SIZE,
         block->kind, is_ghost);
  }
}

enum {
  PLAY_WIDTH = 224,
  PLAY_HEIGHT = 60,
  PLAY_LEFT = (WINDOW_WIDTH - PLAY_WIDTH) / 2,
  PLAY_TOP = 459
};

int play_button_contains(double pixel_x, double pixel_y) {
  return pixel_x >= PLAY_LEFT && pixel_x < PLAY_LEFT + PLAY_WIDTH &&
         pixel_y >= PLAY_TOP && pixel_y < PLAY_TOP + PLAY_HEIGHT;
}

static void centered_label(cairo_t *canvas, int baseline, int size,
                           unsigned color, const char *text) {
  cairo_select_font_face(canvas, "DejaVu Sans Mono", CAIRO_FONT_SLANT_NORMAL,
                         CAIRO_FONT_WEIGHT_BOLD);
  cairo_set_font_size(canvas, size);
  cairo_text_extents_t bounds;
  cairo_text_extents(canvas, text, &bounds);
  label(canvas, round((WINDOW_WIDTH - bounds.width) / 2 - bounds.x_bearing),
        baseline, size, color, text);
}

void draw_start_screen(cairo_t *canvas) {
  const int center = WINDOW_WIDTH / 2;
  cairo_save(canvas);
  cairo_scale(canvas, WINDOW_WIDTH / (double)(BOARD_COLUMNS * CELL_SIZE),
              WINDOW_HEIGHT / (double)(BOARD_ROWS * CELL_SIZE));
  cairo_translate(canvas, -BOARD_LEFT, -BOARD_TOP);
  landscape(canvas, 0);
  cairo_restore(canvas);

  disk(canvas, center, 175, 106, MINT, .035);
  disk(canvas, center, 175, 87, MINT, .06);
  cairo_save(canvas);
  cairo_translate(canvas, center, 175);
  cairo_rotate(canvas, -.32);
  cairo_scale(canvas, 1, .43);
  ink(canvas, MINT, .52);
  cairo_set_line_width(canvas, 2);
  cairo_arc(canvas, 0, 0, 159, 0, 6.28319);
  cairo_stroke(canvas);
  cairo_restore(canvas);
  cairo_save(canvas);
  cairo_translate(canvas, center, 175);
  cairo_scale(canvas, 5.6, 5.6);
  emblem(canvas, MOON);
  cairo_restore(canvas);
  tile(canvas, center - 169, 207, BAR, 0);
  tile(canvas, center + 133, 107, SQUARE, 0);
  tile(canvas, center + 64, 196, ZIGZAG, 0);
  ink(canvas, WHITE, .9);
  star(canvas, 180, 98, 8);
  star(canvas, 437, 238, 6);
  centered_label(canvas, 359, 84, WHITE, "ÓRBITA");

  rect(canvas, PLAY_LEFT, PLAY_TOP + 4, PLAY_WIDTH, PLAY_HEIGHT, 0x137579, 1);
  rect(canvas, PLAY_LEFT, PLAY_TOP, PLAY_WIDTH, PLAY_HEIGHT, MINT, 1);
  centered_label(canvas, 498, 26, 0x071421, "JUGAR");
  centered_label(canvas, 557, 15, WHITE, "Pulsa Enter o Espacio");
}

void draw_playfield(cairo_t *canvas, const Game *game, int audio_available,
                    int music_muted, const char *overlay, const char *hint) {
  rect(canvas, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0x071421, 1);
  rect(canvas, BOARD_LEFT - 2, BOARD_TOP - 2, CELL_SIZE * BOARD_COLUMNS + 4,
       CELL_SIZE * BOARD_ROWS + 4, 0x266071, 1);
  cairo_save(canvas);
  cairo_rectangle(canvas, BOARD_LEFT, BOARD_TOP, CELL_SIZE * BOARD_COLUMNS,
                  CELL_SIZE * BOARD_ROWS);
  cairo_clip(canvas);
  landscape(canvas, 1);
  draw_board(canvas, game);
  if (game->screen != GAME_OVER_SCREEN && !game->row_clear.row_count) {
    const Block *active = &game->active_block;
    int landing_row = block_landing(*active, game->board);
    int pixel_x = BOARD_LEFT + active->x * CELL_SIZE;
    draw_block(canvas, active, pixel_x, BOARD_TOP + landing_row * CELL_SIZE, 1);
    draw_block(canvas, active, pixel_x, BOARD_TOP + active->y * CELL_SIZE, 0);
  }
  if (overlay) {
    rect(canvas, BOARD_LEFT, BOARD_TOP, 324, 648, 0x030c19, .78);
    label(canvas, 73, 337, 26, WHITE, overlay);
    label(canvas, 100, 377, 16, MINT, hint);
  }
  cairo_restore(canvas);
  label(canvas, 373, 61, 36, WHITE, "ÓRBITA");
  disk(canvas, 536, 48, 17, GOLD, 1);
  disk(canvas, 542, 43, 14, 0x071421, 1);
  rect(canvas, 374, 83, 182, 1, FADE, .3);
  char display_text[64];
  label(canvas, 374, 115, 14, MINT, "PUNTOS");
  snprintf(display_text, sizeof display_text, "%07d", game->score);
  label(canvas, 372, 153, 34, WHITE, display_text);
  LevelProgress progress = game_progress(game);
  snprintf(display_text, sizeof display_text, "FILAS %03d  NIV %02d",
           game->total_rows_cleared, progress.level);
  label(canvas, 374, 174, 16, FADE, display_text);
  snprintf(display_text, sizeof display_text, "%d/%d", progress.rows_cleared,
           progress.rows_required);
  label(canvas, 374, 197, 13, MINT, display_text);
  rect(canvas, 424, 188, 132, 6, FADE, .25);
  rect(canvas, 424, 188, 132 * progress.rows_cleared / progress.rows_required,
       6, MINT, 1);
  rect(canvas, 374, 210, 182, 126, 0x102839, 1);
  label(canvas, 391, 237, 14, MINT, "SIGUIENTE");
  int preview_columns = 1, preview_rows = 1;
  for (int cell_index = 0; cell_index < game->next_block.cell_count;
       cell_index++) {
    if (game->next_block.cells[cell_index].x >= preview_columns)
      preview_columns = game->next_block.cells[cell_index].x + 1;
    if (game->next_block.cells[cell_index].y >= preview_rows)
      preview_rows = game->next_block.cells[cell_index].y + 1;
  }
  draw_block(canvas, &game->next_block, 465 - preview_columns * CELL_SIZE / 2,
             286 - preview_rows * CELL_SIZE / 2, 0);
  int turns_until_moon =
      (MOON_INTERVAL - game->turn % MOON_INTERVAL) % MOON_INTERVAL;
  snprintf(display_text, sizeof display_text, "LUNA EN %d", turns_until_moon);
  label(canvas, 374, 369, 15, GOLD,
        turns_until_moon ? display_text : "LUNA ACTIVA");
  for (int moon_segment = 0; moon_segment < MOON_INTERVAL; moon_segment++)
    rect(canvas, 374 + moon_segment * 23, 382, 19, 5, GOLD,
         moon_segment < MOON_INTERVAL - turns_until_moon ? 1 : .18);
  label(canvas, 374, 411, 13, FADE, "Borra una columna");
  const char *keys[] = {"← →", "↑", "↓", "ESPACIO", "P", "M"};
  const char *actions[] = {
      "Mover",
      "Girar",
      "Bajar",
      "Soltar",
      "Pausa",
      !audio_available ? "Sin audio" : music_muted ? "Silencio" : "Música"};
  for (int control_index = 0; control_index < 6; control_index++) {
    label(canvas, 374, 455 + 26 * control_index, 15, MINT, keys[control_index]);
    label(canvas, 462, 455 + 26 * control_index, 15, WHITE,
          actions[control_index]);
  }
  rect(canvas, RESTART_LEFT, RESTART_TOP, RESTART_WIDTH, RESTART_HEIGHT,
       0x137579, 1);
  label(canvas, 398, 651, 16, WHITE, "R   REINICIAR");
}
