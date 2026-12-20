// Genera las imágenes del README con el mismo dibujo del juego: la portada
// (1280×640, el tamaño de la vista previa social de GitHub) y los fotogramas
// de un GIF en el que una IA sencilla juega sola.
//
// Uso: screenshots <carpeta de la portada> <carpeta de los fotogramas>
#include "theme.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
  FRAME_MS = 50, // 20 fotogramas por segundo
  DEMO_FRAMES = 320,
  BANNER_WIDTH = 1280,
  BANNER_HEIGHT = 640
};

typedef struct {
  cairo_surface_t *surface;
  cairo_t *canvas;
  const char *folder;
  int frame;
} Recorder;

static const Hud hud = {.audio_available = 1, .best_score = 17340};

// IA: prueba cada giro y columna, y elige la jugada que deja el tablero más
// bajo, liso y sin huecos.
typedef struct {
  int rotations, column;
  double score;
} Plan;

static double evaluate(const Board board, int rows_cleared) {
  int aggregate = 0, holes = 0, bumpiness = 0, previous = -1;
  for (int column = 0; column < BOARD_COLUMNS; column++) {
    int height = 0;
    for (int row = 0; row < BOARD_ROWS; row++) {
      if (board[row][column]) {
        if (!height)
          height = BOARD_ROWS - row;
      } else if (height) {
        holes++;
      }
    }
    aggregate += height;
    if (previous >= 0)
      bumpiness += abs(height - previous);
    previous = height;
  }
  return .76 * rows_cleared - .51 * aggregate - .36 * holes - .18 * bumpiness;
}

static Plan plan_move(const Game *game) {
  Plan best = {.score = -1e9};
  Block rotated = game->active_block;
  for (int rotations = 0; rotations < 4; rotations++) {
    if (rotations && !block_rotate(&rotated, game->board, CLOCKWISE))
      break;
    for (int column = 0; column < BOARD_COLUMNS; column++) {
      Block block = rotated;
      int step = column < block.x ? -1 : 1;
      while (block.x != column && block_move(&block, game->board, step, 0)) {
      }
      if (block.x != column)
        continue;
      Board board;
      memcpy(board, game->board, sizeof board);
      block.y = block_landing(block, board);
      LockResult result = block.on_lock(&block, board);
      RowClear plan;
      board_find_full_rows(board, result.first_row, result.row_count, &plan);
      if (plan.row_count)
        board_compact(board, &plan);
      double score = evaluate(board, plan.row_count);
      if (score > best.score)
        best = (Plan){rotations, column, score};
    }
  }
  return best;
}

static void capture(Recorder *recorder, const SceneManager *manager) {
  scene_render(manager, recorder->canvas, &hud);
  char path[512];
  snprintf(path, sizeof path, "%s/%04d.png", recorder->folder,
           recorder->frame++);
  cairo_surface_write_to_png(recorder->surface, path);
}

// Avanza el reloj del juego un fotograma y lo guarda.
static void tick(Recorder *recorder, SceneManager *manager, uint64_t *now_ms,
                 int frames) {
  for (int frame = 0; frame < frames && recorder->frame < DEMO_FRAMES;
       frame++) {
    *now_ms += FRAME_MS;
    game_update(&manager->game, *now_ms);
    capture(recorder, manager);
  }
}

// Rellena las filas de abajo con huecos para que haya filas que completar.
static void scatter_rubble(Game *game) {
  for (int row = BOARD_ROWS - 5; row < BOARD_ROWS; row++) {
    int gap = rand() % BOARD_COLUMNS;
    for (int column = 0; column < BOARD_COLUMNS; column++)
      if (column != gap && column != (gap + 4) % BOARD_COLUMNS)
        game->board[row][column] = BAR + rand() % NORMAL_KIND_COUNT;
  }
}

static Game record_demo(const char *folder) {
  Recorder recorder = {.surface = cairo_image_surface_create(
                           CAIRO_FORMAT_ARGB32, WINDOW_WIDTH, WINDOW_HEIGHT),
                       .folder = folder};
  recorder.canvas = cairo_create(recorder.surface);
  SceneManager manager = {0};
  Game *game = &manager.game;
  Game showcase = {0};
  uint64_t now_ms = 0;
  game_restart(game, now_ms);
  scatter_rubble(game);
  while (recorder.frame < DEMO_FRAMES) {
    if (game->screen == GAME_OVER_SCREEN) {
      tick(&recorder, &manager, &now_ms, 20);
      game_restart(game, now_ms);
      scatter_rubble(game);
    }
    Plan plan = plan_move(game);
    tick(&recorder, &manager, &now_ms, 2);
    for (int rotation = 0; rotation < plan.rotations; rotation++) {
      game_action(game, ROTATE_RIGHT, now_ms);
      tick(&recorder, &manager, &now_ms, 2);
    }
    for (int attempt = 0;
         attempt < BOARD_COLUMNS && game->active_block.x != plan.column;
         attempt++) {
      game_action(game,
                  plan.column < game->active_block.x ? MOVE_LEFT : MOVE_RIGHT,
                  now_ms);
      tick(&recorder, &manager, &now_ms, 1);
    }
    int landing = block_landing(game->active_block, game->board);
    for (int row = 0; row < 3 && game->active_block.y < landing - 1; row++) {
      game_action(game, SOFT_DROP, now_ms);
      tick(&recorder, &manager, &now_ms, 1);
      // La portada usa un momento con la pieza en el aire y algo de juego.
      if (!showcase.turn && game->turn >= 10 && game->score > 0)
        showcase = *game;
    }
    game_action(game, HARD_DROP, now_ms);
    tick(&recorder, &manager, &now_ms, 1);
    while (game->row_clear.row_count && recorder.frame < DEMO_FRAMES)
      tick(&recorder, &manager, &now_ms, 1);
  }
  cairo_destroy(recorder.canvas);
  cairo_surface_destroy(recorder.surface);
  return showcase.turn ? showcase : *game;
}

static void rounded_rectangle(cairo_t *canvas, double x, double y, double width,
                              double height, double radius) {
  cairo_new_sub_path(canvas);
  cairo_arc(canvas, x + width - radius, y + radius, radius, -TAU / 4, 0);
  cairo_arc(canvas, x + width - radius, y + height - radius, radius, 0,
            TAU / 4);
  cairo_arc(canvas, x + radius, y + height - radius, radius, TAU / 4, TAU / 2);
  cairo_arc(canvas, x + radius, y + radius, radius, TAU / 2, TAU * 3 / 4);
  cairo_close_path(canvas);
}

static void draw_banner(const char *path, const Game *showcase) {
  cairo_surface_t *surface = cairo_image_surface_create(
      CAIRO_FORMAT_ARGB32, BANNER_WIDTH, BANNER_HEIGHT);
  cairo_t *canvas = cairo_create(surface);

  // Fondo: cielo, estrellas y montañas con los colores del paisaje del juego.
  cairo_pattern_t *sky = cairo_pattern_create_linear(0, 0, 0, BANNER_HEIGHT);
  cairo_pattern_add_color_stop_rgb(sky, 0, .02, .06, .12);
  cairo_pattern_add_color_stop_rgb(sky, .7, .07, .2, .26);
  cairo_pattern_add_color_stop_rgb(sky, 1, .04, .09, .17);
  cairo_set_source(canvas, sky);
  cairo_paint(canvas);
  cairo_pattern_destroy(sky);
  for (int index = 1; index < 240; index++)
    disk(canvas, (index * 389) % BANNER_WIDTH,
         (index * index * 71) % (BANNER_HEIGHT - 120), index % 9 ? .8 : 1.6,
         WHITE, .3);
  for (int layer = 0; layer < 3; layer++) {
    ink(canvas, 0x061127, .45 + layer * .17);
    cairo_move_to(canvas, 0, BANNER_HEIGHT);
    for (int x = 0; x <= BANNER_WIDTH; x += 4)
      cairo_line_to(canvas, x,
                    420 + 70 * layer + 38 * sin(x * .009 + layer * 4) +
                        16 * cos(x * .023 + layer) + 4 * sin(x * .13));
    cairo_line_to(canvas, BANNER_WIDTH, BANNER_HEIGHT);
    cairo_fill(canvas);
  }

  // Izquierda: emblema, título y lema.
  const double emblem_x = 300, emblem_y = 205;
  disk(canvas, emblem_x, emblem_y, 112, MINT, .035);
  disk(canvas, emblem_x, emblem_y, 90, MINT, .06);
  cairo_save(canvas);
  cairo_translate(canvas, emblem_x, emblem_y);
  cairo_rotate(canvas, -.32);
  cairo_scale(canvas, 1, .43);
  ink(canvas, MINT, .52);
  cairo_set_line_width(canvas, 2);
  cairo_arc(canvas, 0, 0, 170, 0, TAU);
  cairo_stroke(canvas);
  cairo_restore(canvas);
  cairo_save(canvas);
  cairo_translate(canvas, emblem_x, emblem_y);
  cairo_scale(canvas, 5.8, 5.8);
  emblem(canvas, MOON);
  cairo_restore(canvas);
  tile(canvas, (int)emblem_x - 186, 222, BAR, 0);
  tile(canvas, (int)emblem_x + 140, 110, SQUARE, 0);
  tile(canvas, (int)emblem_x + 70, 214, ZIGZAG, 0);
  ink(canvas, WHITE, .9);
  star(canvas, emblem_x - 120, 110, 9);
  star(canvas, emblem_x + 165, 270, 7);

  cairo_text_extents_t bounds = text_bounds(canvas, 104, "ÓRBITA");
  label(canvas, (int)(emblem_x - bounds.width / 2 - bounds.x_bearing), 420, 104,
        WHITE, "ÓRBITA");
  const char *lines[] = {"Bloques que caen bajo la luna",
                         "Un juego de piezas hecho en C con SDL3 y Cairo"};
  const int sizes[] = {28, 18};
  const unsigned colors[] = {MINT, FADE};
  const int baselines[] = {472, 510};
  for (int line = 0; line < 2; line++) {
    bounds = text_bounds(canvas, sizes[line], lines[line]);
    label(canvas, (int)(emblem_x - bounds.width / 2 - bounds.x_bearing),
          baselines[line], sizes[line], colors[line], lines[line]);
  }

  // Derecha: una captura de la partida con marco y sombra.
  const double scale = 560. / WINDOW_HEIGHT;
  const double shot_width = WINDOW_WIDTH * scale, shot_height = 560;
  const double shot_x = BANNER_WIDTH - shot_width - 90, shot_y = 40;
  for (int layer = 1; layer <= 6; layer++) {
    rounded_rectangle(canvas, shot_x - layer * 2, shot_y - layer * 2 + 8,
                      shot_width + layer * 4, shot_height + layer * 4,
                      14 + layer * 2);
    ink(canvas, 0x000000, .06);
    cairo_fill(canvas);
  }
  cairo_save(canvas);
  rounded_rectangle(canvas, shot_x, shot_y, shot_width, shot_height, 14);
  cairo_clip(canvas);
  cairo_translate(canvas, shot_x, shot_y);
  cairo_scale(canvas, scale, scale);
  SceneManager manager = {.game = *showcase};
  scene_render(&manager, canvas, &hud);
  cairo_restore(canvas);
  rounded_rectangle(canvas, shot_x, shot_y, shot_width, shot_height, 14);
  ink(canvas, 0x266071, 1);
  cairo_set_line_width(canvas, 2);
  cairo_stroke(canvas);

  cairo_surface_write_to_png(surface, path);
  cairo_destroy(canvas);
  cairo_surface_destroy(surface);
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "Uso: %s <carpeta portada> <carpeta fotogramas>\n",
            argv[0]);
    return 1;
  }
  srand(7);
  Game showcase = record_demo(argv[2]);
  char path[512];
  snprintf(path, sizeof path, "%s/portada.png", argv[1]);
  draw_banner(path, &showcase);
  return 0;
}
