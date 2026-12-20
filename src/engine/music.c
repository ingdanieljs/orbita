#include "music.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static const int melody[BARS][6] = {
    {76, 0, 72, 74, 76, 81}, {79, 0, 76, 0, 72, 0},   {77, 0, 74, 76, 77, 81},
    {80, 0, 76, 0, 71, 74},  {72, 0, 76, 0, 81, 83},  {84, 0, 83, 81, 79, 0},
    {77, 0, 76, 74, 72, 74}, {71, 0, 0, 0, 76, 0},    {81, 0, 84, 83, 81, 76},
    {79, 0, 83, 81, 79, 74}, {77, 0, 81, 79, 77, 72}, {76, 0, 80, 83, 88, 0},
    {86, 0, 84, 81, 77, 74}, {76, 0, 72, 0, 69, 72},  {71, 0, 74, 0, 80, 83},
    {81, 0, 0, 0, 0, 0}};
static const int chords[][4] = {{45, 60, 64, 69}, {48, 60, 64, 67},
                                {50, 62, 65, 69}, {40, 59, 64, 68},
                                {43, 59, 62, 67}, {41, 60, 65, 69}};
static const int progression[] = {0, 1, 2, 3, 0, 1, 2, 3,
                                  0, 4, 5, 3, 2, 0, 3, 0};
typedef struct {
  int tick, channel, key, velocity;
} Event;
// Cada paso tiene como mucho un bajo, tres notas del acorde y una de la
// melodía, y cada nota produce dos eventos.
static Event events[STEPS * 5 * 2];
static int event_count;
static void note(int step, int duration, int channel, int key, int velocity) {
  if (event_count + 2 > (int)(sizeof events / sizeof events[0]))
    return;
  events[event_count++] = (Event){step * 24, channel, key, velocity};
  events[event_count++] = (Event){(step + duration) * 24 - 2, channel, key, 0};
}
static int compare(const void *a, const void *b) {
  return ((const Event *)a)->tick - ((const Event *)b)->tick;
}
void music_compose(void) {
  event_count = 0;
  for (int step = 0; step < STEPS; step++) {
    int bar = step / 6, beat_step = step % 6;
    const int *chord = chords[progression[bar]];
    if (!beat_step)
      note(step, 5, 1, chord[0], 65);
    if (beat_step == 2 || beat_step == 4)
      for (int chord_note = 1; chord_note <= 3; chord_note++)
        note(step, 2, chord_note + 1, chord[chord_note],
             beat_step == 2 ? 44 : 33);
    if (melody[bar][beat_step]) {
      int duration = 1;
      while (beat_step + duration < 6 && !melody[bar][beat_step + duration])
        duration++;
      note(step, duration, 0, melody[bar][beat_step], 84);
    }
  }
  qsort(events, event_count, sizeof(Event), compare);
}
// Los tiempos delta de MIDI usan 7 bits por byte, del más significativo al
// menos significativo, y marcan con el bit alto los bytes que continúan.
static void write_delta(FILE *midi_file, unsigned delta) {
  unsigned char bytes[5];
  int count = 0;
  do {
    bytes[count++] = delta & 127;
    delta >>= 7;
  } while (delta);
  while (count--)
    fputc(bytes[count] | (count ? 128 : 0), midi_file);
}
int music_export_midi(void) {
  FILE *midi_file = fopen("luna.mid", "wb");
  if (!midi_file)
    return 1;
  const unsigned char header[] = {'M', 'T', 'h', 'd', 0,   0,   0,   6,   0,  0,
                                  0,   1,   0,   48,  'M', 'T', 'r', 'k', 0,  0,
                                  0,   0,   0,   255, 81,  3,   7,   161, 32, 0,
                                  255, 88,  4,   3,   2,   24,  8};
  fwrite(header, 1, sizeof header, midi_file);
  for (int channel = 0; channel < 5; channel++) {
    write_delta(midi_file, 0);
    fputc(192 + channel, midi_file);
    fputc(channel == 0 ? 10 : channel == 1 ? 42 : 0, midi_file);
  }
  int previous_tick = 0;
  for (int event_index = 0; event_index < event_count; event_index++) {
    Event event = events[event_index];
    write_delta(midi_file, event.tick - previous_tick);
    previous_tick = event.tick;
    fputc(144 + event.channel, midi_file);
    fputc(event.key, midi_file);
    fputc(event.velocity, midi_file);
  }
  write_delta(midi_file, STEPS * 24 - previous_tick);
  fwrite("\xff\x2f\0", 1, 3, midi_file);
  long track_length = ftell(midi_file) - 22;
  fseek(midi_file, 18, SEEK_SET);
  for (int byte_index = 3; byte_index >= 0; byte_index--)
    fputc((track_length >> (8 * byte_index)) & 255, midi_file);
  int write_error = ferror(midi_file);
  return fclose(midi_file) != 0 || write_error;
}
void render_audio(Music *music, float *output, int sample_count, int bpm) {
  for (int sample_index = 0; sample_index < sample_count; sample_index++) {
    while (music->next_event < event_count &&
           events[music->next_event].tick * TICK_UNITS <= music->clock_units) {
      Event event = events[music->next_event++];
      Voice *voice = &music->voices[event.channel];
      if (event.velocity)
        *voice = (Voice){
            0, 6.2831853 * 440 * exp2((event.key - 69) / 12.) / SAMPLE_RATE,
            event.velocity * .0018, event.channel == 1 ? .99996 : .99991};
      else
        voice->decay = .996;
    }
    double sample = 0;
    for (int channel = 0; channel < 5; channel++) {
      Voice *voice = &music->voices[channel];
      sample +=
          voice->amplitude * (sin(voice->phase) + .23 * sin(voice->phase * 2) +
                              .12 * sin(voice->phase * 3));
      voice->phase += voice->phase_increment;
      voice->amplitude *= voice->decay;
    }
    output[sample_index] = sample;
    // 48 ticks por negra. Solo avanza el reloj musical, sin alterar el tono.
    music->clock_units += bpm;
    if (music->clock_units >= STEPS * 24 * TICK_UNITS) {
      music->clock_units -= STEPS * 24 * TICK_UNITS;
      music->next_event = 0;
    }
  }
}
