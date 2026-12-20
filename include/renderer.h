#ifndef RENDERER_H
#define RENDERER_H
#include <SDL3/SDL.h>
#include <cairo.h>

// Cairo dibuja en unidades lógicas de width × height. La superficie mide lo
// mismo que el área visible de la ventana en píxeles, así que la imagen se
// mantiene nítida al agrandar la ventana o en pantallas de alta densidad.
typedef struct {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Texture *texture;
  cairo_surface_t *surface;
  cairo_t *canvas;
  int width, height;
  double scale;
} Display;

int display_open(Display *display, const char *title, int width, int height);
// Devuelve 1 si la superficie cambió de tamaño y hay que dibujarla de nuevo.
int display_resize(Display *display);
void display_present(Display *display);
void display_close(Display *display);
#endif
