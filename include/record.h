#ifndef RECORD_H
#define RECORD_H
// Guarda la mejor puntuación en la carpeta de datos del usuario, por ejemplo
// ~/.local/share/garu/Orbita/record.txt en Linux.
int record_load(void);
int record_save(int score);
#endif
