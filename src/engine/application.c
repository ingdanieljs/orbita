#include "application.h"
#include "input.h"
#include "render.h"
#include <stdio.h>

static void update_music(void *recipient, EventType event, int value) {
  Application *app = recipient;
  if (event == MUSIC_ENABLED)
    app->music_enabled = value;
  if (event == LEVEL_CHANGED)
    app->bpm = game_pace(&app->scenes.game).bpm;
}

static void refresh_panel(void *recipient, EventType event, int value) {
  (void)value;
  Application *app = recipient;
  if (event == SCORE_CHANGED || event == LEVEL_CHANGED)
    app->needs_redraw = 1;
}

int application_open(Application *app) {
  *app = (Application){.running = 1, .needs_redraw = 1};
  if (!display_open(&app->display, "Órbita", WINDOW_WIDTH, WINDOW_HEIGHT)) {
    fprintf(stderr, "%s\n", SDL_GetError());
    display_close(&app->display);
    return 0;
  }
  audio_open(&app->audio);
  app->observers[0] = (Subscription){update_music, app};
  app->observers[1] = (Subscription){refresh_panel, app};
  app->scenes = (SceneManager){.game.screen = START_SCREEN,
                               .observers = app->observers,
                               .observer_count = SDL_arraysize(app->observers)};
  app->bpm = game_pace(&app->scenes.game).bpm;
  return 1;
}

void application_process_events(Application *app) {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    InputResult result =
        handle_event(&app->scenes, &event, app->display.renderer);
    if (result == INPUT_QUIT) {
      app->running = 0;
      break;
    }
    if (result == INPUT_TOGGLE_MUSIC)
      app->audio.muted = !app->audio.muted;
    if (result != INPUT_IGNORED)
      app->needs_redraw = 1;
  }
}

void application_update(Application *app) {
  app->needs_redraw |= scene_update(&app->scenes, SDL_GetTicks());
  audio_update(&app->audio, app->music_enabled, app->bpm);
}

void application_render(Application *app) {
  if (app->needs_redraw)
    scene_render(&app->scenes, app->display.canvas, app->audio.stream != NULL,
                 app->audio.muted);
  display_present(&app->display, app->needs_redraw);
  app->needs_redraw = 0;
}

void application_close(Application *app) {
  audio_close(&app->audio);
  display_close(&app->display);
}
