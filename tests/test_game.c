#include "game.h"
#include <assert.h>

static void test_catalog(void) {
  for (int kind = BAR; kind <= PAIR; kind++) {
    Board board = {0};
    Block block = block_create(kind);
    block.y = block_landing(block, board);
    LockResult result = block.on_lock(&block, board);
    assert(result.points == 0);
    for (int cell_index = 0; cell_index < block.cell_count; cell_index++)
      assert(board[block.y + block.cells[cell_index].y]
                  [block.x + block.cells[cell_index].x] == kind);
  }
  for (int turn = 1; turn <= 16; turn++) {
    Block block = block_for_turn(turn);
    assert((block.kind == MOON) == (turn % 8 == 0));
  }
}

static void test_strategy(void) {
  Game game;
  game_restart(&game, 0);
  game.active_block = block_create(BAR);
  game.active_block.on_lock = block_create(MOON).on_lock;
  int x = game.active_block.x;
  game.board[BOARD_ROWS - 1][x] = game.board[BOARD_ROWS - 2][x] = PAIR;
  game.board[BOARD_ROWS - 1][x + 1] = CORNER;
  game_action(&game, HARD_DROP, 0);
  assert(game.score == 2 * (BOARD_ROWS - 3) + 30);
  assert(!game.board[BOARD_ROWS - 1][x] && !game.board[BOARD_ROWS - 2][x]);
  assert(!game.board[BOARD_ROWS - 3][x] &&
         game.board[BOARD_ROWS - 1][x + 1] == CORNER);
}

static void test_gravity(void) {
  Game game;
  game_restart(&game, 0);
  game.active_block = block_create(PAIR);
  game.active_block.y = BOARD_ROWS - 2;
  int changed = game_update(&game, 729);
  assert(!changed);
  assert(game.active_block.y == BOARD_ROWS - 2);
  changed = game_update(&game, 730);
  assert(changed);
  assert(game.active_block.y == BOARD_ROWS - 1);
  game_update(&game, 1460);
  assert(game.turn == 2 && game.board[BOARD_ROWS - 1][3] == PAIR);
}

static void test_level_up(void) {
  Game game;
  game_restart(&game, 0);
  game.total_rows_cleared = 4;
  game.active_block = block_create(BAR);
  game.active_block.x = 0;
  for (int column = 3; column < BOARD_COLUMNS; column++)
    game.board[BOARD_ROWS - 1][column] = PAIR;
  game_action(&game, HARD_DROP, 0);
  assert(game_pace(&game).bpm == 120);
  int now_ms = FLASH_MS + FADE_MS + FALL_MS;
  game_update(&game, now_ms);
  assert(game_level(&game) == 2 && game_pace(&game).bpm == 130);
  game_update(&game, now_ms + 589);
  assert(game.active_block.y == 0);
  game_update(&game, now_ms + 590);
  assert(game.active_block.y == 1);

  GamePace previous_pace = game_pace(&game);
  for (int level = 3; level <= 10; level++) {
    game.total_rows_cleared += game_progress(&game).rows_required;
    GamePace pace = game_pace(&game);
    assert(pace.gravity_ms < previous_pace.gravity_ms &&
           pace.bpm > previous_pace.bpm);
    previous_pace = pace;
  }
  game.total_rows_cleared += game_progress(&game).rows_required;
  assert(game_pace(&game).gravity_ms == 105 && game_pace(&game).bpm == 210);
  game_restart(&game, now_ms + 600);
  assert(game_pace(&game).gravity_ms == 730 && game_pace(&game).bpm == 120);
}

static void test_level_progress(void) {
  Game game = {0};
  const int goals[] = {5, 10, 15, 20, 20};
  for (int level = 1; level <= 5; level++) {
    for (int rows_cleared = 0; rows_cleared < goals[level - 1];
         rows_cleared++) {
      LevelProgress progress = game_progress(&game);
      assert(progress.level == level);
      assert(progress.rows_cleared == rows_cleared);
      assert(progress.rows_required == goals[level - 1]);
      game.total_rows_cleared++;
    }
  }

  game_restart(&game, 0);
  game.total_rows_cleared = 14;
  game.active_block = block_create(SQUARE);
  game.active_block.x = 0;
  for (int column = 2; column < BOARD_COLUMNS; column++)
    game.board[BOARD_ROWS - 1][column] = game.board[BOARD_ROWS - 2][column] =
        BAR;
  game_action(&game, HARD_DROP, 0);
  game_update(&game, FLASH_MS + FADE_MS + FALL_MS);
  LevelProgress progress = game_progress(&game);
  assert(progress.level == 3 && progress.rows_cleared == 1);
  assert(game_pace(&game).bpm == 140);
}

static void test_landing(void) {
  Board board = {0};
  for (int column = 0; column < BOARD_COLUMNS; column++)
    board[BOARD_ROWS - 1 - (column * 5) % 9][column] = BAR;
  for (int kind = BAR; kind <= MOON; kind++) {
    Block block = block_create(kind);
    for (int rotation = 0; rotation < 4; rotation++) {
      block_rotate(&block, board);
      for (int column = 0; column < BOARD_COLUMNS; column++) {
        Block falling = block;
        falling.x = column;
        if (!block_fits(&falling, board))
          continue;
        int landing_row = block_landing(falling, board);
        while (block_move(&falling, board, 0, 1)) {
        }
        assert(landing_row == falling.y);
      }
    }
  }
}

static void test_clear_above_obstacle(void) {
  Game game;
  game_restart(&game, 0);
  game.active_block = block_create(BAR);
  game.active_block.x = 0;
  int target_row = BOARD_ROWS - 3;
  game.board[target_row + 1][0] = SQUARE;
  game.board[target_row - 1][4] = TEE;
  for (int column = 3; column < BOARD_COLUMNS; column++)
    game.board[target_row][column] = PAIR;
  game_action(&game, HARD_DROP, 0);
  int changed = game_update(&game, FLASH_MS);
  assert(changed && game.row_clear.row_count == 1);
  game_action(&game, PAUSE, FLASH_MS);
  changed = game_update(&game, FLASH_MS + 100);
  assert(!changed);
  game_action(&game, PAUSE, FLASH_MS + 100);
  changed = game_update(&game, FLASH_MS + 100 + FADE_MS + FALL_MS);
  assert(changed && game.total_rows_cleared == 1);
  assert(game.board[target_row][4] == TEE);
  assert(game.board[target_row + 1][0] == SQUARE);
}

int main(void) {
  test_landing();
  test_clear_above_obstacle();
  test_level_progress();
  test_level_up();
  test_catalog();
  test_strategy();
  test_gravity();
}
