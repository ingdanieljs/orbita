#ifndef GRAVITY_H
#define GRAVITY_H
#include "game.h"
typedef enum { GRAVITY_WAITING, GRAVITY_MOVED, GRAVITY_LANDED } GravityResult;
GravityResult gravity_step(Game *game, uint64_t now_ms);
#endif
