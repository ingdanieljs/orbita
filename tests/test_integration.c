#include "test_integration.h"
#include "input.h"
#include "musica.h"
#include "render.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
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
  int initial_column = manager.game.active_block.x;
  SDL_Event event = {.key = {.type = SDL_EVENT_KEY_DOWN}};
  event.key.key = SDLK_LEFT;
  event.key.repeat = true;
  InputResult result = handle_event(&manager, &event, NULL);
  assert(result == INPUT_REDRAW &&
         manager.game.active_block.x == initial_column - 1);
  event.key.key = SDLK_P;
  result = handle_event(&manager, &event, NULL);
  assert(result == INPUT_IGNORED && manager.game.screen == GAME_SCREEN);
  event.key.repeat = false;
  result = handle_event(&manager, &event, NULL);
  assert(result == INPUT_REDRAW && manager.game.screen == PAUSE_SCREEN);
  event.key.key = SDLK_M;
  result = handle_event(&manager, &event, NULL);
  assert(result == INPUT_TOGGLE_MUSIC);
  event.key.key = SDLK_ESCAPE;
  result = handle_event(&manager, &event, NULL);
  assert(result == INPUT_QUIT);
  assert(restart_button_contains(374, 619));
  assert(!restart_button_contains(556, 619));
  assert(!restart_button_contains(374, 670));
}

static void test_start_screen(SDL_Renderer *renderer) {
  SceneManager manager = {.game = {.screen = START_SCREEN}};
  int changed = scene_update(&manager, 60000);
  assert(!changed && manager.game.turn == 0);
  SDL_Event event = {.key = {.type = SDL_EVENT_KEY_DOWN}};
  event.key.key = SDLK_R;
  InputResult result = handle_event(&manager, &event, renderer);
  assert(result == INPUT_IGNORED && manager.game.screen == START_SCREEN);
  event.key.key = SDLK_ESCAPE;
  result = handle_event(&manager, &event, renderer);
  assert(result == INPUT_QUIT);

  const SDL_Keycode start_keys[] = {SDLK_SPACE, SDLK_RETURN, SDLK_KP_ENTER};
  for (size_t key_index = 0; key_index < SDL_arraysize(start_keys);
       key_index++) {
    manager.game = (Game){.screen = START_SCREEN};
    event.key.key = start_keys[key_index];
    result = handle_event(&manager, &event, renderer);
    assert(result == INPUT_REDRAW && manager.game.screen == GAME_SCREEN);
    assert(manager.game.turn == 1 && manager.game.score == 0 &&
           manager.game.active_block.y == 0);
  }

  manager.game = (Game){.screen = START_SCREEN};
  event = (SDL_Event){.button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN}};
  event.button.button = SDL_BUTTON_LEFT;
  event.button.x = WINDOW_WIDTH / 2;
  event.button.y = 100;
  result = handle_event(&manager, &event, renderer);
  assert(result == INPUT_IGNORED && manager.game.screen == START_SCREEN);
  event.button.y = 490;
  result = handle_event(&manager, &event, renderer);
  assert(result == INPUT_REDRAW && manager.game.screen == GAME_SCREEN &&
         manager.game.turn == 1);
}

static void test_transitions(Application *app) {
  SceneManager *manager = &app->scenes;
  Game *game = &manager->game;
  assert(!app->music_enabled);
  scene_input(manager, (InputEvent){.command = KEY_ENTER}, 0);
  assert(game->screen == GAME_SCREEN && app->music_enabled && app->bpm == 120);
  scene_input(manager, (InputEvent){.command = FOCUS_LOST}, 100);
  assert(game->screen == PAUSE_SCREEN && !app->music_enabled);
  scene_input(manager, (InputEvent){.command = KEY_SPACE}, 200);
  int changed = scene_update(manager, 5000);
  assert(!changed && game->turn == 1 && game->active_block.y == 0);
  scene_input(manager, (InputEvent){.command = KEY_PAUSE}, 5000);
  assert(game->screen == GAME_SCREEN && app->music_enabled);
  changed = scene_update(manager, 5001);
  assert(!changed && game->active_block.y == 0);

  game->total_rows_cleared = 4;
  game->active_block = block_create(BAR);
  game->active_block.x = 0;
  for (int column = 3; column < BOARD_COLUMNS; column++)
    game->board[BOARD_ROWS - 1][column] = PAIR;
  app->needs_redraw = 0;
  scene_input(manager, (InputEvent){.command = KEY_SPACE}, 5100);
  assert(app->needs_redraw && game->score == 2 * (BOARD_ROWS - 1));
  scene_update(manager, 5100 + FLASH_MS + FADE_MS + FALL_MS);
  assert(game_level(game) == 2 && app->bpm == 130);

  game->active_block = block_create(PAIR);
  game->active_block.y = BOARD_ROWS - 1;
  game->next_block = block_create(BAR);
  game->board[0][game->next_block.x] = SQUARE;
  scene_update(manager, 7000);
  assert(game->screen == GAME_OVER_SCREEN && !app->music_enabled);
  scene_input(manager, (InputEvent){.command = KEY_PAUSE}, 7100);
  assert(game->screen == GAME_OVER_SCREEN);
  scene_input(manager, (InputEvent){.command = KEY_RESTART}, 7200);
  assert(game->screen == GAME_SCREEN && game->score == 0);
  assert(app->music_enabled && app->bpm == 120);
}

void test_integration(Application *app) {
  Game *game = &app->scenes.game;
  cairo_t *canvas = app->display.canvas;
  SDL_Renderer *renderer = app->display.renderer;
  assert(app->audio.stream);
  assert(game->screen == START_SCREEN);
  scene_render(&app->scenes, canvas, 1, 0);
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
  scene_render(&app->scenes, canvas, 1, 0);
  game_update(game, game->last_update_ms + FADE_MS + FALL_MS);
  assert(game->total_rows_cleared == 1 && game->board[BOARD_ROWS - 1][0] == 0);
  game->active_block = block_create(MOON);
  game->active_block.x = 1;
  game->board[15][1] = game->board[16][1] = game->board[16][2] = 2;
  game_action(game, HARD_DROP, 0);
  assert(!game->board[15][1] && !game->board[16][1] && game->board[16][2]);
  game_restart(game, 0);
  game->active_block = block_create(BAR);
  game_action(game, ROTATE, 0);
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
  scene_render(&app->scenes, canvas, 1, 0);
  assert(game->turn == 1 && game->total_rows_cleared == 0);
  game_update(game, game->last_update_ms + FALL_MS - FALL_MS / 2);
  assert(game->turn == 2 && game->total_rows_cleared == 2 &&
         game->score == 400 + 2 * (BOARD_ROWS - 3));
  assert(game->board[BOARD_ROWS - 2][0] == 4 &&
         game->board[BOARD_ROWS - 1][3] == 1 &&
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
  application_render(app);
  int status = cairo_surface_write_to_png(app->display.surface, "prueba.png");
  assert(!status);
  puts("Pruebas OK");
}
