#include "theme.h"
#include <math.h>
#include <stdio.h>

// Tablero a la izquierda y panel de información a la derecha. Todas las
// coordenadas están en unidades lógicas de la ventana.
enum {
  BOARD_WIDTH = BOARD_COLUMNS * CELL_SIZE,
  BOARD_HEIGHT = BOARD_ROWS * CELL_SIZE,
  BOARD_FRAME = 2,

  PANEL_LEFT = BOARD_LEFT + BOARD_WIDTH + 28,
  PANEL_WIDTH = 182,
  PANEL_RIGHT = PANEL_LEFT + PANEL_WIDTH,

  TITLE_BASELINE = 61,
  DIVIDER_TOP = 83,
  SCORE_LABEL_BASELINE = 115,
  SCORE_BASELINE = 153,
  ROWS_BASELINE = 174,
  PROGRESS_BASELINE = 197,
  PROGRESS_BAR_LEFT = PANEL_LEFT + 50,
  PROGRESS_BAR_TOP = 188,
  PROGRESS_BAR_HEIGHT = 6,

  NEXT_TOP = 210,
  NEXT_HEIGHT = 126,
  NEXT_CENTER_X = PANEL_LEFT + 91,
  NEXT_CENTER_Y = 286,

  MOON_LABEL_BASELINE = 369,
  MOON_METER_TOP = 382,
  MOON_SEGMENT_WIDTH = 19,
  MOON_SEGMENT_STEP = 23,
  MOON_HINT_BASELINE = 411,

  CONTROLS_BASELINE = 452,
  CONTROLS_STEP = 23,
  CONTROLS_ACTION_LEFT = PANEL_LEFT + 88,

  RESTART_LEFT = PANEL_LEFT,
  RESTART_TOP = 619,
  RESTART_WIDTH = PANEL_WIDTH,
  RESTART_HEIGHT = 51,

  PLAY_WIDTH = 224,
  PLAY_HEIGHT = 60,
  PLAY_LEFT = (WINDOW_WIDTH - PLAY_WIDTH) / 2,
  PLAY_TOP = 459
};

static const unsigned BACKGROUND = 0x071421, BUTTON = 0x137579,
                      FRAME = 0x266071, NEXT_BACKGROUND = 0x102839,
                      OVERLAY = 0x030c19, COLLISION = 0xff4d5e;

int restart_button_contains(double pixel_x, double pixel_y) {
  return pixel_x >= RESTART_LEFT && pixel_x < RESTART_LEFT + RESTART_WIDTH &&
         pixel_y >= RESTART_TOP && pixel_y < RESTART_TOP + RESTART_HEIGHT;
}

int play_button_contains(double pixel_x, double pixel_y) {
  return pixel_x >= PLAY_LEFT && pixel_x < PLAY_LEFT + PLAY_WIDTH &&
         pixel_y >= PLAY_TOP && pixel_y < PLAY_TOP + PLAY_HEIGHT;
}

static void draw_block(cairo_t *canvas, const Block *block, int origin_x,
                       int origin_y, int is_ghost) {
  for (int cell_index = 0; cell_index < block->cell_count; cell_index++) {
    Point cell = block->cells[cell_index];
    tile(canvas, origin_x + cell.x * CELL_SIZE, origin_y + cell.y * CELL_SIZE,
         block->kind, is_ghost);
  }
}

// Escribe el texto centrado en la franja horizontal [left, left + width).
static void centered_label(cairo_t *canvas, int left, int width, int baseline,
                           int size, unsigned color, const char *text) {
  cairo_text_extents_t bounds = text_bounds(canvas, size, text);
  label(canvas,
        (int)round(left + (width - bounds.width) / 2 - bounds.x_bearing),
        baseline, size, color, text);
}

static void right_label(cairo_t *canvas, int right, int baseline, int size,
                        unsigned color, const char *text) {
  cairo_text_extents_t bounds = text_bounds(canvas, size, text);
  label(canvas, (int)round(right - bounds.x_advance), baseline, size, color,
        text);
}

void draw_start_screen(cairo_t *canvas) {
  const int center = WINDOW_WIDTH / 2, emblem_y = 175;
  cairo_save(canvas);
  cairo_scale(canvas, WINDOW_WIDTH / (double)BOARD_WIDTH,
              WINDOW_HEIGHT / (double)BOARD_HEIGHT);
  cairo_translate(canvas, -BOARD_LEFT, -BOARD_TOP);
  landscape(canvas, 0);
  cairo_restore(canvas);

  disk(canvas, center, emblem_y, 106, MINT, .035);
  disk(canvas, center, emblem_y, 87, MINT, .06);
  cairo_save(canvas);
  cairo_translate(canvas, center, emblem_y);
  cairo_rotate(canvas, -.32);
  cairo_scale(canvas, 1, .43);
  ink(canvas, MINT, .52);
  cairo_set_line_width(canvas, 2);
  cairo_arc(canvas, 0, 0, 159, 0, TAU);
  cairo_stroke(canvas);
  cairo_restore(canvas);
  cairo_save(canvas);
  cairo_translate(canvas, center, emblem_y);
  cairo_scale(canvas, 5.6, 5.6);
  emblem(canvas, MOON);
  cairo_restore(canvas);
  tile(canvas, center - 169, 207, BAR, 0);
  tile(canvas, center + 133, 107, SQUARE, 0);
  tile(canvas, center + 64, 196, ZIGZAG, 0);
  ink(canvas, WHITE, .9);
  star(canvas, 180, 98, 8);
  star(canvas, 437, 238, 6);
  centered_label(canvas, 0, WINDOW_WIDTH, 359, 84, WHITE, "ÓRBITA");

  rect(canvas, PLAY_LEFT, PLAY_TOP + 4, PLAY_WIDTH, PLAY_HEIGHT, BUTTON, 1);
  rect(canvas, PLAY_LEFT, PLAY_TOP, PLAY_WIDTH, PLAY_HEIGHT, MINT, 1);
  centered_label(canvas, 0, WINDOW_WIDTH, PLAY_TOP + 39, 26, BACKGROUND,
                 "JUGAR");
  centered_label(canvas, 0, WINDOW_WIDTH, PLAY_TOP + 98, 15, WHITE,
                 "Pulsa Enter o Espacio");
}

// Muestra sobre el overlay la pieza que no cupo al aparecer y marca en rojo
// las celdas donde choca con el tablero.
static void draw_blocked_piece(cairo_t *canvas, const Game *game) {
  const Block *blocked = &game->active_block;
  draw_block(canvas, blocked, BOARD_LEFT + blocked->x * CELL_SIZE,
             BOARD_TOP + blocked->y * CELL_SIZE, 0);
  for (int cell_index = 0; cell_index < blocked->cell_count; cell_index++) {
    int column = blocked->x + blocked->cells[cell_index].x;
    int row = blocked->y + blocked->cells[cell_index].y;
    if (!game->board[row][column])
      continue;
    cairo_save(canvas);
    cairo_translate(canvas, BOARD_LEFT + column * CELL_SIZE + CELL_SIZE / 2,
                    BOARD_TOP + row * CELL_SIZE + CELL_SIZE / 2);
    outline(canvas);
    ink(canvas, COLLISION, 1);
    cairo_set_line_width(canvas, 3);
    cairo_stroke(canvas);
    cairo_restore(canvas);
  }
}

static void draw_field(cairo_t *canvas, const Game *game, const char *overlay,
                       const char *hint) {
  rect(canvas, BOARD_LEFT - BOARD_FRAME, BOARD_TOP - BOARD_FRAME,
       BOARD_WIDTH + 2 * BOARD_FRAME, BOARD_HEIGHT + 2 * BOARD_FRAME, FRAME, 1);
  cairo_save(canvas);
  cairo_rectangle(canvas, BOARD_LEFT, BOARD_TOP, BOARD_WIDTH, BOARD_HEIGHT);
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
    const int middle = BOARD_TOP + BOARD_HEIGHT / 2;
    rect(canvas, BOARD_LEFT, BOARD_TOP, BOARD_WIDTH, BOARD_HEIGHT, OVERLAY,
         .78);
    centered_label(canvas, BOARD_LEFT, BOARD_WIDTH, middle - 9, 26, WHITE,
                   overlay);
    centered_label(canvas, BOARD_LEFT, BOARD_WIDTH, middle + 31, 16, MINT,
                   hint);
  }
  if (game->screen == GAME_OVER_SCREEN)
    draw_blocked_piece(canvas, game);
  cairo_restore(canvas);
}

static void draw_score(cairo_t *canvas, const Game *game, const Hud *hud) {
  char text[64];
  label(canvas, PANEL_LEFT - 1, TITLE_BASELINE, 36, WHITE, "ÓRBITA");
  disk(canvas, PANEL_RIGHT - 20, 48, 17, GOLD, 1);
  disk(canvas, PANEL_RIGHT - 14, 43, 14, BACKGROUND, 1);
  rect(canvas, PANEL_LEFT, DIVIDER_TOP, PANEL_WIDTH, 1, FADE, .3);

  label(canvas, PANEL_LEFT, SCORE_LABEL_BASELINE, 14, MINT, "PUNTOS");
  snprintf(text, sizeof text, "MEJOR %07d", hud->best_score);
  right_label(canvas, PANEL_RIGHT, SCORE_LABEL_BASELINE, 12, FADE, text);
  snprintf(text, sizeof text, "%07d", game->score);
  label(canvas, PANEL_LEFT - 2, SCORE_BASELINE, 34, WHITE, text);

  LevelProgress progress = game_progress(game);
  snprintf(text, sizeof text, "FILAS %03d  NIV %02d", game->total_rows_cleared,
           progress.level);
  label(canvas, PANEL_LEFT, ROWS_BASELINE, 16, FADE, text);
  snprintf(text, sizeof text, "%d/%d", progress.rows_cleared,
           progress.rows_required);
  label(canvas, PANEL_LEFT, PROGRESS_BASELINE, 13, MINT, text);
  const int bar_width = PANEL_RIGHT - PROGRESS_BAR_LEFT;
  rect(canvas, PROGRESS_BAR_LEFT, PROGRESS_BAR_TOP, bar_width,
       PROGRESS_BAR_HEIGHT, FADE, .25);
  rect(canvas, PROGRESS_BAR_LEFT, PROGRESS_BAR_TOP,
       bar_width * progress.rows_cleared / progress.rows_required,
       PROGRESS_BAR_HEIGHT, MINT, 1);
}

static void draw_next(cairo_t *canvas, const Game *game) {
  rect(canvas, PANEL_LEFT, NEXT_TOP, PANEL_WIDTH, NEXT_HEIGHT, NEXT_BACKGROUND,
       1);
  label(canvas, PANEL_LEFT + 17, NEXT_TOP + 27, 14, MINT, "SIGUIENTE");
  const Block *next = &game->next_block;
  int columns = 1, rows = 1;
  for (int cell_index = 0; cell_index < next->cell_count; cell_index++) {
    if (next->cells[cell_index].x >= columns)
      columns = next->cells[cell_index].x + 1;
    if (next->cells[cell_index].y >= rows)
      rows = next->cells[cell_index].y + 1;
  }
  draw_block(canvas, next, NEXT_CENTER_X - columns * CELL_SIZE / 2,
             NEXT_CENTER_Y - rows * CELL_SIZE / 2, 0);
}

static void draw_moon_meter(cairo_t *canvas, const Game *game) {
  char text[32];
  int turns_until_moon =
      (MOON_INTERVAL - game->turn % MOON_INTERVAL) % MOON_INTERVAL;
  snprintf(text, sizeof text, "LUNA EN %d", turns_until_moon);
  label(canvas, PANEL_LEFT, MOON_LABEL_BASELINE, 15, GOLD,
        turns_until_moon ? text : "LUNA ACTIVA");
  for (int segment = 0; segment < MOON_INTERVAL; segment++)
    rect(canvas, PANEL_LEFT + segment * MOON_SEGMENT_STEP, MOON_METER_TOP,
         MOON_SEGMENT_WIDTH, 5, GOLD,
         segment < MOON_INTERVAL - turns_until_moon ? 1 : .18);
  label(canvas, PANEL_LEFT, MOON_HINT_BASELINE, 13, FADE, "Borra una columna");
}

static void draw_controls(cairo_t *canvas, const Hud *hud) {
  const char *const controls[][2] = {
      {"← →", "Mover"},
      {"↑ X", "Girar ↻"},
      {"Z", "Girar ↺"},
      {"↓", "Bajar"},
      {"ESPACIO", "Soltar"},
      {"P", "Pausa"},
      {"M", !hud->audio_available ? "Sin audio"
            : hud->muted          ? "Silencio"
                                  : "Sonido"},
  };
  for (size_t index = 0; index < sizeof controls / sizeof *controls; index++) {
    int baseline = CONTROLS_BASELINE + CONTROLS_STEP * (int)index;
    label(canvas, PANEL_LEFT, baseline, 15, MINT, controls[index][0]);
    label(canvas, CONTROLS_ACTION_LEFT, baseline, 15, WHITE,
          controls[index][1]);
  }
  rect(canvas, RESTART_LEFT, RESTART_TOP, RESTART_WIDTH, RESTART_HEIGHT, BUTTON,
       1);
  centered_label(canvas, RESTART_LEFT, RESTART_WIDTH, RESTART_TOP + 32, 16,
                 WHITE, "R   REINICIAR");
}

void draw_playfield(cairo_t *canvas, const Game *game, const Hud *hud,
                    const char *overlay, const char *hint) {
  rect(canvas, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, BACKGROUND, 1);
  draw_field(canvas, game, overlay, hint);
  draw_score(canvas, game, hud);
  draw_next(canvas, game);
  draw_moon_meter(canvas, game);
  draw_controls(canvas, hud);
}
