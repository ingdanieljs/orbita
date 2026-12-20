#include "input.h"

static const Command held_commands[HELD_COUNT] = {
    [HELD_LEFT] = KEY_LEFT, [HELD_RIGHT] = KEY_RIGHT, [HELD_DOWN] = KEY_DOWN};

static void hold(KeyRepeat *repeat, HeldKey key, uint64_t now_ms) {
  // Las direcciones opuestas se anulan: manda la última que se pulsó.
  if (key == HELD_LEFT)
    repeat->held[HELD_RIGHT] = 0;
  if (key == HELD_RIGHT)
    repeat->held[HELD_LEFT] = 0;
  repeat->held[key] = 1;
  repeat->next_ms[key] =
      now_ms + (key == HELD_DOWN ? DROP_DELAY_MS : SHIFT_DELAY_MS);
}

static int held_key(SDL_Keycode key, HeldKey *held) {
  switch (key) {
  case SDLK_LEFT:
    *held = HELD_LEFT;
    return 1;
  case SDLK_RIGHT:
    *held = HELD_RIGHT;
    return 1;
  case SDLK_DOWN:
    *held = HELD_DOWN;
    return 1;
  default:
    return 0;
  }
}

static int key_command(SDL_Keycode key, Command *command) {
  switch (key) {
  case SDLK_RETURN:
  case SDLK_KP_ENTER:
    *command = KEY_ENTER;
    return 1;
  case SDLK_SPACE:
    *command = KEY_SPACE;
    return 1;
  case SDLK_UP:
  case SDLK_X:
    *command = KEY_UP;
    return 1;
  case SDLK_Z:
    *command = KEY_ROTATE_LEFT;
    return 1;
  case SDLK_DOWN:
    *command = KEY_DOWN;
    return 1;
  case SDLK_LEFT:
    *command = KEY_LEFT;
    return 1;
  case SDLK_RIGHT:
    *command = KEY_RIGHT;
    return 1;
  case SDLK_R:
    *command = KEY_RESTART;
    return 1;
  case SDLK_M:
    *command = KEY_MUTE;
    return 1;
  case SDLK_P:
    *command = KEY_PAUSE;
    return 1;
  default:
    return 0;
  }
}

InputResult handle_event(SceneManager *manager, KeyRepeat *repeat,
                         const SDL_Event *event, SDL_Renderer *renderer,
                         uint64_t now_ms) {
  InputEvent input = {0};
  switch (event->type) {
  case SDL_EVENT_QUIT:
    return INPUT_QUIT;
  case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
  case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
    return INPUT_RESIZE;
  case SDL_EVENT_WINDOW_EXPOSED:
  case SDL_EVENT_RENDER_DEVICE_RESET:
  case SDL_EVENT_RENDER_TARGETS_RESET:
    return INPUT_REDRAW;
  case SDL_EVENT_WINDOW_FOCUS_LOST:
    *repeat = (KeyRepeat){0};
    input.command = FOCUS_LOST;
    break;
  case SDL_EVENT_KEY_UP: {
    HeldKey held;
    if (held_key(event->key.key, &held))
      repeat->held[held] = 0;
    return INPUT_IGNORED;
  }
  case SDL_EVENT_KEY_DOWN: {
    if (event->key.repeat)
      return INPUT_IGNORED;
    if (event->key.key == SDLK_ESCAPE)
      return INPUT_QUIT;
    if (!key_command(event->key.key, &input.command))
      return INPUT_IGNORED;
    HeldKey held;
    if (held_key(event->key.key, &held))
      hold(repeat, held, now_ms);
    break;
  }
  case SDL_EVENT_MOUSE_BUTTON_DOWN: {
    SDL_Event converted = *event;
    if (event->button.button != SDL_BUTTON_LEFT ||
        !SDL_ConvertEventToRenderCoordinates(renderer, &converted))
      return INPUT_IGNORED;
    input = (InputEvent){CLICK, converted.button.x, converted.button.y};
    break;
  }
  default:
    return INPUT_IGNORED;
  }
  return scene_input(manager, input, now_ms);
}

InputResult input_repeat(SceneManager *manager, KeyRepeat *repeat,
                         uint64_t now_ms) {
  InputResult result = INPUT_IGNORED;
  for (int key = 0; key < HELD_COUNT; key++) {
    if (!repeat->held[key] || now_ms < repeat->next_ms[key])
      continue;
    uint64_t interval = key == HELD_DOWN ? DROP_REPEAT_MS : SHIFT_REPEAT_MS;
    // Tras un parón largo, repite una sola vez en lugar de recuperar todas.
    if (now_ms - repeat->next_ms[key] > 4 * interval)
      repeat->next_ms[key] = now_ms;
    while (repeat->held[key] && now_ms >= repeat->next_ms[key]) {
      repeat->next_ms[key] += interval;
      InputEvent input = {.command = held_commands[key]};
      if (scene_input(manager, input, now_ms) != INPUT_IGNORED)
        result = INPUT_REDRAW;
    }
  }
  return result;
}
