#ifndef PROGRESSION_H
#define PROGRESSION_H
typedef struct {
  unsigned gravity_ms, bpm;
} GamePace;

typedef struct {
  int level, rows_cleared, rows_required;
} LevelProgress;

LevelProgress level_progress(int total_rows_cleared);
GamePace level_pace(int total_rows_cleared);

#endif
