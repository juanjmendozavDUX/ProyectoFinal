# ProyectoFinal
# Donkey Kong: La Guerra Colombo-Peruana (La Defensa de Leticia - 1932)

Videojuego retro arcade de plataformas y acción desarrollado en **C++17** y **Qt 6** como proyecto final de **Informática II** (Ingeniería en Telecomunicaciones — Universidad de Antioquia).

## Descripción del proyecto

Ambientado de forma ficticia en la defensa de Leticia y el río Amazonas durante el conflicto de 1932, el jugador controla a **Donky** a través de dos niveles con mecánicas físicas, enemigos con máquinas de estados y objetos interactivos, sin utilizar motores de videojuegos comerciales.

- **Nivel 1 — Defensa del Río Amazonas (`GameWidget` / `Nivel`):** Desplazamiento sobre embarcaciones con oleaje sinusoidal, balanceo en lianas pendulares, recolección de bananas curativas aéreas y combate contra soldados enemigos, aviones bombarderos y pirañas.
- **Nivel 2 — Arena de la Selva (`Nivel2Widget`):** Combate en arena cerrada contra el **Jefe Jaguar** (con ataques de embestida, lanzamiento de cáscaras trampa, salto felino, robo de vida y estado de aturdimiento por barriles) e ítems polimórficos (`Banana`, `Azucar`, `Chile`, `Cascara`, `Barril`).

## Controles

| Acción | Teclas |
| :--- | :--- |
| Moverse izquierda / derecha | `A` / `D` o `Flecha Izquierda` / `Flecha Derecha` |
| Saltar / Soltarse de liana | `Espacio` o `Flecha Arriba` |
| Golpear / Lanzar barril | `F` o `X` |
| Saltar cinemática | `Esc`, `Enter` o `Espacio` |
| Salir / Volver al menú | `Esc` |

## Tecnologías y arquitectura

- **Lenguaje y framework:** C++17, Qt 6 (`Qt Widgets`, `QGraphicsView`, `Qt Multimedia`, `Qt MultimediaWidgets`).
- **Separación de capas:**
  - **Capa Lógica (C++ puro):** `Nivel`, `Donky`, `Barco`, `Avion`, `Soldado`, `Pirana`, `Liana`, `Bomba` y jerarquía polimórfica `Entidad` $\rightarrow$ `ObjetoJuego` (`Banana`, `Azucar`, `Chile`, `Cascara`, `Barril`).
  - **Capa Gráfica (Qt):** `MainWindow`, `GameWidget`, `Nivel2Widget` y `DonyGrafico`.
- **Gestión de memoria:** Arreglos de tamaño fijo con reutilización de entidades (*Object Pooling*) en el Nivel 1, y `std::vector` junto con `std::unique_ptr` (RAII) en el Nivel 2.