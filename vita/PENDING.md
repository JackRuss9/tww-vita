# Pendiente — SwitchWaker en PS Vita

Lista viva de lo que está en curso, lo que falta y lo que se ha visto fallar. Se actualiza con
cada versión. El detalle de lo ya hecho está en `README.md` (una sección por versión).

Objetivos: buenos fps al 100 % de resolución, 16:9, sonido, jugable de principio a fin.

## En curso

- **Fusionar dibujos que solo cambian de color (TEV/konst).** Censo 02.57/02.62: el filtro de
  calor (~160 dibujos/fotograma), partículas (100–400) y el cielo (30–110) solo cambian los
  registros de color TEV; en el mar, `xlu_bg` cambia solo el konst color (~130/fotograma) en la
  Fortaleza Prohibida. Plan: tabla de colores por tramo de vértices en el uniform, el shader
  elige el tramo por `gl_VertexID`. Opción de menú y contador en el log.

## Rendimiento (por orden de impacto según el log de la 02.62)

| Zona | fps | Límite |
|---|---|---|
| Título (`sea_T`) | 29 | — |
| Barco pirata por dentro (`Asoko`) | 22–29 | CPU (worker) |
| Casa de Link / Orca (`LinkRM`, `Ojhous`) | 18–24 | GPU (begin_frame 15–22 ms) |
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
