#include "input.h"

InputResult handle_event(SceneManager *manager, SDL_Event *event,
                         SDL_Renderer *renderer) {
  InputEvent input = {0};
  switch (event->type) {
  case SDL_EVENT_QUIT:
    return INPUT_QUIT;
  case SDL_EVENT_RENDER_DEVICE_RESET:
  case SDL_EVENT_RENDER_TARGETS_RESET:
    return INPUT_REDRAW;
  case SDL_EVENT_WINDOW_FOCUS_LOST:
    input.command = FOCUS_LOST;
    break;
  case SDL_EVENT_KEY_DOWN: {
    SDL_Keycode key = event->key.key;
    if (event->key.repeat && key != SDLK_DOWN && key != SDLK_LEFT &&
        key != SDLK_RIGHT)
      return INPUT_IGNORED;
    switch (key) {
    case SDLK_ESCAPE:
      return INPUT_QUIT;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
      input.command = KEY_ENTER;
      break;
    case SDLK_SPACE:
      input.command = KEY_SPACE;
      break;
    case SDLK_UP:
      input.command = KEY_UP;
      break;
    case SDLK_DOWN:
      input.command = KEY_DOWN;
      break;
    case SDLK_LEFT:
      input.command = KEY_LEFT;
      break;
    case SDLK_RIGHT:
      input.command = KEY_RIGHT;
      break;
    case SDLK_R:
      input.command = KEY_RESTART;
      break;
    case SDLK_M:
      input.command = KEY_MUTE;
      break;
    case SDLK_P:
      input.command = KEY_PAUSE;
      break;
    default:
      return INPUT_IGNORED;
    }
    break;
  }
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
    if (event->button.button != SDL_BUTTON_LEFT ||
        !SDL_ConvertEventToRenderCoordinates(renderer, event))
      return INPUT_IGNORED;
    input = (InputEvent){CLICK, event->button.x, event->button.y};
    break;
  default:
    return INPUT_IGNORED;
  }
  return scene_input(manager, input, SDL_GetTicks());
}
