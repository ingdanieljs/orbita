#include "game.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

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
  BlockBag bag = {0};
  for (int turn = 1; turn <= 16; turn++) {
    Block block = block_for_turn(turn, &bag);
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
  // Apoyada, la pieza espera LOCK_DELAY_MS antes de fijarse.
  game_update(&game, 731);
  game_update(&game, 731 + LOCK_DELAY_MS - 1);
  assert(game.turn == 1);
  game_update(&game, 731 + LOCK_DELAY_MS);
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
      block_rotate(&block, board, CLOCKWISE);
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

static void test_bag(void) {
  BlockBag bag = {0};
  int turn = 1;
  for (int round = 0; round < 20; round++) {
    int seen[MOON + 1] = {0};
    for (int drawn = 0; drawn < NORMAL_KIND_COUNT; turn++) {
      Block block = block_for_turn(turn, &bag);
      if (block.kind == MOON)
        continue;
      seen[block.kind]++;
      drawn++;
    }
    for (int kind = BAR; kind <= PAIR; kind++)
      assert(seen[kind] == 1);
  }
}

// Compara las celdas que ocupa cada pieza en el tablero, sin importar el orden.
static int same_cells(const Block *a, const Block *b) {
  Board first = {0}, second = {0};
  for (int cell_index = 0; cell_index < a->cell_count; cell_index++)
    first[a->y + a->cells[cell_index].y][a->x + a->cells[cell_index].x] = 1;
  for (int cell_index = 0; cell_index < b->cell_count; cell_index++)
    second[b->y + b->cells[cell_index].y][b->x + b->cells[cell_index].x] = 1;
  return !memcmp(first, second, sizeof first);
}

static void test_rotation(void) {
  Board board = {0};
  for (int kind = BAR; kind <= MOON; kind++) {
    Block original = block_create(kind);
    original.y = 8;
    Block block = original;
    for (int turn = 0; turn < 4; turn++)
      assert(block_rotate(&block, board, CLOCKWISE));
    assert(same_cells(&block, &original));
    assert(block_rotate(&block, board, CLOCKWISE));
    assert(block_rotate(&block, board, COUNTERCLOCKWISE));
    assert(same_cells(&block, &original));
  }
  // La barra gira alrededor de su celda central.
  Block bar = block_create(BAR);
  bar.y = 8;
  block_rotate(&bar, board, CLOCKWISE);
  for (int cell_index = 0; cell_index < bar.cell_count; cell_index++)
    assert(bar.x + bar.cells[cell_index].x == 4);
  // En la fila superior también puede girar.
  bar = block_create(BAR);
  assert(block_rotate(&bar, board, COUNTERCLOCKWISE) && bar.y == 0);
}

static void test_lock_delay(void) {
  Game game;
  game_restart(&game, 0);
  game.active_block = block_create(PAIR);
  game.active_block.y = BOARD_ROWS - 1;
  game_update(&game, 1000);
  // Cada movimiento sobre el suelo reinicia el plazo...
  for (int move = 0; move < MAX_LOCK_RESETS; move++) {
    uint64_t now = 1000 + (move + 1) * (LOCK_DELAY_MS - 10);
    game_update(&game, now);
    assert(game.turn == 1);
    game_action(&game, move % 2 ? MOVE_LEFT : MOVE_RIGHT, now);
  }
  // ...hasta agotar los reinicios.
  uint64_t now = 1000 + (MAX_LOCK_RESETS + 1) * (LOCK_DELAY_MS - 10);
  game_update(&game, now);
  game_action(&game, MOVE_RIGHT, now);
  game_update(&game, now + 20);
  assert(game.turn == 2);

  // Bajar con la flecha hasta el suelo no fija la pieza al instante.
  game_restart(&game, 0);
  game.active_block = block_create(PAIR);
  game.active_block.y = BOARD_ROWS - 2;
  game_action(&game, SOFT_DROP, 100);
  game_update(&game, 100);
  game_update(&game, 100 + LOCK_DELAY_MS - 1);
  assert(game.turn == 1);
  game_update(&game, 100 + LOCK_DELAY_MS);
  assert(game.turn == 2);

  // La pausa no consume el plazo.
  game_restart(&game, 0);
  game.active_block = block_create(PAIR);
  game.active_block.y = BOARD_ROWS - 1;
  game_update(&game, 0);
  game_update(&game, LOCK_DELAY_MS - 100);
  game_action(&game, PAUSE, LOCK_DELAY_MS - 100);
  game_action(&game, PAUSE, 10000);
  game_update(&game, 10050);
  assert(game.turn == 1);
  game_update(&game, 10100);
  assert(game.turn == 2);
}

static void test_events(void) {
  Game game;
  game_restart(&game, 0);
  game.total_rows_cleared = 4;
  game.active_block = block_create(BAR);
  game.active_block.x = 0;
  for (int column = 3; column < BOARD_COLUMNS; column++)
    game.board[BOARD_ROWS - 1][column] = PAIR;
  game_action(&game, HARD_DROP, 0);
  assert(game.events == (GAME_EVENT_LOCK | GAME_EVENT_CLEAR));
  game.events = 0;
  game_update(&game, FLASH_MS + FADE_MS + FALL_MS);
  assert(game.events == GAME_EVENT_LEVEL_UP);
  game.events = 0;
  game.active_block = block_create(MOON);
  game_action(&game, HARD_DROP, 1000);
  assert(game.events == GAME_EVENT_MOON);
  game.events = 0;
  game.active_block = block_create(PAIR);
  game.next_block = block_create(BAR);
  game.board[0][game.next_block.x] = SQUARE;
  game_action(&game, HARD_DROP, 1000);
  assert(game.events == (GAME_EVENT_LOCK | GAME_EVENT_GAME_OVER) &&
         game.screen == GAME_OVER_SCREEN);
}

// Al terminar, la pieza activa es la que no cupo y la vista previa no avanza.
static void test_game_over_shows_blocked_piece(void) {
  Game game;
  game_restart(&game, 0);
  game.board[1][3] = BAR;
  game.active_block = block_create(PAIR);
  game.next_block = block_create(CORNER);
  int turn = game.turn;
  game_action(&game, HARD_DROP, 0);
  assert(game.screen == GAME_OVER_SCREEN && game.turn == turn + 1);
  assert(game.active_block.kind == CORNER && game.next_block.kind == CORNER);
  assert(!block_fits(&game.active_block, game.board));
}

int main(void) {
  test_landing();
  test_clear_above_obstacle();
  test_level_progress();
  test_level_up();
  test_catalog();
  test_strategy();
  test_gravity();
  test_bag();
  test_rotation();
  test_lock_delay();
  test_events();
  test_game_over_shows_blocked_piece();
}
