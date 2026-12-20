# Órbita

Compila con C11, Make, pkg-config, SDL3 y Cairo.

```sh
make && ./orbita
```

Pulsa Enter, Espacio o **Jugar** para empezar. Usa las flechas para mover, girar y bajar la pieza. Espacio la suelta. P pausa o continúa, M alterna la música, R reinicia y Esc sale.

## Organización

- `src/main.c` inicia la aplicación y ejecuta el ciclo de entrada, actualización y dibujo.
- `src/engine/` gestiona la ventana, los eventos de SDL, las escenas, el audio y la presentación de la textura.
- `src/scenes/` define los controles y el dibujo del menú, la partida, la pausa y el fin del juego.
- `src/entities/` contiene las operaciones de bloques y tablero. `src/factories/` crea las piezas y les asigna las funciones de aterrizaje de `src/strategies/`.
- `src/systems/` coordina turnos, gravedad, puntuación y progresión.
- `src/graphics/` dibuja las piezas, el paisaje, las animaciones y el panel con Cairo.
- `include/` contiene las interfaces públicas. Las pruebas viven en `tests/`.

## Cómo extender el juego

**Escenas.** La pantalla activa se guarda en `Game.screen`. Para añadir una, amplía `GameScreen`, define su `Scene` en `src/scenes/` y regístrala en la tabla de `scene_manager.c`. Cada escena recibe entradas y dibuja su contenido. Las funciones de entrada, salida y actualización son opcionales. Solo la partida activa ejecuta la gravedad.

**Eventos.** Usa `scene_input` y `scene_update` desde la aplicación. El gestor compara el estado antes y después de cada acción para notificar cambios de puntuación y nivel. Entrar y salir de la partida activa o suspende la música. Las suscripciones se configuran en `application_open`.

**Piezas.** Para añadir una pieza, registra su tipo, geometría y estrategia en el catálogo, revisa la selección por turno y añade su aspecto en `theme.c`. Una estrategia devuelve los puntos y el rango de filas que podrían haberse completado.

## Pruebas

- `make test_game && ./test_game` prueba el núcleo sin SDL ni Cairo.
- `make test` ejecuta también las pruebas de integración con dispositivos virtuales y genera `prueba.png`.
- `make clean` elimina los archivos generados.
