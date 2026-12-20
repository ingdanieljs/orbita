#include "audio.h"
#include <stdio.h>

// Mantiene en cola unos 46 ms de audio: suficiente para no cortarse si un
// fotograma se retrasa y poco para que los efectos suenen sin demora.
enum { QUEUED_SAMPLES = 2048, CHUNK_SAMPLES = 512 };

void audio_open(AudioPlayer *player) {
  *player = (AudioPlayer){0};
  SDL_AudioSpec audio_spec = {
      .format = SDL_AUDIO_F32, .channels = 1, .freq = SAMPLE_RATE};
  if (SDL_InitSubSystem(SDL_INIT_AUDIO))
    player->stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec, NULL, NULL);
  if (!player->stream) {
    fprintf(stderr, "Sin audio: %s\n", SDL_GetError());
    return;
  }
  SDL_ResumeAudioStreamDevice(player->stream);
}

void audio_play(AudioPlayer *player, Sound sound) {
  if (player->stream && !player->muted)
    effects_play(&player->effects, sound);
}

void audio_update(AudioPlayer *player, int music_enabled, int bpm) {
  if (!player->stream)
    return;
  int paused = SDL_AudioStreamDevicePaused(player->stream);
  if (player->muted != paused) {
    if (player->muted) {
      SDL_PauseAudioStreamDevice(player->stream);
      SDL_ClearAudioStream(player->stream);
      player->effects = (Effects){0};
    } else {
      SDL_ResumeAudioStreamDevice(player->stream);
    }
  }
  if (player->muted)
    return;
  while (SDL_GetAudioStreamQueued(player->stream) <
         (int)(QUEUED_SAMPLES * sizeof(float))) {
    float samples[CHUNK_SAMPLES] = {0};
    // La música solo avanza durante la partida; los efectos suenan siempre.
    if (music_enabled)
      render_audio(&player->music, samples, CHUNK_SAMPLES, bpm);
    effects_render(&player->effects, samples, CHUNK_SAMPLES);
    for (int index = 0; index < CHUNK_SAMPLES; index++)
      samples[index] = SDL_clamp(samples[index], -1.f, 1.f);
    if (!SDL_PutAudioStreamData(player->stream, samples, sizeof samples))
      break;
  }
}

void audio_close(AudioPlayer *player) {
  if (player->stream)
    SDL_DestroyAudioStream(player->stream);
}
