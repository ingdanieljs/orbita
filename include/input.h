#ifndef INPUT_H
#define INPUT_H
#include "scene_manager.h"
#include <SDL3/SDL.h>
InputResult handle_event(SceneManager *manager, SDL_Event *event,
                         SDL_Renderer *renderer);
#endif
