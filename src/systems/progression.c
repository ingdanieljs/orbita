#include "progression.h"
#include <stddef.h>

enum { ROW_GOAL_INCREMENT = 5, MAX_ROWS_PER_LEVEL = 20 };

LevelProgress level_progress(int total_rows_cleared) {
  int remaining_rows = total_rows_cleared;
  int level = 1;
  int goal = ROW_GOAL_INCREMENT;
  while (goal < MAX_ROWS_PER_LEVEL && remaining_rows >= goal) {
    remaining_rows -= goal;
    level++;
    goal += ROW_GOAL_INCREMENT;
    if (goal > MAX_ROWS_PER_LEVEL)
      goal = MAX_ROWS_PER_LEVEL;
  }
  return (LevelProgress){.level = level + remaining_rows / goal,
                         .rows_cleared = remaining_rows % goal,
                         .rows_required = goal};
}

GamePace level_pace(int total_rows_cleared) {
  static const GamePace levels[] = {
      {730, 120}, {590, 130}, {475, 140}, {385, 150}, {310, 160},
      {250, 170}, {200, 180}, {160, 190}, {130, 200}, {105, 210}};
  size_t index = level_progress(total_rows_cleared).level - 1;
  size_t max_pace_index = sizeof levels / sizeof levels[0] - 1;
  return levels[index < max_pace_index ? index : max_pace_index];
}
