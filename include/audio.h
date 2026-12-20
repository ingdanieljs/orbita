#ifndef AUDIO_H
#define AUDIO_H
#include "effects.h"
#include "music.h"
#include <SDL3/SDL.h>

typedef struct {
  SDL_AudioStream *stream;
  Music music;
  Effects effects;
  int muted;
} AudioPlayer;

void audio_open(AudioPlayer *player);
// Silenciar apaga la música y los efectos.
void audio_play(AudioPlayer *player, Sound sound);
void audio_update(AudioPlayer *player, int music_enabled, int bpm);
void audio_close(AudioPlayer *player);

#endif
