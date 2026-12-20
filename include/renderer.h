#ifndef RENDERER_H
#define RENDERER_H
#include <SDL3/SDL.h>
#include <cairo.h>

typedef struct {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Texture *texture;
  cairo_surface_t *surface;
  cairo_t *canvas;
} Display;

int display_open(Display *display, const char *title, int width, int height);
void display_present(Display *display, int redraw);
void display_close(Display *display);
#endif
