#ifndef APPLICATION_H
#define APPLICATION_H
#include "audio.h"
#include "renderer.h"
#include "scene_manager.h"

typedef struct {
  Display display;
  AudioPlayer audio;
  SceneManager scenes;
  Subscription observers[2];
  int running, needs_redraw, music_enabled, bpm;
} Application;

int application_open(Application *app);
void application_process_events(Application *app);
void application_update(Application *app);
void application_render(Application *app);
void application_close(Application *app);
#endif
