#include "application.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv) {
  music_compose();
  if (argc > 1 && !strcmp(argv[1], "--midi"))
    return music_export_midi();
  srand((unsigned)time(NULL));
  Application app;
  if (!application_open(&app))
    return 1;
  while (app.running) {
    application_process_events(&app);
    if (!app.running)
      break;
    application_update(&app);
    application_render(&app);
    application_wait(&app);
  }
  application_close(&app);
  return 0;
}
