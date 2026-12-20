#include "application.h"
#include "record.h"
#include "render.h"
#include <stdio.h>

int application_open(Application *app) {
  *app = (Application){.running = 1, .needs_redraw = 1};
  if (!display_open(&app->display, "Órbita", WINDOW_WIDTH, WINDOW_HEIGHT)) {
    fprintf(stderr, "%s\n", SDL_GetError());
    display_close(&app->display);
    return 0;
  }
  audio_open(&app->audio);
  app->scenes = (SceneManager){.game.screen = START_SCREEN};
  app->best_score = record_load();
  application_sync(app);
  return 1;
}

static void save_record(Application *app) {
  if (app->record_unsaved && record_save(app->best_score))
    app->record_unsaved = 0;
}

void application_sync(Application *app) {
  Game *game = &app->scenes.game;
  app->music_enabled = game->screen == GAME_SCREEN;
  app->bpm = game_pace(game).bpm;
  if (game->score > app->best_score) {
    app->best_score = game->score;
    app->record_unsaved = 1;
  }
  unsigned events = game->events;
  game->events = 0;
  if (events & GAME_EVENT_CLEAR)
    audio_play(&app->audio, SOUND_CLEAR);
  else if (events & GAME_EVENT_LOCK)
    audio_play(&app->audio, SOUND_LOCK);
  if (events & GAME_EVENT_MOON)
    audio_play(&app->audio, SOUND_MOON);
  if (events & GAME_EVENT_LEVEL_UP)
    audio_play(&app->audio, SOUND_LEVEL_UP);
  if (events & GAME_EVENT_GAME_OVER) {
    audio_play(&app->audio, SOUND_GAME_OVER);
    save_record(app);
  }
}

void application_process_events(Application *app) {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    InputResult result = handle_event(&app->scenes, &app->repeat, &event,
                                      app->display.renderer, SDL_GetTicks());
    if (result == INPUT_QUIT) {
      app->running = 0;
      break;
    }
    if (result == INPUT_RESIZE)
      display_resize(&app->display);
    if (result == INPUT_TOGGLE_MUSIC)
      app->audio.muted = !app->audio.muted;
    if (result != INPUT_IGNORED)
      app->needs_redraw = 1;
  }
  application_sync(app);
}

void application_update(Application *app) {
  uint64_t now_ms = SDL_GetTicks();
  if (input_repeat(&app->scenes, &app->repeat, now_ms) != INPUT_IGNORED)
    app->needs_redraw = 1;
  app->needs_redraw |= scene_update(&app->scenes, now_ms);
  application_sync(app);
  audio_update(&app->audio, app->music_enabled, app->bpm);
}

// Solo dibuja y presenta cuando algo cambió; la ventana conserva la imagen.
void application_render(Application *app) {
  if (!app->needs_redraw || !app->display.canvas)
    return;
  Hud hud = {.audio_available = app->audio.stream != NULL,
             .muted = app->audio.muted,
             .best_score = app->best_score};
  scene_render(&app->scenes, app->display.canvas, &hud);
  display_present(&app->display);
  app->needs_redraw = 0;
}

void application_wait(Application *app) {
  const uint64_t frame_ns = SDL_NS_PER_SECOND / 60;
  uint64_t now_ns = SDL_GetTicksNS();
  if (!app->next_frame_ns || now_ns > app->next_frame_ns + frame_ns)
    app->next_frame_ns = now_ns;
  app->next_frame_ns += frame_ns;
  if (app->next_frame_ns > now_ns)
    SDL_DelayPrecise(app->next_frame_ns - now_ns);
}

void application_close(Application *app) {
  save_record(app);
  audio_close(&app->audio);
  display_close(&app->display);
}
