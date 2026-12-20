#ifndef APPLICATION_H
#define APPLICATION_H
#include "audio.h"
#include "input.h"
#include "renderer.h"
#include "scene_manager.h"

typedef struct {
  Display display;
  AudioPlayer audio;
  SceneManager scenes;
  KeyRepeat repeat;
  uint64_t next_frame_ns;
  int running, needs_redraw, music_enabled, bpm;
  int best_score, record_unsaved;
} Application;

int application_open(Application *app);
void application_process_events(Application *app);
// Ajusta el motor al estado de la partida: música, tempo, récord y efectos.
// Se llama después de cada orden o actualización del juego.
void application_sync(Application *app);
void application_update(Application *app);
void application_render(Application *app);
// Espera hasta el siguiente fotograma, a unos 60 por segundo.
void application_wait(Application *app);
void application_close(Application *app);
#endif
