#ifndef EFFECTS_H
#define EFFECTS_H

typedef enum {
  SOUND_LOCK,
  SOUND_CLEAR,
  SOUND_MOON,
  SOUND_LEVEL_UP,
  SOUND_GAME_OVER,
  SOUND_COUNT
} Sound;

typedef struct Tone Tone;
typedef struct {
  const Tone *tones;
  int tone_count, tone_index, samples_left;
  double volume, phase, phase_increment, amplitude, decay;
} EffectVoice;
typedef struct {
  EffectVoice voices[3];
  int next_voice;
} Effects;

void effects_play(Effects *effects, Sound sound);
// Suma los efectos activos a output, que ya contiene la música o silencio.
void effects_render(Effects *effects, float *output, int sample_count);
#endif
