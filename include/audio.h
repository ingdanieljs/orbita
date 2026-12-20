#ifndef AUDIO_H
#define AUDIO_H
#include "musica.h"
#include <SDL3/SDL.h>

typedef struct {
  SDL_AudioStream *stream;
  Music music;
  int playing;
  int muted;
} AudioPlayer;

void audio_open(AudioPlayer *player);
void audio_update(AudioPlayer *player, int enabled, int bpm);
void audio_close(AudioPlayer *player);

#endif
