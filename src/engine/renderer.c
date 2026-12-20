#include "renderer.h"
#include <math.h>

enum { MAX_SCALE = 4 };

static void release_canvas(Display *display) {
  if (display->canvas)
    cairo_destroy(display->canvas);
  if (display->surface)
    cairo_surface_destroy(display->surface);
  if (display->texture)
    SDL_DestroyTexture(display->texture);
  display->canvas = NULL;
  display->surface = NULL;
  display->texture = NULL;
}

static int create_canvas(Display *display, double scale) {
  int pixel_width = (int)ceil(display->width * scale);
  int pixel_height = (int)ceil(display->height * scale);
  display->texture =
      SDL_CreateTexture(display->renderer, SDL_PIXELFORMAT_ARGB8888,
                        SDL_TEXTUREACCESS_STREAMING, pixel_width, pixel_height);
  if (!display->texture)
    return 0;
  display->surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                                                pixel_width, pixel_height);
  display->canvas = cairo_create(display->surface);
  cairo_status_t status = cairo_status(display->canvas);
  if (status != CAIRO_STATUS_SUCCESS) {
    SDL_SetError("%s", cairo_status_to_string(status));
    return 0;
  }
  cairo_scale(display->canvas, scale, scale);
  display->scale = scale;
  return 1;
}

static double output_scale(const Display *display) {
  int output_width, output_height;
  if (!SDL_GetCurrentRenderOutputSize(display->renderer, &output_width,
                                      &output_height))
    return 1;
  double scale = fmin((double)output_width / display->width,
                      (double)output_height / display->height);
  return fmax(.25, fmin(MAX_SCALE, scale));
}

int display_open(Display *display, const char *title, int width, int height) {
  *display = (Display){.width = width, .height = height};
  if (!SDL_Init(SDL_INIT_VIDEO) ||
      !SDL_CreateWindowAndRenderer(title, width, height,
                                   SDL_WINDOW_RESIZABLE |
                                       SDL_WINDOW_HIGH_PIXEL_DENSITY,
                                   &display->window, &display->renderer))
    return 0;
  if (!SDL_SetRenderLogicalPresentation(display->renderer, width, height,
                                        SDL_LOGICAL_PRESENTATION_LETTERBOX))
    return 0;
  return create_canvas(display, output_scale(display));
}

int display_resize(Display *display) {
  double scale = output_scale(display);
  if (fabs(scale - display->scale) < 1e-3)
    return 0;
  release_canvas(display);
  if (!create_canvas(display, scale)) {
    // Si falla el tamaño nuevo, vuelve a la resolución lógica.
    release_canvas(display);
    if (!create_canvas(display, 1))
      SDL_Log("No se pudo recrear el lienzo: %s", SDL_GetError());
  }
  return 1;
}

void display_present(Display *display) {
  cairo_surface_flush(display->surface);
  SDL_UpdateTexture(display->texture, NULL,
                    cairo_image_surface_get_data(display->surface),
                    cairo_image_surface_get_stride(display->surface));
  SDL_RenderClear(display->renderer);
  SDL_RenderTexture(display->renderer, display->texture, NULL, NULL);
  SDL_RenderPresent(display->renderer);
}

void display_close(Display *display) {
  release_canvas(display);
  if (display->renderer)
    SDL_DestroyRenderer(display->renderer);
  if (display->window)
    SDL_DestroyWindow(display->window);
  SDL_Quit();
}
