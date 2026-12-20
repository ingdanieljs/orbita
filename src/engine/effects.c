#include "effects.h"
#include "music.h"
#include <math.h>
#include <stddef.h>

// Cada efecto es una secuencia corta de notas MIDI con caída exponencial.
struct Tone {
  int key, duration_ms;
};
static const Tone lock_tones[] = {{43, 70}};
static const Tone clear_tones[] = {{72, 55}, {76, 55}, {79, 55}, {84, 150}};
static const Tone moon_tones[] = {{88, 60}, {91, 60}, {96, 180}};
static const Tone level_up_tones[] = {{69, 90}, {73, 90}, {76, 90}, {81, 240}};
static const Tone game_over_tones[] = {
    {64, 180}, {60, 180}, {57, 180}, {52, 450}};

static const struct {
  const Tone *tones;
  int tone_count;
  double volume;
} sounds[SOUND_COUNT] = {
    [SOUND_LOCK] = {lock_tones, 1, .22},
    [SOUND_CLEAR] = {clear_tones, 4, .14},
    [SOUND_MOON] = {moon_tones, 3, .12},
    [SOUND_LEVEL_UP] = {level_up_tones, 4, .14},
    [SOUND_GAME_OVER] = {game_over_tones, 4, .16},
};

static void start_tone(EffectVoice *voice) {
  const Tone *tone = &voice->tones[voice->tone_index];
  voice->samples_left = tone->duration_ms * SAMPLE_RATE / 1000;
  voice->phase_increment =
      6.2831853 * 440 * exp2((tone->key - 69) / 12.) / SAMPLE_RATE;
  voice->amplitude = voice->volume;
  // Al terminar la nota la amplitud ha caído al 2 %.
  voice->decay = pow(.02, 1. / voice->samples_left);
}

void effects_play(Effects *effects, Sound sound) {
  if (sound < 0 || sound >= SOUND_COUNT)
    return;
  EffectVoice *voice = &effects->voices[effects->next_voice];
  effects->next_voice = (effects->next_voice + 1) %
                        (int)(sizeof effects->voices / sizeof *effects->voices);
  *voice = (EffectVoice){.tones = sounds[sound].tones,
                         .tone_count = sounds[sound].tone_count,
                         .volume = sounds[sound].volume};
  start_tone(voice);
}

void effects_render(Effects *effects, float *output, int sample_count) {
  for (size_t index = 0;
       index < sizeof effects->voices / sizeof *effects->voices; index++) {
    EffectVoice *voice = &effects->voices[index];
    for (int sample_index = 0; sample_index < sample_count && voice->tones;
         sample_index++) {
      if (voice->samples_left == 0) {
        if (++voice->tone_index == voice->tone_count) {
          voice->tones = NULL;
          break;
        }
        start_tone(voice);
      }
      output[sample_index] +=
          (float)(voice->amplitude *
                  (sin(voice->phase) + .3 * sin(2 * voice->phase)));
      voice->phase = fmod(voice->phase + voice->phase_increment, 6.2831853);
      voice->amplitude *= voice->decay;
      voice->samples_left--;
    }
  }
}
