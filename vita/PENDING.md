# Pendiente — SwitchWaker en PS Vita

Lista viva de lo que está en curso, lo que falta y lo que se ha visto fallar. Se actualiza con
cada versión. El detalle de lo ya hecho está en `README.md` (una sección por versión).

Objetivos: buenos fps al 100 % de resolución, 16:9, sonido, jugable de principio a fin.

## Hoja de ruta (acordada tras la 02.64)

Comparado con el port de Monster Hunter Tri (36–43 fps lógicos en Vita), estamos a 2–3 veces
en rendimiento: allí se sustituyó la emulación del GX por dibujo nativo; aquí el juego aún
codifica comandos de GameCube que el worker decodifica (40–65 ms por fotograma en el mar).

1. **Perfilar el hilo del juego en el mar y la Fortaleza** (~50 ms/fotograma: qué actores y qué
   parte del painter). Con CPU PROFILE (ya existía) — 02.65: pendiente del log.
2. **Medir el audio emulado (DSP HLE de Dolphin + hilos de JAudio).** 02.65 añade
   `vita-threads-cpu-0.1ms` (dsp, os<prioridad>). Si pesa: audio nativo como en MH3.
3. **(Más adelante, el gran paso)** Dibujar los modelos J3D sin pasar por la emulación del GX
   (como "GX replacement" de MH3): actores, partículas, HUD, agua. Muchas versiones.
4. **GPU del bosque de Isla Initia (`A_mori`) y mar junto a la Fortaleza (`A_umikz`):** espera
   de GPU 20–55 ms. Medir con GPU PROFILE AUTO (ya existía) y atacar los pases caros.
5. **(Más adelante)** Simulación a paso variable (MH3 "variable step"): lógica desacoplada de
   los 30 Hz. Arreglaría de raíz desfases como el del barril.

## En curso

- **Fotos de la Cámara Luminográfica.** 02.64 quita el cuelgue, pero la foto sale gris y el
  juego no reconoce lo fotografiado. Falta leer de la GPU la copia del EFB (la de la foto y la
  de `pc_efb_peek`) y escribirla en memoria con el formato de GX. Necesario para las misiones
  de fotos (Lenzo, figuras de la galería).

## Hecho y medido

- **02.63 fusión por colores:** funciona (~95 % de los cortes por color se fusionan, sin fallos
  de shaders), pero la ganancia de fps es pequeña: el worker gasta el tiempo decodificando la
  FIFO, no creando dibujos. Las matrices (`xlu_bg` del mar) darían poco por el mismo motivo.

## Rendimiento (por orden de impacto según el log de la 02.62)

| Zona | fps | Límite |
|---|---|---|
| Título (`sea_T`) | 29 | — |
| Barco pirata por dentro (`Asoko`) | 22–29 | CPU (worker) |
| Casa de Link / Orca (`LinkRM`, `Ojhous`) | 18–24 | GPU (begin_frame 15–22 ms) |
| Cueva del Dragón (`M_NewD2`, `M_Dra09`) | 14–29 | CPU (worker); salas con GPU 20–30 ms |
| Mar abierto (`sea`) | 13–17 | CPU: hilo del juego ~50 ms y worker ~55–65 ms por fotograma |
| Fortaleza Prohibida (`MajyuE`) | 10–17 | CPU como el mar; a ratos GPU (37 ms de espera) |
| Bosque de Isla Initia (`A_mori`) | 10–15 | GPU (begin_frame 20–50 ms) |
| Mar junto a la fortaleza (`A_umikz`) | 12–13 | CPU y GPU |

- **Mar: hilo del juego.** ~50 ms de CPU por fotograma, de los que el painter (preparar los
  dibujos) es ~25–32 ms y la lógica de actores otros ~20–30. Sin estudiar todavía: perfilar qué
  actores cuestan (olas/superficie del mar, islas LOD, gaviotas…).
- **Mar: worker GX.** `opa_p` 12 ms, `opa` 14 ms, `xlu_bg` 8 ms, `2d` 10 ms. En `xlu_bg` hay
  ~136 dibujos/fotograma que solo cambian de matriz (L433): candidato a una tabla de matrices
  como la de colores.
- **GPU en `A_mori` y casas.** Ver qué pases cuestan (niebla, copias EFB, sombras, alfa).
- **2D/HUD.** ~200 dibujos, cada uno cambia textura+matriz+color; descartado fusionarlos.
- Peleas (varios Bobokins): CPU del worker (02.56).

## Cinemáticas y sincronía

- 02.62: las cinemáticas de demo (JStudio) avanzan en tiempo real. Confirmado: secuestro de
  Abril casi perfecto.
- **Lanzamiento en barril a la Fortaleza Prohibida sigue desincronizado.** Esa escena (en
  `A_umikz`, sin archivo `DemoXX.arc`) parece un evento con guion de actores, no una demo
  JStudio: sus esperas cuentan fotogramas de juego. Opciones: avanzar la lógica varias veces
  por fotograma (saltar dibujado) mientras corre un evento, o pasar los temporizadores del
  gestor de eventos a tiempo real. Por investigar.
- Revisar otras escenas con música sincronizada (llegadas a islas, Tingle, etc.) según se vean.

## Fallos vistos por revisar

- (ninguno abierto ahora mismo; los objetos invisibles por shaders se arreglaron en la 02.61)

## Por comprobar a lo largo del juego

- Que todos los shaders grandes compilan (compilador con bloque propio desde la 02.61).
- Memoria libre (`vita-heap free_kb`) en zonas grandes: Fortaleza, Dragon Roost, Forest Haven.
- Jugabilidad completa: mazmorras, minijuegos, guardado/carga.
