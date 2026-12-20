#include "record.h"
#include <SDL3/SDL.h>

static char *record_path(void) {
  char *folder = SDL_GetPrefPath("garu", "Orbita");
  if (!folder)
    return NULL;
  char *path = NULL;
  SDL_asprintf(&path, "%srecord.txt", folder);
  SDL_free(folder);
  return path;
}

int record_load(void) {
  char *path = record_path();
  if (!path)
    return 0;
  char *text = SDL_LoadFile(path, NULL);
  SDL_free(path);
  if (!text)
    return 0;
  long score = SDL_strtol(text, NULL, 10);
  SDL_free(text);
  return score > 0 && score <= SDL_MAX_SINT32 ? (int)score : 0;
}

int record_save(int score) {
  char *path = record_path();
  if (!path)
    return 0;
  char text[16];
  int length = SDL_snprintf(text, sizeof text, "%d\n", score);
  int saved = SDL_SaveFile(path, text, (size_t)length);
  if (!saved)
    SDL_Log("No se pudo guardar el récord: %s", SDL_GetError());
  SDL_free(path);
  return saved;
}
