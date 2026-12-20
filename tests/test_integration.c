#include "application.h"
#include "input.h"
#include "music.h"
#include "record.h"
#include "render.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_music(void) {
  Music music = {0};
  float samples[1024];
  render_audio(&music, samples, sizeof samples / sizeof samples[0], 120);
  double pitch = music.voices[0].phase_increment;
  render_audio(&music, samples, sizeof samples / sizeof samples[0], 180);
  assert(music.clock_units == 1024 * (120 + 180));
  assert(music.voices[0].phase_increment == pitch);
  music = (Music){0};
  double energy = 0;
  for (int buffer_index = 0; buffer_index < 1050; buffer_index++) {
    render_audio(&music, samples, sizeof samples / sizeof samples[0], 210);
    for (int sample_index = 0; sample_index < 1024; sample_index++) {
      assert(fabs(samples[sample_index]) < 1);
      energy += samples[sample_index] * samples[sample_index];
    }
  }
  assert(energy > 100);
  assert(music.clock_units == (1050 * 1024 * 210) % (STEPS * 24 * TICK_UNITS));
}

static void test_controls(void) {
  SceneManager manager = {
      .game = {.screen = GAME_SCREEN, .active_block = block_create(BAR)}};
  KeyRepeat repeat = {0};
  const int start = 1000;
  int initial_column = manager.game.active_block.x;
  SDL_Event event = {.key = {.type = SDL_EVENT_KEY_DOWN}};
  event.key.key = SDLK_LEFT;
  event.key.repeat = true;
  InputResult result = handle_event(&manager, &repeat, &event, NULL, start);
  // La repetición del sistema operativo se ignora; el juego usa la suya.
  assert(result == INPUT_IGNORED &&
         manager.game.active_block.x == initial_column);
  event.key.repeat = false;
  result = handle_event(&manager, &repeat, &event, NULL, start);
  assert(result == INPUT_REDRAW &&
         manager.game.active_block.x == initial_column - 1);
  result = input_repeat(&manager, &repeat, start + SHIFT_DELAY_MS - 1);
  assert(result == INPUT_IGNORED &&
         manager.game.active_block.x == initial_column - 1);
  result = input_repeat(&manager, &repeat, start + SHIFT_DELAY_MS);
  assert(result == INPUT_REDRAW &&
         manager.game.active_block.x == initial_column - 2);
  input_repeat(&manager, &repeat, start + SHIFT_DELAY_MS + SHIFT_REPEAT_MS);
  assert(manager.game.active_block.x == initial_column - 3);
  event.type = SDL_EVENT_KEY_UP;
  handle_event(&manager, &repeat, &event, NULL, start + 300);
  input_repeat(&manager, &repeat, start + 1000);
  assert(manager.game.active_block.x == initial_column - 3);

  event.type = SDL_EVENT_KEY_DOWN;
  event.key.key = SDLK_P;
  event.key.repeat = true;
  result = handle_event(&manager, &repeat, &event, NULL, start);
  assert(result == INPUT_IGNORED && manager.game.screen == GAME_SCREEN);
  event.key.repeat = false;
  result = handle_event(&manager, &repeat, &event, NULL, start);
  assert(result == INPUT_REDRAW && manager.game.screen == PAUSE_SCREEN);
  event.key.key = SDLK_M;
  result = handle_event(&manager, &repeat, &event, NULL, start);
  assert(result == INPUT_TOGGLE_MUSIC);
  event.key.key = SDLK_ESCAPE;
  result = handle_event(&manager, &repeat, &event, NULL, start);
  assert(result == INPUT_QUIT);
  assert(restart_button_contains(374, 619));
  assert(!restart_button_contains(556, 619));
  assert(!restart_button_contains(374, 670));
}

static void test_start_screen(SDL_Renderer *renderer) {
  SceneManager manager = {.game = {.screen = START_SCREEN}};
  KeyRepeat repeat = {0};
  int changed = scene_update(&manager, 60000);
  assert(!changed && manager.game.turn == 0);
  SDL_Event event = {.key = {.type = SDL_EVENT_KEY_DOWN}};
  event.key.key = SDLK_R;
  InputResult result = handle_event(&manager, &repeat, &event, renderer, 0);
  assert(result == INPUT_IGNORED && manager.game.screen == START_SCREEN);
  event.key.key = SDLK_ESCAPE;
  result = handle_event(&manager, &repeat, &event, renderer, 0);
  assert(result == INPUT_QUIT);

  const SDL_Keycode start_keys[] = {SDLK_SPACE, SDLK_RETURN, SDLK_KP_ENTER};
  for (size_t key_index = 0; key_index < SDL_arraysize(start_keys);
       key_index++) {
    manager.game = (Game){.screen = START_SCREEN};
    event.key.key = start_keys[key_index];
    result = handle_event(&manager, &repeat, &event, renderer, 0);
    assert(result == INPUT_REDRAW && manager.game.screen == GAME_SCREEN);
    assert(manager.game.turn == 1 && manager.game.score == 0 &&
           manager.game.active_block.y == 0);
  }

  manager.game = (Game){.screen = START_SCREEN};
  event = (SDL_Event){.button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN}};
  event.button.button = SDL_BUTTON_LEFT;
  event.button.x = WINDOW_WIDTH / 2;
  event.button.y = 100;
  result = handle_event(&manager, &repeat, &event, renderer, 0);
  assert(result == INPUT_IGNORED && manager.game.screen == START_SCREEN);
  event.button.y = 490;
  result = handle_event(&manager, &repeat, &event, renderer, 0);
  assert(result == INPUT_REDRAW && manager.game.screen == GAME_SCREEN &&
         manager.game.turn == 1);
}

// Igual que el bucle principal: cada orden o actualización va seguida de una
// sincronización del motor con la partida.
static InputResult send(Application *app, Command command, uint64_t now_ms) {
  InputResult result =
      scene_input(&app->scenes, (InputEvent){.command = command}, now_ms);
  application_sync(app);
  return result;
}

static int advance(Application *app, uint64_t now_ms) {
  int changed = scene_update(&app->scenes, now_ms);
  application_sync(app);
  return changed;
}

static void test_transitions(Application *app) {
  Game *game = &app->scenes.game;
  assert(!app->music_enabled && app->best_score == 0);
  send(app, KEY_ENTER, 0);
  assert(game->screen == GAME_SCREEN && app->music_enabled && app->bpm == 120);
  send(app, FOCUS_LOST, 100);
  assert(game->screen == PAUSE_SCREEN && !app->music_enabled);
  send(app, KEY_SPACE, 200);
  int changed = advance(app, 5000);
  assert(!changed && game->turn == 1 && game->active_block.y == 0);
  send(app, KEY_PAUSE, 5000);
  assert(game->screen == GAME_SCREEN && app->music_enabled);
  changed = advance(app, 5001);
  assert(!changed && game->active_block.y == 0);

  game->total_rows_cleared = 4;
  game->active_block = block_create(BAR);
  game->active_block.x = 0;
  for (int column = 3; column < BOARD_COLUMNS; column++)
    game->board[BOARD_ROWS - 1][column] = PAIR;
  InputResult result = send(app, KEY_SPACE, 5100);
  assert(result == INPUT_REDRAW && game->score == 2 * (BOARD_ROWS - 1));
  assert(app->best_score == game->score && app->record_unsaved);
  assert(!game->events);
  advance(app, 5100 + FLASH_MS + FADE_MS + FALL_MS);
  assert(game_level(game) == 2 && app->bpm == 130);

  game->active_block = block_create(PAIR);
  game->active_block.y = BOARD_ROWS - 1;
  game->next_block = block_create(BAR);
  game->board[0][game->next_block.x] = SQUARE;
  advance(app, 7000);
  assert(game->screen == GAME_SCREEN);
  advance(app, 7000 + LOCK_DELAY_MS);
  assert(game->screen == GAME_OVER_SCREEN && !app->music_enabled);
  // Al terminar la partida el récord queda guardado.
  int best_score = app->best_score;
  assert(!app->record_unsaved && record_load() == best_score);
  send(app, KEY_PAUSE, 7100);
  assert(game->screen == GAME_OVER_SCREEN);
  send(app, KEY_RESTART, 7200);
  assert(game->screen == GAME_SCREEN && game->score == 0);
  assert(app->music_enabled && app->bpm == 120 &&
         app->best_score == best_score);
}

static void test_effects(void) {
  for (int sound = 0; sound < SOUND_COUNT; sound++) {
    Effects effects = {0};
    effects_play(&effects, sound);
    float samples[1024];
    double energy = 0;
    int buffers = 0;
    while (effects.voices[0].tones && buffers < 200) {
      for (int index = 0; index < 1024; index++)
        samples[index] = 0;
      effects_render(&effects, samples, 1024);
      for (int index = 0; index < 1024; index++) {
        assert(fabs(samples[index]) < 1);
        energy += samples[index] * samples[index];
      }
      buffers++;
    }
    // Todos los efectos suenan y terminan en menos de un segundo.
    assert(energy > 1 && buffers * 1024 < SAMPLE_RATE);
  }
}

static void test_integration(Application *app) {
  Game *game = &app->scenes.game;
  cairo_t *canvas = app->display.canvas;
  const Hud hud = {.audio_available = 1, .best_score = 1234};
  SDL_Renderer *renderer = app->display.renderer;
  assert(app->audio.stream);
  assert(game->screen == START_SCREEN);
  scene_render(&app->scenes, canvas, &hud);
  assert(cairo_status(canvas) == CAIRO_STATUS_SUCCESS);
  test_start_screen(renderer);
  test_controls();
  test_transitions(app);
  game_restart(game, 0);
  game->active_block = block_create(BAR);
  game->active_block.x = 6;
  for (int column = 0; column < 6; column++)
    game->board[BOARD_ROWS - 1][column] = 1;
  game_action(game, HARD_DROP, 0);
  assert(game->row_clear.row_count == 1 && game->total_rows_cleared == 0 &&
         game->turn == 1);
  game_action(game, HARD_DROP, 0);
  game_update(game, game->last_update_ms + FLASH_MS);
  assert(game->board[BOARD_ROWS - 1][6] && game->turn == 1);
  scene_render(&app->scenes, canvas, &hud);
  game_update(game, game->last_update_ms + FADE_MS + FALL_MS);
  assert(game->total_rows_cleared == 1 && game->board[BOARD_ROWS - 1][0] == 0);
  game->active_block = block_create(MOON);
  game->active_block.x = 1;
  game->board[15][1] = game->board[16][1] = game->board[16][2] = 2;
  game_action(game, HARD_DROP, 0);
  assert(!game->board[15][1] && !game->board[16][1] && game->board[16][2]);
  game_restart(game, 0);
  game->active_block = block_create(BAR);
  game_action(game, ROTATE_RIGHT, 0);
  int bar_column = game->active_block.x;
  for (int column = 0; column < BOARD_COLUMNS; column++)
    if (column != game->active_block.x)
      game->board[BOARD_ROWS - 1][column] =
          game->board[BOARD_ROWS - 3][column] = 2;
  game->board[BOARD_ROWS - 4][0] = 4;
  game_action(game, HARD_DROP, 0);
  assert(game->row_clear.row_count == 2 &&
         game->row_clear.drop_distance[BOARD_ROWS - 4] == 2 &&
         game->row_clear.drop_distance[BOARD_ROWS - 2] == 1);
  game_update(game, game->last_update_ms + FLASH_MS + FADE_MS + FALL_MS / 2);
  scene_render(&app->scenes, canvas, &hud);
  assert(game->turn == 1 && game->total_rows_cleared == 0);
  game_update(game, game->last_update_ms + FALL_MS - FALL_MS / 2);
  assert(game->turn == 2 && game->total_rows_cleared == 2 &&
         game->score == 400 + 2 * (BOARD_ROWS - 3));
  assert(game->board[BOARD_ROWS - 2][0] == 4 &&
         game->board[BOARD_ROWS - 1][bar_column] == BAR &&
         !game->board[BOARD_ROWS - 4][0]);
  game_restart(game, 0);
  for (int block_index = 0; block_index < 7; block_index++) {
    game->active_block.x = (block_index % 3) * 3;
    game_action(game, HARD_DROP, 0);
  }
  assert(game->active_block.kind == MOON);
  game_action(game, PAUSE, 0);
  int turn_before_pause = game->turn;
  game_action(game, HARD_DROP, 0);
  assert(turn_before_pause == game->turn);
  game_restart(game, 0);
  for (int drop_attempt = 0;
       drop_attempt < 100 && game->screen != GAME_OVER_SCREEN; drop_attempt++) {
    game_action(game, HARD_DROP, 0);
    if (game->row_clear.row_count)
      game_update(game, game->last_update_ms + FLASH_MS + FADE_MS + FALL_MS);
  }
  assert(game->screen == GAME_OVER_SCREEN);
  game_restart(game, 0);
  game->active_block = block_create(ZIGZAG);
  game->next_block = block_create(TEE);
  game->active_block.y = 3;
  int rows[3][BOARD_COLUMNS] = {{3, 0, 0, 0, 0, 0, 0, 4, 4},
                                {3, 3, 0, 0, 1, 1, 1, 4, 4},
                                {7, 7, 0, 2, 2, 5, 5, 5, 6}};
  memcpy(game->board + BOARD_ROWS - 3, rows, sizeof rows);
  test_music();
  test_effects();
  app->needs_redraw = 1;
  application_render(app);
  int status = cairo_surface_write_to_png(app->display.surface, "prueba.png");
  assert(!status);
  puts("Pruebas OK");
}

int main(void) {
  // Las pruebas nunca deben tocar el récord real del usuario.
  if (!SDL_getenv("XDG_DATA_HOME"))
    SDL_setenv_unsafe("XDG_DATA_HOME", "build/test-data", 1);
  music_compose();
  srand(1);
  Application app;
  if (!application_open(&app))
    return 1;
  record_save(0);
  app.best_score = 0;
  test_integration(&app);
  application_close(&app);
  return 0;
}
