# Órbita

Compila con C11, Make, pkg-config, SDL3 y Cairo. El texto usa la fuente
DejaVu Sans Mono (`ttf-dejavu` en Arch); sin ella, fontconfig elige otra
monoespaciada.

```sh
make && ./orbita
```

Pulsa Enter, Espacio o **Jugar** para empezar. Las flechas mueven y bajan la pieza; ↑ o X la giran en sentido horario y Z en sentido antihorario. Espacio la suelta. P pausa o continúa, M silencia el sonido, R reinicia y Esc sale.

Mantener ← → o ↓ repite el movimiento con un ritmo propio del juego. Una pieza apoyada tarda medio segundo en fijarse, y moverla o girarla reinicia ese plazo hasta 15 veces. Las piezas normales salen de una bolsa de siete: todas aparecen una vez antes de repetirse. La mejor puntuación se guarda en la carpeta de datos del usuario (`~/.local/share/garu/Orbita/` en Linux).

## Organización

- `src/main.c` inicia la aplicación y ejecuta el ciclo de entrada, actualización y dibujo a unos 60 fotogramas por segundo.
- `src/engine/` gestiona la ventana, los eventos de SDL y la repetición de teclas, las escenas, la música, los efectos de sonido y el récord.
- `src/scenes/` define los controles y el dibujo del menú, la partida, la pausa y el fin del juego.
- `src/entities/` contiene las operaciones de bloques y tablero. `src/factories/` crea las piezas y les asigna las funciones de aterrizaje de `src/strategies/`.
- `src/systems/` coordina turnos, gravedad, lock delay, puntuación y progresión.
- `src/graphics/` dibuja las piezas, el paisaje, las animaciones y el panel con Cairo.
- `include/` contiene las interfaces públicas. Las pruebas viven en `tests/`.

El núcleo (`entities`, `factories`, `strategies`, `systems`) no depende de SDL ni de Cairo.

## Cómo extender el juego

**Escenas.** La pantalla activa se guarda en `Game.screen`. Para añadir una, amplía `GameScreen`, define su `Scene` en `src/scenes/` y regístrala en la tabla de `scene_manager.c`. Cada escena recibe entradas y dibuja su contenido; solo la partida tiene `update`, que ejecuta la gravedad.

**Sucesos.** El juego anota en `Game.events` lo que el motor debe atender (pieza fijada, filas completas, luna, subida de nivel, fin de la partida). Después de cada orden o actualización, `application_sync` lee esos sucesos, toca los efectos, actualiza la música y el récord, y los borra.

**Piezas.** Para añadir una pieza, registra su tipo, geometría y estrategia en el catálogo de `block_factory.c` y añade su aspecto en `theme.c`. Si es una pieza normal, entra sola en la bolsa (`NORMAL_KIND_COUNT`). Una estrategia devuelve los puntos y el rango de filas que podrían haberse completado.

**Panel.** Las posiciones del tablero y del panel están como constantes al principio de `src/graphics/render.c`.

## Pruebas y depuración

- `make test` compila y ejecuta `test_game` (núcleo, sin SDL ni Cairo) y `test_integration` (con dispositivos virtuales de SDL); esta última genera `prueba.png`. Las pruebas guardan su récord en `build/test-data`, nunca en el real.
- `make debug` compila el juego y las pruebas en `build/debug` con `-g -O0` y AddressSanitizer + UndefinedBehaviorSanitizer. `make test-debug` ejecuta las pruebas así.
- `make compdb` genera `compile_commands.json` con [Bear](https://github.com/rizsotto/Bear) para que clangd entienda el proyecto.
- `make clean` elimina los archivos generados.

En VS Code, `.vscode/launch.json` trae configuraciones de CodeLLDB para depurar el juego y las pruebas con F5, y `.vscode/tasks.json` las tareas de Make.
