#ifndef INPUT_H
#define INPUT_H
#include "scene_manager.h"
#include <SDL3/SDL.h>

// Repetición propia de las teclas que se mantienen pulsadas. Ignora la del
// sistema operativo para que el ritmo sea igual en cualquier equipo.
enum {
  SHIFT_DELAY_MS = 170, // DAS: espera antes de repetir el movimiento lateral
  SHIFT_REPEAT_MS = 50, // ARR: intervalo entre movimientos laterales
  DROP_DELAY_MS = 90,
  DROP_REPEAT_MS = 35
};
typedef enum { HELD_LEFT, HELD_RIGHT, HELD_DOWN, HELD_COUNT } HeldKey;
typedef struct {
  int held[HELD_COUNT];
  uint64_t next_ms[HELD_COUNT];
} KeyRepeat;

// Traduce un evento de SDL en una orden para la escena activa.
InputResult handle_event(SceneManager *manager, KeyRepeat *repeat,
                         const SDL_Event *event, SDL_Renderer *renderer,
                         uint64_t now_ms);
// Repite las órdenes de las teclas mantenidas cuyo plazo ya venció.
InputResult input_repeat(SceneManager *manager, KeyRepeat *repeat,
                         uint64_t now_ms);
#endif
