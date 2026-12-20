#include "renderer.h"

int display_open(Display *display, const char *title, int width, int height) {
  if (!SDL_Init(SDL_INIT_VIDEO) ||
      !SDL_CreateWindowAndRenderer(title, width, height, SDL_WINDOW_RESIZABLE,
                                   &display->window, &display->renderer))
    return 0;
  if (!SDL_SetRenderLogicalPresentation(display->renderer, width, height,
                                        SDL_LOGICAL_PRESENTATION_LETTERBOX))
    return 0;
  display->texture =
      SDL_CreateTexture(display->renderer, SDL_PIXELFORMAT_ARGB8888,
                        SDL_TEXTUREACCESS_STREAMING, width, height);
  if (!display->texture)
    return 0;
  display->surface =
      cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
  display->canvas = cairo_create(display->surface);
  cairo_status_t status = cairo_status(display->canvas);
  if (status != CAIRO_STATUS_SUCCESS) {
    SDL_SetError("%s", cairo_status_to_string(status));
    return 0;
  }
  return 1;
}

void display_present(Display *display, int redraw) {
  if (redraw) {
    cairo_surface_flush(display->surface);
    SDL_UpdateTexture(display->texture, NULL,
                      cairo_image_surface_get_data(display->surface),
                      cairo_image_surface_get_stride(display->surface));
  }
  SDL_RenderClear(display->renderer);
  SDL_RenderTexture(display->renderer, display->texture, NULL, NULL);
  SDL_RenderPresent(display->renderer);
}

void display_close(Display *display) {
  if (display->canvas)
    cairo_destroy(display->canvas);
  if (display->surface)
    cairo_surface_destroy(display->surface);
  if (display->texture)
    SDL_DestroyTexture(display->texture);
  if (display->renderer)
    SDL_DestroyRenderer(display->renderer);
  if (display->window)
    SDL_DestroyWindow(display->window);
  SDL_Quit();
}
