#ifndef MUSICA_H
#define MUSICA_H
// Vals en la menor. Un paso equivale a una corchea.
enum {
  SAMPLE_RATE = 44100,
  TICK_UNITS = SAMPLE_RATE * 60 / 48,
  BARS = 16,
  STEPS = BARS * 6
};
typedef struct {
  double phase, phase_increment, amplitude, decay;
} Voice;
typedef struct {
  Voice voices[5];
  int clock_units, next_event;
} Music;

void music_compose(void);
int music_export_midi(void);
void render_audio(Music *music, float *output, int sample_count, int bpm);

#endif
