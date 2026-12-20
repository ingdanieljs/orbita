<div align="center">

# 🌙 Órbita

**Un juego de bloques que caen bajo un cielo nocturno: encaja piezas celestes, completa filas y deja que la Luna barra columnas enteras.**

[![C11](https://img.shields.io/badge/C-11-A8B9CC?style=flat-square&logo=c&logoColor=white)](https://en.cppreference.com/w/c/11)
[![SDL3](https://img.shields.io/badge/SDL-3-1D4F91?style=flat-square)](https://www.libsdl.org/)
[![Cairo](https://img.shields.io/badge/Cairo-gráficos_2D-F0A30A?style=flat-square)](https://www.cairographics.org/)
[![Plataforma: Linux](https://img.shields.io/badge/Plataforma-Linux-FCC624?style=flat-square&logo=linux&logoColor=black)](#-instalación)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=flat-square)](./LICENSE)

<img src="./docs/portada.png" alt="Portada de Órbita" width="820" />

</div>

---

## 🎮 Sobre el juego

Órbita es un juego de piezas que caen, hecho desde cero en C. Todo lo que ves y oyes se genera con código: las piezas, el paisaje con su luna, la música de vals y los efectos de sonido. No usa imágenes ni archivos de audio.

Las piezas van de 2 a 5 bloques y cada una tiene su color y su emblema celeste: planetas con anillos, estrellas, soles… Cada 8 turnos aparece **la Luna**, un bloque especial que borra la columna entera donde cae.

<div align="center">
  <img src="./docs/demo.gif" alt="Partida de demostración de Órbita" width="440" />
  <br />
  <sub>Partida de demostración jugada por una IA sencilla, generada con <code>make screenshots</code>.</sub>
</div>

---

## ✨ Características

- 🧩 **7 piezas propias** de 2 a 5 bloques, más la **Luna**, que limpia una columna cada 8 turnos.
- 🎲 **Bolsa de 7**: todas las piezas salen una vez antes de repetirse, sin rachas injustas.
- 👻 **Pieza fantasma** que muestra dónde va a caer.
- 🔄 **Giro en los dos sentidos** alrededor del centro de la pieza.
- ⏱️ **Margen al apoyarse**: una pieza que toca fondo tarda medio segundo en fijarse, así puedes deslizarla o girarla a última hora.
- 📈 **Niveles** que aceleran la caída y la música a medida que completas filas.
- 🎵 **Vals en la menor compuesto en código**, sintetizado en tiempo real. También puedes exportarlo a MIDI.
- 🔊 **Efectos de sonido** al fijar piezas, completar filas, usar la Luna, subir de nivel y perder.
- 🏆 **Récord guardado** entre partidas.
- 🖥️ **Ventana redimensionable** y nítida en pantallas de alta densidad.

---

## 🕹️ Controles

| Tecla           | Acción                           |
| --------------- | -------------------------------- |
| `←` `→`         | Mover la pieza                   |
| `↑` o `X`       | Girar en sentido horario         |
| `Z`             | Girar en sentido antihorario     |
| `↓`             | Bajar más rápido                 |
| `Espacio`       | Soltar la pieza de golpe         |
| `P`             | Pausar o continuar               |
| `M`             | Activar o silenciar el sonido    |
| `R`             | Reiniciar la partida             |
| `Esc`           | Salir                            |

Si la ventana pierde el foco, el juego se pausa solo.

---

## 🏅 Puntuación

| Jugada                     | Puntos                         |
| -------------------------- | ------------------------------ |
| Completar filas            | 100 × filas² × nivel           |
| Bajar con `↓`              | 1 por fila                     |
| Soltar con `Espacio`       | 2 por fila recorrida           |
| Borrar con la Luna         | 15 por cada bloque eliminado   |

Para subir de nivel hay que completar 5 filas, luego 10, 15 y a partir de ahí 20 por nivel. La gravedad y el tempo de la música aumentan hasta el nivel 10.

---

## 🚀 Instalación

Necesitas un compilador de C, `make`, `pkg-config`, **SDL3**, **Cairo** y la fuente **DejaVu Sans Mono**.

```bash
# Arch Linux / CachyOS / Manjaro
sudo pacman -S base-devel pkgconf sdl3 cairo ttf-dejavu

# Fedora
sudo dnf install gcc make pkgconf SDL3-devel cairo-devel dejavu-sans-mono-fonts

# Debian / Ubuntu (Ubuntu 25.04 o posterior, que ya trae SDL3)
sudo apt install build-essential pkg-config libsdl3-dev libcairo2-dev fonts-dejavu-core
```

Después clona, compila y juega:

```bash
git clone https://github.com/ingdanieljs/orbita.git
cd orbita
make
./orbita
```

`make` también genera `luna.mid`, la música del juego en formato MIDI.

---

## 🛠️ Para desarrolladores

| Comando             | Descripción                                                              |
| ------------------- | ------------------------------------------------------------------------ |
| `make`              | Compila el juego y exporta la música a `luna.mid`.                       |
| `make test`         | Ejecuta las pruebas del núcleo y las de integración.                     |
| `make debug`        | Compila en `build/debug` con AddressSanitizer y UBSan.                   |
| `make test-debug`   | Ejecuta las pruebas con los sanitizers.                                  |
| `make compdb`       | Genera `compile_commands.json` para clangd (necesita [Bear](https://github.com/rizsotto/Bear)). |
| `make screenshots`  | Regenera la portada y el GIF de `docs/` (necesita `ffmpeg`).             |
| `make clean`        | Elimina los archivos generados.                                          |

El proyecto trae configuración para VS Code (`.vscode/`): tareas de Make y depuración con F5 mediante la extensión CodeLLDB.

### 📁 Estructura del proyecto

```
orbita/
├── src/
│   ├── main.c        # Punto de entrada y bucle principal
│   ├── engine/       # Ventana, teclado, escenas, música, efectos y récord (SDL3)
│   ├── scenes/       # Menú, partida, pausa y fin del juego
│   ├── entities/     # Tablero y piezas
│   ├── factories/    # Catálogo de piezas y bolsa de 7
│   ├── strategies/   # Qué hace cada pieza al fijarse (normal o Luna)
│   ├── systems/      # Reglas: turnos, gravedad, puntos y niveles
│   └── graphics/     # Dibujo del tablero, paisaje y panel (Cairo)
├── include/          # Interfaces públicas
├── tests/            # Pruebas del núcleo y de integración
├── tools/            # Generador de la portada y el GIF del README
└── docs/             # Imágenes del README
```

Las reglas del juego (`entities`, `factories`, `strategies` y `systems`) no dependen de SDL ni de Cairo, así que se prueban sin abrir ninguna ventana.

---

## 🤝 Contribuir

¿Tienes una idea para una pieza nueva, un efecto o un modo de juego? ¡Las contribuciones son bienvenidas!

1. Haz fork del proyecto.
2. Crea tu rama (`git checkout -b feature/nueva-pieza`).
3. Asegúrate de que `make test` pase.
4. Haz commit de tus cambios (`git commit -m "feat: agrega la pieza cometa"`).
5. Haz push a tu rama (`git push origin feature/nueva-pieza`).
6. Abre un Pull Request.

---

## 📝 Licencia

Distribuido bajo la licencia **MIT**. Consulta el archivo [LICENSE](./LICENSE) para más información.

---

<div align="center">

Hecho con ❤️ y mucho café por [**@ingdanieljs**](https://github.com/ingdanieljs)

⭐ Si te gustó el proyecto, no olvides dejar una estrella en GitHub.

</div>
