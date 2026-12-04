# Pendiente — SwitchWaker en PS Vita

Lista viva de lo que está en curso, lo que falta y lo que se ha visto fallar. Se actualiza con
cada versión. El detalle de lo ya hecho está en `README.md` (una sección por versión).

Objetivos: buenos fps al 100 % de resolución, 16:9, sonido, jugable de principio a fin.

## Hoja de ruta (acordada tras la 02.64)

Comparado con el port de Monster Hunter Tri (36–43 fps lógicos en Vita), estamos a 2–3 veces
en rendimiento: allí se sustituyó la emulación del GX por dibujo nativo; aquí el juego aún
codifica comandos de GameCube que el worker decodifica (40–65 ms por fotograma en el mar).

1. ~~Perfilar el hilo del juego~~ (02.65, medido): en el mar el límite es el **worker GX**
   (~48 ms CPU/fotograma); el hilo del juego gasta ~34 ms y espera ~15 ms al worker. Por actor:
   jugador 1,5+1,5 ms, LOD de islas (`LODBG`, 50 llamadas) ~1+1,4 ms, `BG` 1,3 ms, escena 1,2 ms.
   Dentro del worker, resolver texturas de los dibujos sin fusionar cuesta ~6–9 ms: candidato.
2. ~~Medir el audio emulado~~ (02.65, medido): DSP ~6 ms + hilo de JAudio (prioridad 2)
   12–30 ms por fotograma, en los núcleos auxiliares (comparten el 2 con el hilo de render;
   el 3 llega al 100 % mientras compila shaders). Audio nativo: pendiente de decidir; ganancia
   indirecta.
3. **(Más adelante, el gran paso)** Dibujar los modelos J3D sin pasar por la emulación del GX
   (como "GX replacement" de MH3): actores, partículas, HUD, agua. Muchas versiones. Es lo que
   ataca el worker, el límite principal.
4. **GPU del bosque de Isla Initia** (02.65, medido con GPU PROFILE AUTO): quitar los dibujos
   con transparencia ahorra ~38 ms, los "pequeños" ~38, los actores ~33 y los de alpha test ~24
   (de ~87 ms con la medición activa). Es el follaje y la hierba. Próximo: probar GRASS más bajo
   y estudiar el alpha test (discard) del follaje.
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
- **Cinemática de la torre de la Fortaleza (encuentras a Abril y el pájaro gigante se te lleva)
  desincronizada** (02.65). Sí es una demo JStudio (`Demo07.arc`) y va a ~13 fps: la cámara va
  en tiempo real, pero las animaciones de los actores que avanzan por su cuenta van por
  fotograma de juego. La solución de fondo es el paso variable (punto 5).
- **Lanzamiento en barril a la Fortaleza Prohibida sigue desincronizado.** Esa escena (en
  `A_umikz`, sin archivo `DemoXX.arc`) parece un evento con guion de actores, no una demo
  JStudio: sus esperas cuentan fotogramas de juego. Opciones: avanzar la lógica varias veces
  por fotograma (saltar dibujado) mientras corre un evento, o pasar los temporizadores del
  gestor de eventos a tiempo real. Por investigar.
- Revisar otras escenas con música sincronizada (llegadas a islas, Tingle, etc.) según se vean.

## Fallos vistos por revisar

- **Espuma blanca del mar "rayada" con negro** (02.65, detalle visual). Por revisar más adelante.
- **02.63→02.66:** caída a ~2 fps navegando por la fusión por colores; corregido en la 02.66,
  confirmar en el siguiente log que no vuelve (`vita-gxm-wait-ms staging=` debe estar cerca de 0).

## Por comprobar a lo largo del juego

- Que todos los shaders grandes compilan (compilador con bloque propio desde la 02.61).
- Memoria libre (`vita-heap free_kb`) en zonas grandes: Fortaleza, Dragon Roost, Forest Haven.
- Jugabilidad completa: mazmorras, minijuegos, guardado/carga.
