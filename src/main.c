#include "application.h"
#include "test_integration.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv) {
  music_compose();
  if (argc > 1 && !strcmp(argv[1], "--midi"))
    return music_export_midi();
  int test_mode = argc > 1 && !strcmp(argv[1], "--test");
  srand(test_mode ? 1 : (unsigned)time(NULL));
  Application app;
  if (!application_open(&app))
    return 1;
  if (test_mode) {
    test_integration(&app);
  } else {
    while (app.running) {
      application_process_events(&app);
      if (!app.running)
        break;
      application_update(&app);
      application_render(&app);
      SDL_Delay(16);
    }
  }
  application_close(&app);
  return 0;
}
