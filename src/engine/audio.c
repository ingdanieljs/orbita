#include "audio.h"
#include <stdio.h>

void audio_open(AudioPlayer *player) {
  *player = (AudioPlayer){0};
  SDL_AudioSpec audio_spec = {
      .format = SDL_AUDIO_F32, .channels = 1, .freq = SAMPLE_RATE};
  if (SDL_InitSubSystem(SDL_INIT_AUDIO))
    player->stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec, NULL, NULL);
  if (!player->stream)
    fprintf(stderr, "Sin audio: %s\n", SDL_GetError());
}

void audio_update(AudioPlayer *player, int enabled, int bpm) {
  if (!player->stream)
    return;
  int should_play_music = enabled && !player->muted;
  if (should_play_music != player->playing) {
    if (should_play_music)
      SDL_ResumeAudioStreamDevice(player->stream);
    else
      SDL_PauseAudioStreamDevice(player->stream);
    player->playing = should_play_music;
  }
  if (player->playing && SDL_GetAudioStreamQueued(player->stream) < 12000) {
    float samples[2048];
    render_audio(&player->music, samples, SDL_arraysize(samples), bpm);
    SDL_PutAudioStreamData(player->stream, samples, sizeof samples);
  }
}

void audio_close(AudioPlayer *player) {
  if (player->stream)
    SDL_DestroyAudioStream(player->stream);
}
