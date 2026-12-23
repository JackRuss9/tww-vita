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
3. **Dibujo nativo (el gran paso, siguiente bloque de trabajo).** Dibujar sin pasar por la
   emulación del GX, como "GX replacement" de MH3. Ataca el worker, el límite principal (~48 ms
   de CPU por fotograma en el mar). Ya hay una parte nativa (salas, parte de los modelos):
   `vita-dl-coverage` muestra ~la mitad de las formas de actores aún por GX. Por fases, midiendo
   el worker en cada una:
   - 3a. ~~Cobertura de geometría J3D~~ (cerrada en 02.71): toda la geometría de modelos va
     preparada; lo que sigue por GX son listas de registros (packets, VCD/VAT, materiales).
   - 3a'. **Materiales nativos** (MH3 "material uniform blocks" / "compiled dispatch
     materials"): resolver el estado de cada material (TEV, texturas, pipeline, uniforms) una vez
     y reutilizarlo, en vez de procesar BP/XF por dibujo. Es lo que gasta el worker. Siguiente.
     02.72: medición `vita-tex-resolve` (por qué camino se resuelve cada textura). No hace falta
     la escena del fuego para medir esto: basta mar y Fortaleza.
     02.74: ~140 resoluciones completas por fotograma en el mar (cada copia del EFB invalida la
     caché). 02.75: STATIC TEXTURE REUSE activado por defecto. Por medir.
     02.76 medido (Cueva del Dragón): >95 % de las listas repiten contenido (442 de 516 en el
     mismo fotograma). Worker: no fusionados 15–20 ms, BP ~9, XF ~6. Datos suficientes:
     Revisado el código: reaplicar listas guardadas no ahorra (02.10); lo caro es lo derivado por
     dibujo. 02.78: texturas nativas recordadas (por medir `vita-tex-resolve native_memo`).
     Siguientes: uniforms (~5 ms, reutilizar bloques sin cambios) y bind groups (~3 ms).
     El usuario prefiere no repetir la Fortaleza Prohibida: medir en la zona por la que va.
   - 3b. Partículas (JPA) con lotes nativos (MH3 "particle batching"). 02.72, primer paso:
     misma imagen con id de textura nuevo ya no rompe la fusión (MERGE SAME-TEXTURE DRAWS).
     Por medir: dibujos de partículas por fotograma y fps en el fuego. Siguiente si hace falta:
     matrices por partícula (L452) en una tabla como la de colores.
   - 3c. 2D/HUD (J2D) nativo (MH3 "HUD and text"): ~200–300 dibujos por fotograma.
   - 3d. Superficie del mar y efectos de agua.
   Sin tocar resolución ni densidad de hierba: los gráficos originales se mantienen.
4. **GPU del bosque de Isla Initia** (02.65, medido con GPU PROFILE AUTO): quitar los dibujos
   con transparencia ahorra ~38 ms, los "pequeños" ~38, los actores ~33 y los de alpha test ~24
   (de ~87 ms con la medición activa). Es el follaje y la hierba. Sin bajar GRASS ni resolución
   (decisión del usuario): estudiar el alpha test (discard) del follaje y el coste por píxel de
   sus shaders.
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

- **Navegando, bajada brusca de ~23 a ~12 fps sin cambio visible** (02.72). Es GPU (espera
  ~30–37 ms), mismos dibujos/escenas/píxeles; no es el audio. 02.73 dispara solo el diagnóstico
  de GPU en caídas bruscas: falta ese log.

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

- 02.77 arreglado: cierre al entrar en la sala de Gohma (assert por objeto de golpe nulo).
- 02.79: segundo cierre en la sala de Gohma (puntero caducado, no nulo); validación general en `dCcD_GetGObjInf`. Vigilar `vita-cc-stale-partner` en el log por si aparece en otros jefes.
- 02.80: la causa real eran bucles fuera de rango del código original que GCC compilaba mal; ahora `-fno-aggressive-loop-optimizations` en todo el juego.

- **Espuma blanca del mar "rayada" con negro** (02.65, detalle visual). Por revisar más adelante.
- **Historia de Ganondorf con fuego (Mascarón Rojo, Isla Taura): ~2,5 fps durante ~3 min.**
  GPU ~300 ms por fotograma con ~420 partículas y ~320 dibujos 2D transparentes. No era la
  fusión por colores (la 02.66 da lo mismo). 02.67 confirmó: la escena 3D principal tarda
  ~450–500 ms de GPU (no son fondo, actores ni el 2D). Sospechosas: las partículas del fuego.
  02.69 confirmó: sin partículas la GPU baja a ~37 ms. Son ~410 partículas aditivas con textura
  indirecta (distorsión). 02.70 (indirecto en float): 8–9 fps, GPU ~115 ms (~80 del fuego).
  02.71–02.72: 8–10 fps (resto de la escena ~21). El coste es por píxel (cada llama cambia de
  imagen, no se pueden juntar). 02.74: fuego a media resolución → 17–18 fps, pero cambia
  bastante el aspecto y el fuego queda delante de Ganondorf (la oclusión por un solo plano no
  funciona aquí). 02.75: opción LOW-RES FIRE desactivada por defecto. Aparcado: el usuario
  prefiere soluciones generales primero y revisar zonas concretas al final. Si se retoma:
  oclusión con una copia de profundidad a media resolución (z-texture) en el destino reducido.

## Por comprobar a lo largo del juego

- Que todos los shaders grandes compilan (compilador con bloque propio desde la 02.61).
- Memoria libre (`vita-heap free_kb`) en zonas grandes: Fortaleza, Dragon Roost, Forest Haven.
- Jugabilidad completa: mazmorras, minijuegos, guardado/carga.

## Abierto tras el log de la 02.80 (Gohma + mar)

- **Gohma, golpe del dragón a ~5 fps**: el worker espera ~141 ms por fotograma a la GPU
  (`staging`). En pantalla: ~313 partículas mezcladas por fotograma (polvo) y, por el
  desenfoque, la ruta de profundidad de campo (copia de profundidad Z16 + composición a pantalla
  completa). Falta medir cuál de las dos pesa; candidato: no hacer la copia de profundidad cuando
  solo hay desenfoque (comprobar que visualmente no cambia nada).
- **Mar, caída de ~21 a ~12 fps**: CPU con núcleos ociosos (35–44 %); el juego espera al worker
  (`pre` ~25 ms) y el worker al inicio de fotograma; el cielo pasa de 12 a 23 dibujados y de 1 a
  10 ms de pintor. Con lluvia o tormenta, ~390 partículas por fotograma. Sigue en la lista de
  "caída de la GPU en el mar".
- **3a'**: caché de texturas nativas sin aciertos (`native_memo=0`); revisar con los contadores
  de la 02.81.

## Tras el log de la 02.81 (Gohma + mar hasta Forest Haven)

- Desenfoque arreglado (sin "epilepsia"). La primera caída del suelo bajo el dragón se vio mal y
  hubo ratos de pantalla negra; la desaparición del jefe y la lava era el diagnóstico automático
  (desactivado en la 02.82). Revisar tras la optimización general.
- 3a': la caché de texturas nativas (02.78) no sirve (ninguna textura resuelta es nativa); la
  02.82 ataca la causa (hash de todas las texturas cada fotograma). Comprobar `digests=`.
- Mar abierto (`sea room=0`): 11–12 fps con 20–31 ms por fotograma esperando a la GPU. Es el
  peor caso general ahora mismo: fase 3d.
- Orden acordado con el usuario: primero optimización general (3a', 3b, 3c, 3d), después
  tramos concretos (jefe Gohma, fuego de Ganondorf, etc.).

## Tras el log de la 02.82 (mar)

- 02.82 confirmado: `digests` ~175 -> ~1 por fotograma; texturas ~4,8 -> ~3,2 ms.
- Mar abierto: ~840 dibujados de partículas por fotograma (quads de 4 vértices). Se rompen por
  color TEV (lo une la tabla de color) y por textura (animación por partícula; ~370 por
  fotograma). 02.83 sube los tramos a 32. Siguiente: unir partículas con texturas distintas
  (varias texturas por dibujado combinado, elegidas por tramo).
- Uniforms: el bloque empieza con `vtxStart`, distinto en cada dibujado; para reutilizarlos hay
  que sacar ese valor del bloque (desplazamiento del flujo de vértices en GXM).
- Bind groups (~2,8 ms): pendiente.

## Tras el log de la 02.83 (mar)

- 32 tramos dejó sin tabla a materiales de partículas con varios registros (`no_table=539`):
  02.84 usa 32 o 16 según quepa.
- `full` ~168 por fotograma: casi todo texturas estáticas cacheables (`full_copy` ~3); 02.84
  revalida la caché de identidad con el registro de escrituras.
- Bind groups (~2 ms) y uniforms (~2,7 ms): siguen pendientes.

## Hoja de ruta "al estilo MH3" (acordada el 4 dic)

Referencia: `mh3-wii/docs/optimizations` (rendering/particle-batching.md,
material-uniform-blocks.md, gx-replacement.md, fixed-shading-models.md).

1. **Partículas en un solo dibujado** (en curso): 02.85 colores empaquetados (64 por dibujado).
   Siguiente: partículas con texturas distintas (varias texturas por dibujado, elegidas por
   tramo) y vértices compactos para los billboards de JPA.
2. **Productor nativo de JPA**: reescribir `JPADrawVisitor`/`JPADraw` (tenemos el código fuente)
   para que escriban directamente quads compactos con su color, sin pasar por la emulación de
   la FIFO GX.
3. **Bloques de material** (uniforms): parte fija por material y parte animada que solo se
   escribe si cambia; requiere sacar `vtxStart` del bloque.
4. **Shaders fijos** para los materiales más frecuentes (partículas, mar, cielo): en MH3 los
   shaders generados de TEV costaban 46–175 ciclos por fragmento frente a ~10 los fijos. Es la
   vía para el mar abierto, limitado por GPU.
5. Después: tramos concretos (Gohma, fuego de Ganondorf, mar).

## Medición GPU en mar abierto (02.85)

- Total ~79 ms por fotograma; cielo ~40 ms; actores ~16 ms; el resto poco. 02.86: cielo a media
  resolución. Si el cielo se ve mal, alternativa: shaders fijos para nubes y cúpula.
- Con las partículas de lluvia/salpicaduras (~850) vuelven `no_table` altos: en esas ventanas la
  variante de tabla se enfría o no se usa (pendiente de mirar).

## Cielo en mar abierto (pendiente, 02.89)

- LOW-RES SKY daba 11–13 -> 15–17 fps en mar abierto, pero rompe capas de agua (estela, agua
  bajo barcos e islas, burbujas de tornados) y hace parpadear estrellas. Desactivado por defecto.
- Opciones: (a) reponer también el alfa de la lista translúcida del cielo (pase sin color; medir
  cuánto se come de la ganancia) y dejar las estrellas a resolución completa; (b) shaders fijos
  y baratos para cúpula y nubes a resolución completa (la vía MH3).

## Principio acordado (5 dic)

Siempre que sea posible, aligerar el trabajo de lo que se dibuja (shaders fijos, menos
dibujados, menos estado), pero nunca bajando resoluciones. LOW-RES SKY queda solo como prueba.

## Estado "al estilo MH3" (5 dic)

- Hecho: partículas con colores empaquetados (02.85; ~98 % de uniones solo-color).
- En prueba (02.91): partículas con texturas distintas en un mismo dibujado (4 ranuras de
  textura por dibujado combinado, opción MERGE PARTICLE TEXTURES). Medir `tex_swaps`,
  `tex_joined`, `slots_full` en `vita-colour-merge` y fps en tormenta/lluvia.
- A medias: registro de escrituras y caché de texturas (3a').
- Sin empezar: productor nativo de JPA; bloques de material (uniforms); shaders fijos
  (siguiente: cielo -> partículas -> mar); bind groups.

## Tras la 02.91 (pendiente del log)

- Fuentes completas del cielo en `ux0:data/tww/vita-sky-shaders.txt` -> diseñar los shaders
  fijos de cúpula, nubes y material `h4bf1c5c6` a resolución completa.
- Si `slots_full` es alto: más ranuras (8 unidades) o tablas por textura.
- Siguen: uniforms de material (`vtxStart` fuera del bloque), bind groups, productor nativo de
  JPA, coste del hilo de audio en tormenta, niebla original a ~30 fps, Gohma/Ganondorf.

## Trucos (02.92)

- Menú de trucos (D-pad izquierda + Círculo): melodías, tiempo atmosférico, hora y reloj
  parado, para probar día/noche, lluvia y tormenta. Comprobar que los eventos de la historia
  que enseñan melodías siguen funcionando si se activan antes de tiempo.

## Tras el log de la 02.91 (lluvia)

- Partículas: 840 -> 21 dibujados por fotograma, sin cambio de fps: el límite es la GPU
  (begin_frame espera 15–50 ms). Núcleos de CPU ociosos un 30–50 %.
- 02.93: FLOAT INDIRECT ALL + SHARE TEXTURE READS para cielo/mar. Medir con GPU PROFILE AUTO
  (`sky_indirect`, `sky_clouds`, `sky_other`) y comparar fps con FLOAT INDIRECT ONE STAGE.
- Siguiente según el reparto: nubes (3 capas a pantalla completa, 4 lecturas) -> shader fijo
  o menos capas; niebla por píxel en el cielo (división) -> por vértice.
- Hilo de audio en tormenta: 45–55 ms por fotograma (pendiente).

## Tras los logs de la 02.93 (tormenta)

- FLOAT INDIRECT ALL: ~9 -> ~14 fps en tormenta (GPU 111 -> 68 ms). Comprobar que no hay fallos
  visuales en mar/cielo.
- Lo que más pesa ahora: dibujados con mezcla (~39 ms), cielo (~22 ms), coste fijo/vértices
  (~22 ms). Con la 02.94, repartir el cielo entre `sky_indirect`, `sky_clouds` y `sky_other`.

## Tras el log de la 02.94 (tormenta, GPU PROFILE)

- Nubes del fondo (`vr_back_cloud`, 3 dibujados x 4 texturas): ~25 ms de ~75. Resto del cielo
  ~9 ms; indirecto ~0 (resuelto en la 02.93). Con mezcla ~45 ms; fijo/vértices ~22 ms.
- 02.95: AUTO MIPMAPS + `vita-sky-cloud-tex`. Si no baja `sky_clouds`, siguiente: shader fijo
  de las nubes (2 lecturas RGB + 2 de alfa) y/o formato de textura más ligero que RGBA8 (todas
  las texturas no paleta se suben en RGBA8, 4 bytes por píxel aunque sean I4/I8/IA8).

## Tras los logs de la 02.95 (tormenta, AUTO MIPMAPS y FAST TEXCOORDS = VERTEX)

- AUTO MIPMAPS: sin ganancia (las nubes son 256x64; no hay reducción fuerte). 02.96: apagado por
  defecto.
- FAST TEXCOORDS = VERTEX: GPU 70–80 ms, igual que antes; `sky_clouds` sigue costando ~35 ms.
  Las lecturas dependientes no son el cuello. Volver a FAST TEXCOORDS por defecto.
- **Cierre 02.95**: `GXM create render target failed: 805b0017` (error del controlador) tras
  ~100 desalojos de render targets por falta de memoria en el mar (640x528, 480x270, 128x128
  recreados cada fotograma). 02.96: reintento ante cualquier error, después con memoria propia;
  `vita-memory` cada 10 s (memoria libre del kernel y contadores de targets) para ver si hay
  una fuga que se come la memoria del controlador.
- Siguiente en GPU: shader fijo de las nubes y formatos de textura más ligeros que RGBA8.

## Tras el log de la 02.96 (tormenta, ~15 min)

- Causa del cierre de la 02.95: el bloque del compilador de shaders dejaba ~5 MB de memoria de
  usuario y los render targets del controlador no cabían. 02.97: margen de 12 MB.
- Nubes: 25–60 ms de GPU para 3 dibujados pequeños. 02.97: GPU PROFILE AUTO = CLOUDS para
  aislar mezcla / profundidad / píxeles / número de dibujados. Según el resultado: shader fijo,
  dibujar las nubes de otra forma o corregir el estado que las encarece.

## Razor (02.98) y ronda de mediciones por zonas

- RAZOR METRICS: si funciona en retail, medir con contadores de hardware en: mar abierto con
  tormenta, mar con sol, exterior de Isla Initia, bosque de Isla Initia (hierba), una casa
  (interior), mazmorra normal, sala con lava (Cueva del Dragón), Fortaleza, Windfall de noche.
  ~1 min quieto en cada sitio (4 ventanas = los 4 grupos de contadores).
- PARAM BUFFER 32 MB en el peor sitio: si `partial_renders` > 0 con 16 MB y baja con 32.
- Con eso, lista de culpables por zona y plan de arreglos (dibujo nativo al estilo MH3).
- Razor Capture (captura completa de un fotograma) necesita módulos del firmware de devkit y el
  visor de PC del SDK: fuera de alcance.
- 02.98-pgo: entrenamiento PGO nuevo (mar, islas, interiores, mazmorra con lava). Con sus
  `pgo-N.stream`, compilar la siguiente versión con el perfil nuevo.

## Tras los logs de la 02.98 / 02.98-pgo

- **Ralentización con el tiempo** con la escena quieta (mar, log de Razor: 18 → 9 fps en ~2 min;
  la espera a la GPU al empezar fotograma sube de 0,2 a 46 ms). Vuelve a la normalidad al
  cambiar de zona. Sin spill de texturas visible (memoria libre constante); 02.99 lo mide con
  `vita-textures` y las capturas de GPU cada 30 s dirán qué pasada crece.
- Cuelgue de la 02.98-pgo en la Cueva del Dragón: heap del juego agotado (96 MB) compilando un
  shader; en la versión de entrenamiento el compilador no tenía bloque propio (40 MB libres).
- Sala de lava sin entrenar en PGO (cuelgue).

## Tras los logs de la 02.99

- Spill de texturas descartado como causa de la ralentización en el mar (0 KB en toda la
  prueba A). La espera a la GPU sigue al tiempo (tormenta).
- GPU HW PROFILE no dejó ni mensajes ni CSV: 03.00 registra `vita-gpucap` en el log para ver
  si el plugin responde y si las capturas empiezan.
- Teletransporte con sala (03.00): probar los destinos de mazmorra; si alguno no carga, ajustar
  su sala/punto.

## Primeras capturas de GPU (03.01, `tools/gpucap_summary.py`)

Tiempo de fragmentos estimado por muestreo (4–7 % de los dibujados con tiempo; sirve para
ordenar, no para ms exactos):

| Escena | Reparto |
|---|---|
| Mar con tormenta | cielo 71 % (shader `f5457d4c` solo: 55 %), actores 18 % (sombras ~11 %) |
| Mar despejando | cielo 67 % (`f5457d4c` 43 %), actores 23 % (sombras ~14 %) |
| Isla Taura | cielo 36 %, actores 33 % (sombras 17 %), mundo 26 % |
| Interior (Pdrgsh) | actores 64 % (sombras 55 %), 2D 17 %, mundo 16 % |
| Cueva del Dragón | actores 44 % (sombras 30 %), mundo 30 %, post 14 % |

- `f5457d4c`: un solo paso TEV con textura, mezclado, 2 dibujados por fotograma (tablas de
  color unidas por COLOUR MERGE): los sprites del cielo. Shader trivial: el coste es superficie
  y superposición. Siguiente: censo (cuántos, tamaño en pantalla, alfa) y ahorro sin cambiar la
  imagen (sprites con alfa 0, geometría ajustada a la parte visible de la textura).
- Sombras reales (`dc265bd5`, `e61d7357`, `e050d291`): limitar cada dibujado de receptor al
  rectángulo de pantalla de su sombra (misma imagen, menos píxeles). Comparar con REAL SHADOWS
  OFF.
- Mundo de la Cueva del Dragón (`8c5789a9`), post en la cueva, 2D en interiores: después.
- La captura de Gohma no dio tiempos (revisar).

## 03.04 (log del 8 dic)

- LOW-RES CLOUDS, mar con tormenta (~95-100 sprites de nubes): OFF 14,0-14,5 fps, espera a la
  GPU ~21 ms por fotograma, cielo 24-30 ms de GPU por fotograma (capturas 7-8); ON 18,9-19,1 fps,
  espera 3-4 ms, cielo ~5 ms (capturas 5-6, 11-12). Se queda ON. Falta que el usuario confirme
  que se ve igual.
- Cueva del Dragón (M_NewD2), sala 2: FOOTPRINT 13,0-14,1 fps (sombras ~5,6 ms de GPU), OFF
  12,6-13,1 (~6,6 ms), REAL SHADOWS OFF 15,0-16,0. FOOTPRINT gana poco (~1 ms); se queda.
  Sala 0: 28,5 fps en ambos modos, limitado por la CPU.
- Ahora la CPU manda casi en todas partes: worker GX 33-34 ms por fotograma en el mar y
  56-64 ms en la sala 2 de la cueva (el juego lo espera 20-27 ms). Siguiente: VPK de perfil de
  CPU por muestreo (worker, hilo de render, juego) y dibujo nativo.

## 03.05 (log del 8 dic)

- MAGMA BATCH funciona (224 burbujas -> 1 dibujo por suelo, sin cambio visible) pero no cambia
  los fps en la sala 2 de la cueva (13,4 -> 13,6). Dibujos de `opa` 515 -> 69, worker en `opa`
  14,3 -> 9,5 ms, hilo de render 55 -> 42 ms por fotograma, CPU del worker 62 -> 54 ms. Pero
  el worker sigue ocupado ~71 ms por fotograma: la fase `pre` (inicio de fotograma,
  `begin_frame`) sube de 13 a 18 ms y hay esperas de staging a la GPU de 7-11 ms. Se queda ON.
- Siguiente: desglosar qué espera el worker al empezar el fotograma (hilo de render, valla de
  la GPU, buffers de staging, escenas parciales: 7-8 escenas por fotograma en la cueva) y, si es
  la GPU o el número de fotogramas en vuelo, atacar eso antes de seguir quitando dibujos.

## 03.06: resultado del estudio completo (log del 8 dic, 15 sitios)

- fps BASE: Isla Taura 20,9; Ciudad Taura 23,2; Isla del Dragón 15,1; Bosque Prohibido (isla)
  15,8; Torre de los Dioses (mar) 22,8; Fortaleza Maldita (mar) 17,2; Bosque Kolog 13,3; Cueva
  del Dragón 20,9; Bosque Prohibido 18,8; Torre de los Dioses 16,3; Fortaleza Maldita 15,2;
  Castillo de Hyrule 17,6; Templo de la Tierra 28,6; Templo del Viento 17,4; Torre de Ganon 28,9.
- Manda la CPU casi en todas partes, y el coste es el dibujo: en el hilo del juego el pintado
  (painter) gasta 24-47 ms por fotograma frente a 10-25 ms de lógica; el worker GX, 27-70 ms.
  Painter por fase: pre 8-9 ms (Hyrule 25: espera al worker), cielo ~7 ms en exteriores, opa
  (actores) 8-12 ms, 2D ~3 ms, partículas 2-3 ms, filtros/maskoff ~3 ms en el Bosque Kolog.
- GPU solo limita en Templo del Viento (resolución 75 %: +9,4 fps), Fortaleza Maldita (+3,7),
  Castillo de Hyrule (+2,8) y Torre de los Dioses (+2,1).
- Sombras reales: +1-3 fps al quitarlas en Hyrule, Templo del Viento, Torre de los Dioses,
  Bosque Prohibido, Isla Taura, Bosque Kolog.
- GX QUEUE 2 y EXTRA DRAW BUFFER: sin ganancia en ningún sitio (descartados).
- Orden de ataque: (1) dibujo nativo del lado del juego y del worker: cielo (7 ms de painter en
  exteriores), actores `opa`, fase `pre`; (2) sombras reales (CPU y GPU); (3) GPU del Templo
  del Viento (`pre` 21 ms de espera a la GPU).

## 03.07 (pendiente de prueba)

- STARS IN ONE DRAW: de noche en un exterior, ON/OFF (fps, `vita-cpu-packets`
  dKankyo_star_Packet, worker), y que el cielo estrellado se vea igual.
- Paquetes caros del hilo del juego por orden (03.06): estrellas 5,5 ms, mar `daSea_packet_c`
  6,9 ms (mar abierto), hierba `dGrass_packet_c` 2,7-8,4 ms, polvo `dKankyo_housi_Packet`
  3,1 ms, olas 1-1,5 ms, nubes 0,6-1,9 ms; actores (`J3DMatPacket`) 3-11 ms.
- Jefes (log 03.06): Gohma 13 fps por GPU (jefe ~10 ms, 2D a pantalla completa ~15 ms,
  partículas de lava); con `vita-shader-dump.txt` (03.07) ver qué son las dos pasadas 2D y
  abaratarlas. Kalle Demos 21,5 (worker), Gohdan 22,5 (GPU + worker).

## 03.08 (pendiente de prueba)

- Puppet Ganon por teletransporte: que ya no se cierre (buscar `vita-player-demo-btp-missing`).
- Estrellas (03.07) aún sin probar.
- Gohma: el coste GPU son partículas grandes (a03dd6c4, b792bfd5, 3cc7ce30), no efectos 2D.

## 03.09 (pendiente de prueba)

- Puppet Ganon por teletransporte: buscar `vita-player-demo-bt*-heap` / `-missing` en el log.
- Estrellas: ahorran ~1 ms del hilo del juego sin subir fps (manda el worker GX). Lección: para
  subir fps hay que bajar el tiempo del worker (o del juego solo donde él sea el límite).

## 03.10 (pendiente de prueba)

- STUDY TOUR con el tramo `no_profile`: fps reales sin CPU PROFILE en los 15 sitios.
- Ganondorf/Puppet Ganon: cierre en `dProcTool` al cargar el btk de la escena (aparcado), y
  truco de inventario completo (pedido, para más tarde).
- Dibujo nativo: empezar por (a) estado de material J3D precompilado.

## 03.11 (pendiente de prueba)

- 2D FLAT MATRIX: ON/OFF con el HUD en pantalla (fps, `vita-worker-phase` 2d, `vita-dirty 2d`),
  y que el HUD se vea igual (posiciones, giros, escalas, menús).
- Estudio 03.10: CPU PROFILE apenas cuesta (0-1,6 fps). Por fase del worker, en todos los
  sitios: Link `opa_p` 8-10 ms, 2D 7-12 ms; actores `opa` 14-17 ms en islas; `pre` 12-18 ms
  donde manda la GPU (mar de la Torre de los Dioses, Templo del Viento: resolución 75 % +4,5/+7,9).

## 03.12 (log del 10 dic)

- 2D SHARED TEV: fase 2d del worker 8,0 -> 6,2 ms por fotograma; dibujos 2D 109 -> 100. Se queda
  ON. Siguen cortando: cambios de textura de otro tamaño/formato (L4879, ~64/fotograma; la unión de
  texturas exige mismo tamaño y formato), modo de muestreo de textura (L1707, ~57) y escala de
  coordenadas (L1563).
- Conclusión: el coste del 2D es sobre todo el coste fijo de cada dibujo en el worker (~60 µs:
  pipeline, uniformes —con las tablas de color de la unión, ~1,8 KB por dibujo—, texturas), no
  el número de dibujos. Siguiente: dibujador 2D nativo (comando propio del worker -> orden de
  dibujo nativo en el hilo de render, con programa fijo, vértices ya en espacio de recorte y la
  textura cargada), y lo mismo después para Link.

## 03.13 (log del 10 dic)

- 2D NATIVE: HUD reflejado verticalmente (arreglado en 03.14). Solo ~16 de ~80 imágenes por
  fotograma cumplen las condiciones (textura con alfa y colores por defecto): fase 2d 6,5-7 ms,
  casi igual. Siguiente: ampliar a texturas opacas, colores negro/blanco no neutros y 2 texturas.

## 03.14 (log del 10 dic)

- HUD nativo correcto. Link: `opa_p` 9,5 ms con 54 de 56 formas ya nativas: lo que cuesta son
  sus materiales (31 listas GX por fotograma, ~4200 BP y ~1100 XF). "Link nativo" = materiales
  precompilados (ver 3a'), siguiente bloque.

## 03.15 (log del 10 dic)

- HUD nativo correcto. Fase 2d: 8,9 -> 6,1 ms (selección), 7,0 -> 5,6 ms (mar).

## 03.16 (log del 10 dic)

- Link 8-10 ms en todos los sitios; BP ~5 ms de eso, 62 % repetidos. Montar dibujos ~1,7 ms.

## 03.17 (log del 10 dic)

- Sin fallos visuales; filtro solo -18 % de BP (copia de registros borrada por listas de forma).

## 03.18 (log del 10 dic)

- Sin fallos visuales. El filtro ya quita ~45-50 % de los BP (10.400 -> 5.600 por fotograma en el
  mar). Link: BP 3.700 -> 1.750 por fotograma, fase opa_p 9,5 -> 7,8 ms. fps igual.
- Por qué no suben los fps: el hilo del juego está tan cargado como el worker (game_run ~50 ms
  frente a worker_run ~48 ms en el mar), así que bajar solo el worker no adelanta el fotograma.
- Sala de la lava (Cueva del Dragón, room 2): parón de ~20 ms por fotograma en los dos hilos a la
  vez (juego `game_wait` 22-24 ms, worker `begin_frame` 18-20 ms, fase `pre` 19-21 ms). Hay que
  mirar qué espera `begin_frame` ahí (GPU, copia del EFB o la textura de distorsión de la lava).
- Siguiente: (1) ese parón; (2) hilo del juego: painter 25-45 ms (opa_bg, opa, sky en el mar).

- MATERIAL BP FILTER ON/OFF en el mar y en una mazmorra: que todo se vea igual (materiales,
  colores, transparencias de Link y actores) y fases opa_p/opa/xlu_bg, fps. Siguiente si va bien:
  lo mismo para CP/XF de los materiales y para las matrices de Link.

- Solo medición para Link: `vita-worker-phase-kinds` y `vita-worker-phase-draw` en el mar con
  Link a la vista, en una isla y en una mazmorra.

- HUD: todas las imágenes de 1-2 texturas nativas. Comprobar iconos de objetos (2 texturas),
  botones con colores, mapas, menús, texto (sigue por GX). `vita-j2d-native` y fase 2d.

- 2D NATIVE (HUD): ON/OFF con el HUD en pantalla y en menús (mapa, inventario, tienda). Ver que
  se ve igual (posiciones, transparencias, bordes, giros del icono del viento) y comparar
  `vita-worker-phase` 2d, `vita-j2d-native draws`/`joined` y fps.
- Si va bien: siguiente paso Link nativo (mismo esquema: vértices preparados, programa fijo con
  su material), luego actores.

## 03.19 (por probar)

- Hitos de dibujado nativo acordados (10 dic): punto 2 (2D completo) en la 03.19; punto 1
  (modelos) empezado con Link; luego 3 (partículas), 4 (entorno: mar, hierba, nubes, olas,
  estrellas), 5 (sombras y pasadas de pantalla); después el worker en general. La sala de la lava,
  el cuelgue de Ganon y el truco del inventario quedan aparcados.
- 2D NATIVE TEXT/WINDOWS ON/OFF: textos (diálogos, nombres, menús, pantalla de título, selección
  de archivo) y marcos de ventanas iguales en posición, color, contorno y transparencia.
- LINK NATIVE ON/OFF: Link igual (ropa, cara, ojos, boca, espada, escudo, brillos, transparencias)
  y `vita-link-native` (fallbacks/blocked bajos, cached estable), fase `opa_p`.
- Pendiente del punto 1: materiales nativos de todos los actores; programa y uniformes de cada
  material resueltos una vez; matrices de huesos como único dato por fotograma.

## 03.20 (por probar)

- 03.19: sin fallos visuales; texto/ventanas nativos OK; Link 100 % fichas, caché estable.
- Vibración: la PS Vita no tiene motor; descartado.
- ALL MODELS NATIVE y NATIVE STATE LISTS ON/OFF (mar, isla, mazmorra, tienda, cambio de
  escenario): actores, objetos y salas iguales (colores, texturas animadas, agua, transparencias).
  `vita-all-native` (state_rejected, fallbacks), `vita-link-native` (cached, cache_kb), fases
  `opa_p`/`opa`/`opa_bg`/`xlu_bg` y `vita-phase game` (hilo del juego).
- 03.21: cerrar el punto 1 (programa y uniformes por material; dibujo nativo por forma).

## 03.21 (por probar)

- 03.20: sin fallos visuales; sin ganancia; caché llena en el mar (listas animadas); ~200-290
  listas/fotograma fuera por texturas o vértices.
- NATIVE ANIMATED PATCHES y el resto ON/OFF: animaciones de color y de textura (agua, ojos y boca,
  brillos, fuego, banderas), texturas que cambian, iconos de objetos en 3D.
- Log: `vita-all-native` (patched alto, state_rejected bajo), `vita-link-native` (cached y
  cache_kb que ya no llegan a 4095, blocked bajo), `vita-cpu-j3d` (mat_load/predraw/packet_dl).
- Siguiente: puntos 3 (partículas), 4 (entorno), 5 (sombras y pasadas).

## 03.22 (por probar)

- 03.21: sin fallos; parches de animación OK; caché aún llena en el mar (listas en memoria
  temporal) -> vaciado al final del fotograma.
- NATIVE PARTICLES ON/OFF: humo, chispas, polvo, agua, fuego, destellos, hojas, efectos de
  espada y de objetos; posición, tamaño, color, transparencia, giro y animación de textura.
  `vita-native-particles` (native frente a gx y el motivo), fases `particle` del worker y del
  juego. Si gx domina por niebla (4) o prueba alfa (5), siguiente paso: añadirlas al programa.
- Siguiente: punto 4 (entorno).

## 03.23 (por probar)

- 03.22: cierre al entrar al castillo de Hyrule tras una sesión larga (patcher GXM lleno); partículas
  nativas a 0 (motivo 8).
- Repetir la sesión larga hasta el castillo; `vita-shader-patcher` (cuánto se acerca a 6144/8192).
- NATIVE PARTICLES ON/OFF otra vez: ahora sí deberían dibujarse en nativo (native > 0).
- Si el patcher sigue creciendo sin techo: liberar los programas que no se usan (pendiente).

## 03.24 (por probar)

- 03.23: crash en GanonA sala 1 (montón lleno por el compilador de shaders) -> tope corregido.
- Truco FULL INVENTORY: Puppet Ganon y Ganondorf (cuelgue aparcado desde antes). Teletransporte
  PUPPET GANON / GANONDORF.
- Rendimiento a revisar con logs: Gohma (el que más cosas tiene en pantalla) y la intro de Molgera
  (lenta).
- Si aparecen shaders que no compilan ("fatal internal error") con el tope nuevo, avisar.

## 03.25 (por probar)

- 03.24: crash al entrar en Puppet Ganon (montón de equipo de Link) -> ampliado. Probar Puppet
  Ganon y Ganondorf con inventario completo; `vita-sword-heap`.
- NATIVE PARTICLES ON/OFF: partículas con bordes recortados (hojas, chispas, polvo) iguales;
  `last_gx_reason` ya casi nunca 5.
- Molgera (intro) y Gohma: limitados por la GPU. Log con GPU HW PROFILE activado en la intro de
  Molgera para saber qué pasada se lleva los ~100 ms.

## 03.26 (por probar)

- 03.25 no arrancaba (palabra reservada de Cg en el programa nativo). Probar lo mismo que la 03.25.

## 03.27 (por probar)

- 03.26 seguía cerrándose (fallo anotado de la 03.25). Probar lo mismo que la 03.25.

## 03.28 (por probar)

- Puppet Ganon / Ganondorf por teletransporte con FULL INVENTORY (activa 2D01; no guardar la
  partida si no se quiere ese cambio de estado). Si aún falta algo: `vita-player-demo-*-missing`.

## 03.29 (por probar)

- 03.28: Puppet Ganon y Ganondorf entran; cierre al empezar la batalla de Ganondorf (texturas).
- Batalla de Ganondorf entera; `vita-textures` (cdram_kb ~50000, phycont_spill_kb) y
  `vita-shader-patcher` (que vertex_usse no se acerque a 4096 en sesiones largas).

## Memoria (revisar más adelante, 10 dic)

- 03.29: las batallas cargan (Puppet Ganon, Ganondorf). Queda revisar que no se agote la memoria en
  sesiones largas: arena de texturas (~50 MB, desbordamiento phycont 16 MB), patcher (vértice
  4 MB; hasta 2,4 MB vistos), montón de 96 MB con el compilador de shaders (tope 03.24), caché de
  materiales nativos (vaciado al llenarse, 03.22). Faltaría: liberar programas GXM que no se usan y
  un registro de picos por sesión.

## GPU (capturas GPU HW PROFILE de la 03.29, 10 dic)

- Molgera (intro, kazeB, 7,4 fps): 83-90 % del tiempo de GPU en `post/filter`, programa GX
  `a03dd6c4`, ~2 dibujos por fotograma de ~55 ms cada uno.
- `a03dd6c4` y `b792bfd5` también pesan en el 2D: Gohma 26 %, Templo del Viento 41 %.
- Jalhalla: partículas 28 % (`3e7575e1`). Sombras (`dc265bd5`, `e050d291`, `e61d7357`) 10-35 %
  en casi todas las zonas.
- Partículas nativas: de media 142 de 248 por fotograma nativas; el resto por prueba alfa no simple
  (5) o varias etapas TEV (1).

## 03.30 (por probar)

- NATIVE PARTICLES ON/OFF: partículas con recorte (hojas, chispas, polvo, fuego) y cruces (humo
  de dos planos, efectos de espada). `gx_by_reason` dirá lo que queda (niebla 4, varias etapas 1).
- Siguiente: punto 4 (entorno: mar, olas, cielo; después hierba, árboles, flores).


## 03.31 (probada)

- BULK VERTICES: 1 bloque de 81 KB por fotograma en el mar; FAST VERTICES ~8.000 escrituras.
  Ganancia pequeña (~1-2 ms); el mar con lluvia va limitado por la GPU (`begin_frame` hasta 27 ms).

## 03.32 (probada: NATIVE WEATHER ON más lento en el worker, ver 03.33)

- Lluvia en el mar (Canción del Viento/Tormentas o zona con lluvia), nieve (Isla del Hielo), polvo,
  ceniza (Isla del Fuego): NATIVE WEATHER y SKIP NO-OP ALPHA TEST ON/OFF. Debe verse igual y bajar
  `begin_frame`/`game_wait` y el tiempo de `filter` del pintor.
- Pendiente del punto 5: sombras (10-35 % de GPU), filtro de Molgera, motion blur, DoF, copias.

## 03.33 (se cerraba al entrar al mar con lluvia; ver 03.34)

- Lluvia en el mar: NATIVE QUAD CACHE ON/OFF y NATIVE WEATHER ON/OFF. Con caché, el `filter` del
  worker debe bajar de 18 ms a ~2 ms y NATIVE WEATHER ON debe ganar a OFF.
- Mazmorra con 2D y partículas: NATIVE QUAD CACHE ON/OFF sin diferencias visuales (texturas
  equivocadas en partículas o 2D serían un fallo de la caché).

## Estado de los puntos de dibujo nativo (03.32, mar con lluvia)

- 1 (2D): quedan 7 dibujos GX por fotograma (rectángulos de color de ventanas, mapa, d_meter).
- 2 (modelos): `state_rejected` 268 por fotograma (listas de estado rechazadas), shape_gx en opa 47,
  xlu_bg 117, sombras 58; Link 8 fallbacks. Falta saber el motivo de los rechazos.
- 3 (partículas): 0 por GX salvo estelas/cintas/puntos (8 dibujos). Cerrable.
- 4 (entorno): mar y clima hechos; quedan hierba/árboles/flores (listas propias) y el cielo
  (101 dibujos, 7 nativos).

## 03.34 (se cerraba igual; causa: vértices nativos desalineados, ver 03.35)

- Con el truco de lluvia: entrar al mar desde el título. Si se cierra, poner NATIVE QUAD CACHE OFF
  en el título y repetir (y después NATIVE WEATHER OFF) para separar la causa.
- Las mismas pruebas de la 03.33 (caché ON/OFF, NATIVE WEATHER ON/OFF, mazmorra con 2D).

## 03.35 (probada: sin cierres; caché -11 ms en worker con lluvia)

- Con el truco de lluvia: entrar al mar desde el título (antes se cerraba al cargar sea room 0).
- Después, las pruebas de la 03.33 (NATIVE QUAD CACHE y NATIVE WEATHER ON/OFF con lluvia; mazmorra).

## 03.36 (se cerraba al entrar a la partida: montón JKR corrupto por AUTO NATIVE LISTS; ver 03.37)

- Lluvia en el mar: WEATHER BATCH ON/OFF (con NATIVE WEATHER ON): debe bajar el `filter` del worker
  (9 ms en 03.35) y ganar a NATIVE WEATHER OFF.
- Bosque Prohibido: QUAD CACHE SAME-VALUE SKIP ON/OFF: `misses_per_frame` debe bajar.
- AUTO NATIVE LISTS ON/OFF en isla con hierba/árboles/flores (Isla Initia, Isla Dragón), Bosque
  Prohibido y una mazmorra con enemigos: nada debe desaparecer, parpadear ni deformarse;
  `vita-auto-lists tokens_per_frame` > 0.
- GXBEGIN CENSUS: pasar por menús, mapa, mar, islas: el log dirá qué dibuja aún por GX inmediato.

## 03.37 (probada: sin cierres; auto lists sin efecto; censo completo)

- Las mismas pruebas de la 03.36. Además, `vita-auto-lists` dirá por qué se rechazan las listas.
- Siguiente (según el censo GXBegin): nubes (`drawVrkumo`), destellos del mar (`drawWave`), líneas
  3D, telas (`dMCloth_c`), estelas JPA y `fillBox` 2D a dibujo nativo en bloque.

## 03.38 (probada: sin cambios visuales; cuadro nativo 11-20 µs, ver README 03.39)

- AUTO NATIVE IMMEDIATE ON/OFF en: menú de pausa y mapa (2D), mar (nubes, destellos, sol),
  partículas con estelas (espada, bumerán, humo, ondas en el agua), cuerdas/cadenas. Nada debe
  cambiar de aspecto. `vita-auto-immediate worker_gx_per_frame` y `gx_why` dicen qué no cupo.
- AUTO NATIVE LISTS + DIRECT ATTRS ON/OFF en isla con hierba, Omori, mazmorra con enemigos.
- `vita-native-quad-timing`: dónde se van los ~7 µs por cuadro nativo.
- `vita-prepared-register`: por qué no se dibujaban las listas automáticas.
- Quedan para la siguiente: dibujos sin textura, dos texturas, telas (normales), líneas/puntos.

## Después del dibujo nativo (para quedar como MH3)

1. Coste por píxel en GPU: bloques de material (uniforms), shaders fijos para cielo, mar y
   partículas, bind groups (hoja de ruta "al estilo MH3").
2. Punto 5: sombras, filtros (Molgera), motion blur, DoF, copias de pantalla.
3. Worker en general (hito acordado).
4. Paso variable / sincronía de cinemáticas (barril a la Fortaleza, torre).
5. Zonas concretas lentas (fuego de Ganondorf, Molgera) y memoria (revisión pendiente).
6. Partida completa de principio a fin, guardado/carga.

## 03.39

- Teletransporte a Isla Initia.
- Siguiente (dibujo nativo): abaratar el cuadro nativo (bloques con estado resuelto una vez y
  vértices en lote), niebla y canal de color en el camino nativo, formatos con normales e índices
  de matriz; retirar AUTO NATIVE LISTS.

## Hoja de ruta acordada (11 dic, tras la 03.39)

1. 03.40: bloques nativos baratos (estado una vez por bloque, vértices de golpe) y medir µs por
   cuadro; comparar fps con NATIVE WEATHER / AUTO NATIVE IMMEDIATE / partículas ON/OFF. Retirar
   AUTO NATIVE LISTS.
2. 03.41: que quepa casi todo en el camino nativo: niebla, color de vértice/iluminación simple,
   dibujos sin textura y con dos texturas, normales e índices de matriz (telas, líneas). Cierra
   de verdad los puntos 1 y 3 y casi todo el 4.
3. 03.42-03.43: punto 2 (modelos): llevar al camino de Link las formas que aún van por GX.
4. Después: coste de la GPU por píxel (shaders fijos cielo/mar/partículas, precisión, descartes)
   junto con el punto 5 (sombras, filtros).
5. Luego: worker en general, sincronía de cinemáticas, zonas lentas y memoria, partida completa.

## 03.40 (probada: 4,5-7,5 µs por cuadro; GPU limita en el mar)

- Tormenta en el mar, Isla Initia, Omori: NATIVE BLOCKS ON/OFF (con NATIVE PARTICLES, NATIVE
  WEATHER y AUTO NATIVE IMMEDIATE ON). `vita-native-quad-timing total_us` debe bajar mucho de
  11-20 µs y `quads_per_block` subir; comparar fps y `worker`.
- Después, con NATIVE BLOCKS ON: NATIVE WEATHER y AUTO NATIVE IMMEDIATE ON/OFF para ver si ya ganan.

## 03.41 (probada: partículas 100 % nativas; niebla nativa salvo con rango)

- Mar (nubes, sol, destellos), Isla Initia (2D, partículas, humo), menús y mapa (fillBox,
  triángulos del mapa), zonas con niebla (Omori, Forest Haven, mar de noche):
  NATIVE FOG y NATIVE NO-TEXTURE QUADS ON/OFF. Nada debe cambiar de aspecto (atención al color
  de la niebla en partículas lejanas y nubes).
- Log: `vita-auto-immediate` (fog/notex por fotograma, worker_gx_per_frame debe bajar) y
  `vita-auto-immediate-gx-why` (qué queda: etapas, canal...), `vita-native-particles gx`.

## 03.42 (probada: ver README 03.43, lista de lo que queda por GX por llamador)

- Jugar normal por mar (día y noche), Isla Initia, una mazmorra, menús y mapa. Mirar en el log
  `vita-auto-immediate-gx-why` (4fog debe ir a ~0) y `vita-auto-immediate-gx-callers` (qué sitios
  quedan por GX y por qué) para cerrar el punto 1 y el resto del 4.

## 03.43 (probada: destellos del mar nativos; ver README 03.44)

- Jugar normal: mar (destellos `drawWave`), Isla Initia, una mazmorra, menús y mapa. Mirar
  `vita-auto-immediate-gx-callers`, `-gx-why` y `vita-gx-begin` (atributo que rechaza el formato).
- Siguiente: 03.44 cerrar puntos 1 y 3 (canal/etapas/formato de esos llamadores) y el resto del 4
  (líneas, telas, bordes del mar); después punto 2.

## 03.44 (probada: todo correcto a nivel visual)

- Jugar normal: mar (estela del barco = `dPa_trackEcallBack`, bordes del mar, ondas), cuerdas y
  velas/banderas (líneas y telas), menús y ventanas, mapa. NATIVE TEV STAGES ON/OFF si algo cambia.
- En el log: `vita-auto-immediate-gx-callers` debería quedar casi vacío salvo sombras y `dDlst_2Dm`.

## 03.45 (probada: todo correcto; vela del barco bien, iluminados 124-203 quads/frame)

- Navegar viendo la vela del barco y banderas/telas (iluminación por vértice): deben verse igual;
  NATIVE VERTEX LIGHTING ON/OFF si algo cambia. Cuerdas/cadenas.
- Pendiente para la fase GPU (shaders fijos): estela del barco, bordes del mar y estelas JPA con
  textura indirecta. `dDlst_2Dm` (dos texturas) y sombras (punto 5).

## 03.46 (probada) — punto 2, censo de modelos

- Estado tras 03.45: puntos 1 y 3 cerrados (salvo `dDlst_2Dm`, ~3/frame); del 4 quedan la estela
  del barco, bordes del mar y `JPADrawExecStripe` (textura indirecta) para la fase GPU; sombras al 5.
- 03.46 sólo mide: `vita-gx-shapes` nombra las listas de formas que aún van por GX (archivo, tipo
  0 preparable / 1 NBT / 2 atributos directos / 3 skinned off, primer comando, bytes, llamadas/frame).
- Probar: mar con Isla Initia a la vista, entrar en Initia (casas, NPC), y si se puede una mazmorra.
- Siguiente (03.47+): preparar las listas que salgan más en el censo según su tipo.
- Resultado 03.46: ninguna lista sin preparar viene de los archivos (todos los modelos ya van
  nativos). Por GX quedan: `08`/384 bytes = VcdVat de `J3DShape` (estado) y listas `98` pequeñas
  del propio código del juego. Punto 1 cerrado (queda `J2DPicture::drawTexCoord` 1/frame y sombras,
  que van al 5). Punto 4: cuerdas (`mDoExt_3DlineMat1_c`, 66/frame en M_NewD2, razón 2).

## 03.47 (probada) — cuerdas, listas del código, inicio de la fase GPU

- NATIVE LATE TEXTURE: textura en una etapa posterior con las anteriores constantes (cuerdas).
  Log `vita-native-late-texture` (dibujos/frame y la forma TEV del último rechazo por razón 2).
- `vita-gx-shapes` da la dirección de las listas sin archivo y `data_base` para simbolizarlas.
- CLEAR DEPTH FIRST: un borrado completo de color y profundidad borra antes la profundidad, así
  la escena empieza sin cargarla. `vita-gpu-scene-shapes` añade cb=/db= (escenas que empiezan
  con borrado de color con carga de profundidad / con borrado de profundidad sin carga).
- GPU TIMING pone el programa de cada escena (p=) para saber qué pasada cuesta cada ms.
- Siguiente (03.48): con GPU TIMING, recortar pasadas/copias y shaders fijos (estela, mar, cielo,
  sombras: punto 5).
- Resultado 03.47 (GPU TIMING en el mar, tiempos inflados): escena principal ~65 de ~90 ms;
  `Depth_Peek` 8-9 ms; nubes a baja resolución 6-8,5 ms; escena vacía + copia al empezar ~4,6 ms.
  CLEAR DEPTH FIRST funciona (las escenas 0 y 2 ya no cargan profundidad). Listas `98` por GX:
  `l_shadowVolDL`/`l_shadowVolumeDL` (punto 5), `dWood` arbustos, `l_bonboriDL`, `l_YfloorDL`.
  Tirón cada 10 s = escritura síncrona del informe del log (~400 ms). Cuerdas: no salieron.

## 03.48 (fallida: se cerraba tras el título; ver 03.49)

- ASYNC LOG: el log va a un búfer y lo escribe un hilo de baja prioridad (`vita-async-log`).
- Registro de tirones `vita-hitches` (frames de 150 ms o más: shaders, informe, log pendiente).
- SPARSE DEPTH PEEK: la lectura de profundidad solo pinta parches de 32x32 en los puntos que el
  juego consulta; una completa cada 16 (`vita-depth-peek-sparse`).
- `vita-gpu-frame-sequence`: las escenas de un frame en orden, para decidir el recorte del inicio.
- Prueba: mar con sol (destello del sol al taparlo con la vela o una isla), y 3-4 min con
  GPU PROFILE AUTO en el mar.

## 03.49 (probada) — arreglo de la 03.48

- 03.48 se cerraba tras el título: `GXM draw exact pixel clip mask failed: 805b001f`. SPARSE DEPTH
  PEEK usaba recortes (scissor) sobre un destino sin profundidad. Ahora cada parche es el viewport.
- Las pruebas son las mismas de la 03.48.
- Resultado 03.49: arranca bien. SPARSE DEPTH PEEK funciona (~6 puntos por lectura, una completa
  cada 16; la escena `Depth_Peek` de 8-9 ms ya no sale en GPU TIMING). ASYNC LOG no escribía: el
  hilo no se creaba (prioridad 0x10000100+60 fuera de rango); el anillo solo se vaciaba al llenarse.
  Aun así, sin GPU TIMING los informes ya no dan tirón (n=0 en varias ventanas seguidas).
- GPU PROFILE AUTO (mar, muy ruidoso porque cambia la vista): `small` (solo 240x136 sombreado)
  baja de ~70-77 a ~31 ms => el coste es sobre todo por píxel; quitar cielo ahorra ~15-20 ms,
  quitar mezclas ~15, actores ~10. La escena principal es ~57 de ~63 ms.
- Orden de un frame: 0 EFB sin dibujos (empieza con borrado de profundidad, la guarda) -> 1 copia
  960x540 -> 2/3 escena y copia 480x272 -> 4 escena principal (empieza con borrado de color y
  CARGA la profundidad borrada en 0) -> copias -> pantalla.

## 03.50 (probada)

- ASYNC LOG: hilo con prioridad 0x10000100+20; `thread=` en `vita-async-log`; sin hilo, vacíos
  pequeños de 16 KB en vez de 256 KB.
- CARRY CLEARED DEPTH: una profundidad que una escena solo borró empieza la siguiente con ese
  valor en vez de cargarla (escena 4). Log `vita-carry-cleared-depth scenes_per_frame=`.
- Resultado 03.50: hilo del log OK (sin tirones en el mar); sol OK con SPARSE DEPTH PEEK; CARRY
  CLEARED DEPTH 0 en el mar (la escena de nubes pisaba la única profundidad recordada).
- Fuente de las nubes (`vita-sky-shaders.txt`, programa de 4 texturas): ya es mínimo (4 lecturas
  y 4 etapas triviales); un shader fijo no lo abarata. Su coste es lectura de texturas y
  superposición, y ya va a baja resolución. Falta saber qué parte del grupo `sky` cuesta los
  ~15-20 ms que ahorra quitarlo (sus subgrupos no explican el total).

## 03.51 (probada: sin compilar nada en instalación limpia; bank_install=1)

- Banco de shaders en la VPK (`cache.pack` + `glsl.index` capturados en la Vita del usuario,
  15 MiB; fuera del repositorio, `TWW_VITA_SHADER_BANK_DIR`). Si la tarjeta no tiene caché, se
  copia allí la primera vez (`bank_install=` 1 copiado, 2 ya había caché, 3 sin banco, 4 fallo).
- CARRY CLEARED DEPTH por superficie (hasta 4).
- Resultado 03.51: CARRY CLEARED DEPTH 1,00 escenas/frame en el mar (la escena principal ya no
  carga profundidad); mar ~14,8 fps.

## 03.52 (probada: viento OK)

- Truco FAVOURABLE WIND (menú de trucos): en el barco, el viento sopla hacia donde apunta.
- Prueba A/B de FIXED WORLD SHADER (02.22, apagado) ahora que el límite es la GPU.
- Siguiente: shaders fijos por familias de TEV (censo de las más usadas por píxeles).
- Resultado 03.52: FIXED WORLD SHADER no se aplica nunca (`eligible=0`): es del camino de dibujo
  antiguo; el A/B no vale. Cuerdas: no salieron en las salas probadas.

## 03.53 (probada) — coste de GPU por programa

- GPU PROFILE PROGRAMS (menú, SLOW): ciclo de 13 ventanas de 10 s. La 0 dibuja todo y ordena los
  programas por dibujos (`vita-gpu-program-rank`); la k recorta todos los píxeles del k-ésimo
  (region clip ALL) y `vita-gpu-program-skip` + `vita-gpu-frame-ms` dan lo que ahorra.
- Siguiente: shaders fijos para los programas más caros.
- Resultado 03.53: muy ruidoso (±10 ms entre ventanas) y los programas de material del mundo
  cambian de número al moverse (muchas ventanas recortan 0 dibujos). Un candidato claro:
  `GX Shader bf025a13` (recortado: ~61 frente a ~75 ms en el mar; 44 frente a ~70 en Dragon Roost).
  `GX Shader b4a947ee` también baja en la mazmorra (55 ms) y es el que más dibuja (hasta 65/frame).

## 03.54 (probada) — volcado de los programas caros

- `bf025a13` (fase 4, shadow): volúmenes de sombra en tiempo real (`dDlst_shadowReal_c::draw`,
  `l_shadowVolDL`, 4 pasadas por sombra: shadowVol, frontZ, frontNoZSub, clear). Vértice solo
  posición; fragmento rgb 0, alfa = tevreg0.a + niebla. Coste = relleno/overdraw, no el shader.
- `b4a947ee` (fase 8, opa): iluminación por vértice, textura × color, alpha compare `a>0` con
  discard (recortes: vegetación/actores). El discard estorba al HSR. Sin cambio aún.

## 03.55 (probada: sombras iguales; ~3-5 ms de GPU menos en el mar, con ruido) — MASKED NO FOG

- Opción MASKED NO FOG (ON por defecto): si el dibujo no escribe color (`colorUpdate` off, las
  pasadas de los volúmenes de sombra), el programa se crea sin niebla. Resultado idéntico.
- Log `vita-masked-no-fog enabled= draws_per_frame=`.
- A probar: A/B con GPU TIMING en el mar y en Dragon Roost; sombras iguales.
- Siguiente: menos pasadas o volúmenes más baratos para las sombras; `b4a947ee`.

## 03.56 (probada: sombras bien; mar 34 % de pantalla por sombra y ~58 ms GPU; sin A/B de CLEAR RECT) — sombras: recorte y limpieza en su rectángulo

- En la 03.55, navegando, las sombras se dibujaban sin recorte (`full=127 scissored=0`). Causas
  posibles: la huella sobre el mar no cabía en 1024 puntos o tenía puntos detrás de la cámara.
  Ahora 4096 puntos y, si falla, se usa el rectángulo del volumen (modo 1) en vez de pantalla
  completa. Log `vita-shadow-why overflow= behind= volume_fallback= max_points=`.
- SHADOW CLEAR RECT (ON): la pasada de limpieza de cada sombra también en su rectángulo (las de
  marcado ya lo estaban). A probar: sombras iguales (sin manchas ni sombras dobles al cruzarse
  dos), `full` cerca de 0 navegando, y GPU TIMING ON/OFF.
- Siguiente: menos pasadas por sombra (necesita leer los materiales `l_*Mat` en el arranque), luego
  `b4a947ee` (recortes con discard).

## Estado frente a MH3 (11 dic, 03.56)

- Hecho: dibujo nativo (2D, modelos, partículas, mar/clima/cielo); banco de shaders en la VPK sin
  compilar en partida; log asíncrono; profundidad y destello del sol sin copias de más.
- A medias: coste de GPU por píxel (sombras en curso; recortes, cielo, mar, partículas con shaders
  fijos); punto 5 (filtro de Molgera, motion blur, DoF, copias); cuerdas comprobadas (casa de la abuela, 11 dic: bien).
- Falta: worker en general, paso variable / sincronía de cinemáticas, fotos de la Cámara
  Luminográfica, memoria en sesiones largas, zonas lentas (Molgera, Ganondorf), partida completa.

## 03.57 (probada: full=0 siempre; CLEAR RECT sin diferencia medible) — huella recortada en el plano cercano

- 03.56: con la cámara cerca (`sea` sala 0) `behind=101`: la huella llegaba detrás de la cámara y
  el rectángulo del volumen también, así que pantalla completa (GPU 81 ms). Ahora la huella se
  recorta en el plano cercano en espacio de ojo. Log `near_clipped=`; `full` debe quedar en ~0.
- Volcado único de los materiales de las sombras (`vita-shadow-mat`) para decidir qué pasadas
  quitar o fundir.
- Falta el A/B de SHADOW CLEAR RECT.

## 03.58 (probada: state=1, ~90-360 sombras fundidas por ventana; falta A/B con GPU TIMING) — SHADOW MERGE FRONT

- Materiales de las sombras (volcado 03.57): volumen trasero con z GEQUAL suma A; frontal con z
  LEQUAL suma A; frontal sin z resta A; receptores oscurecen por alfa de destino (y prueba alfa
  con la textura proyectada); limpieza escribe alfa sin z. Las dos pasadas frontales se funden en
  una (z GREATER + resta): una pasada de volumen menos por sombra, mismo resultado.
- Opción SHADOW MERGE FRONT (ON). Log `vita-shadow-merge-front state= merged=` (state 1 = construida,
  -1 = listas distintas de lo esperado, se usan las dos pasadas).
- `vita-shader-dump.txt` ya no se crea.
- A probar: sombras iguales ON/OFF (Link, barco, enemigos, también con la cámara cerca) y GPU
  TIMING ON/OFF en el mismo sitio.

## 03.59 (probada) — Settings en orden alfabético

- SHOW FPS y RESOLUTION primero; el resto por orden alfabético de su nombre.
- Guardado de `settings.txt`: el búfer de 1024 bytes ya no cabía (~1,7 KB) y se salía de él;
  ahora 8 KB y se detiene al llenarse. Comprobar que las opciones del final de la lista se
  guardan al reiniciar.

## Perfil por programa tras la 03.59 (mar, 11 dic)

- GPU PROFILE PROGRAMS: ningún programa domina; recortar cualquiera ahorra 0-5 ms (ruido ±4 ms).
  La escena principal (~47 ms) está repartida entre muchos "World GXM Native material".
- Banco de shaders (análisis fuera de la consola de `cache.pack`): 2276 programas de fragmento,
  mediana 31 instrucciones USSE, p90 151, 142 con 200 o más (máx. 1039).

## 03.60 (fallida: GPU crash al entrar al mar con el diccionario activo; ver 03.61) — SHADER DICTIONARY

- Opción SHADER DICTIONARY (LOG), OFF por defecto. Por shader de fragmento (hash de su fuente):
  dibujos, píxeles sombreados (prueba de visibilidad de GXM, un contador por shader) e
  instrucciones del programa compilado (cabecera GXP). Cada 10 s: `vita-shader-dict-total` y
  `vita-shader-dict(rank:hash:label:instr:draws/f:kpix/f:cost%)`, coste = píxeles x instrucciones.
  Las fuentes (main()) de los del top van una vez a `ux0:data/tww/vita-shader-dict.txt`.
- Uso: activarla, reiniciar el juego (las fuentes solo se guardan de shaders creados con la opción
  activa) y recorrer zonas. Con eso se escriben los shaders fijos (03.61+) por orden de coste.

## 03.61 (fallida: mismo GPU crash al entrar al mar, con solo 54 shaders) — diccionario con 128 índices

- 03.60 se colgaba la GPU al entrar al mar (título y selección de partida bien). Sospecha: índices
  de visibilidad por encima de lo que admite el hardware (1024; en el mar se superan los ~33 del
  título). Ahora 128 índices como vitaGL, prestados a los shaders que dibujan y devueltos al
  quedar inactivos; sin índice libre el shader se cuenta (dibujos) pero no se mide, con la prueba
  apagada. La prueba se apaga al empezar cada escena y en los clears (en la 03.60 los dibujos que no
  pasan por el diccionario se sumaban al último shader: TexCopyConv_Blit con 5,8 M píxeles).
- Log nuevo: `measured=`, `unmeasured_draws_per_frame=`, `vita-shader-dict-unmeasured(...)`.
- Primeras fuentes (título/selección): ya son cortas (10-40 instrucciones); la niebla por píxel y
  las copias de pantalla (TexCopyConv_Blit 52, Depth_Peek 83) son candidatas.

## Diccionario: lo que dicen los datos (03.60/03.61, título, selección y sea_T)

- Los shaders de material ya son cortos: 10-40 instrucciones USSE (constante + niebla 12; textura x
  color 10; dos etapas + niebla 27; con descarte 39-42). No hay el caso de MH3 (46-175 ciclos con
  TEV entero): un shader fijo ahorra pocas instrucciones por píxel.
- Lo que pesa: píxeles (transparencias con blend: `GX_Shader_e11a933e` 1,7 M px/fotograma en la
  selección; copias de pantalla `TexCopyConv_Blit` 52 instr. a pantalla completa) y la niebla por
  píxel, presente en casi todos (~25 % del coste según la medición de la 02.39).
- La prueba de visibilidad de GXM cuelga la GPU al entrar al mar (con 1024 y con 128 índices):
  descartada.

## 03.62 (probada: sin GPU crash; cierre de CPU en M_Dai por falta de memoria, ver 03.63) — diccionario sin visibilidad

- Sin medir píxeles: dibujos e instrucciones por shader, `vita-shader-dict-draws(...)` ordenado por
  dibujos x instrucciones, y las fuentes en `vita-shader-dict.txt`. Debe entrar al mar sin colgarse.
- Siguiente (propuesta): niebla por vértice (opción, comparar a ojo), copia de pantalla rápida y
  menos píxeles en transparencias grandes.

## Diccionario tras la 03.62 (18 zonas: sea, Hyrule, Hyroom, M_Dai(B), M_DragB, M_NewD2, MajyuE, Siren(B), kindan, kinBOSS, Omori, Obombh, LinkRM, Pdrgsh...)

- 211 shaders volcados: mediana 32 instrucciones, p90 60, máx. 208.
- Dibujos x instrucciones: `a3de12d4` y `1a9240cb` (dos etapas: color constante/vértice x textura +
  niebla, 27-28 instr.) suman ~31 % en 18 zonas; `GX_Shader_a9b11ae1` (con descarte, 42) 9 %.
- Los de ~150 instrucciones (`e1e2228d` Hyroom, `66dc63cc` M_NewD2/kinBOSS/kindan/mar, `f1353664`
  kinBOSS) son materiales nativos con textura indirecta en la ruta entera de punto fijo: la ruta en
  floats de la 02.70/02.93 excluía los materiales nativos.

## 03.63 (probada: ~35 min, 41 zonas incl. Ganon, sin cierres)

- Cierre de la 03.62 en M_Dai: `shader_pack::parse` sin memoria al cargar tarde el banco de la VPK
  (`load_seed`, ~30 MiB más) con el banco ya instalado en la tarjeta. Ya no se carga si el banco
  está instalado o hay caché local.
- FLOAT INDIRECT NATIVE (NEXT START, ON): materiales nativos con textura indirecta en floats
  (~150 -> ~50 instrucciones). Log `vita-float-indirect-native built=`. Comprobar a ojo agua,
  calima/distorsiones (Hyroom, M_NewD2, kindan, kinBOSS, mar). Se compilan shaders nuevos la
  primera vez.

## Diccionario tras la 03.63 (26 zonas)

- Los materiales de ~150 instrucciones han desaparecido (23 programas en la ruta float, máx. ahora
  TexCopyConv_Z16 con 196, 0,9 %). Mediana 32, p90 52.
- `1a9240cb` y `a3de12d4` (27-28 instr., niebla incluida) suman ~38 % de dibujos x instrucciones en
  26 zonas; luego `GX_Shader_971ee5ea` y `670e5152` (24) ~15 %.
- Zonas lentas: kazeB 9,6 fps (GPU 55 ms de espera), MajyuE 11,2, M_NewD2 sala 2 12,5, M_DragB 12,9,
  Siren 13,2.

## 03.64 (problemas: 164 shaders de vértice recompilados, ~34 min; 3 no compilan y no se dibujan) — FOG PER VERTEX

- FOG PER VERTEX (NEXT START, ON): la profundidad de niebla en perspectiva se calcula por vértice y
  se interpola; el píxel solo hace clamp y mezcla (~5 instrucciones menos en casi todos los
  materiales con niebla). Exacta si la niebla es lineal en la profundidad del ojo (GXSetFog con el
  near/far de la cámara). Comparar a ojo el horizonte del mar, suelos grandes y la niebla cercana.

## 03.65 (probada: cierre en Hyroom por memoria, ver 03.66) — FOG PER VERTEX solo en materiales nativos

- 03.64: la línea de niebla en el vértice cambió también los shaders de vértice de la ruta GX
  (lectura de vértices por textura, ~15 KB de Cg): 164 compilaciones de vértice (~2000 s); tres
  (`7d4452587e3f9aef_v` GX Shader 7d957b7e, `37c32d3ebb15c460_v`, `40f5b4dadefbc402_v` GX Shader
  4868714d) agotaron la memoria del compilador o lo colgaron y quedaron sin dibujar (un enemigo
  del Templo del Viento).
- Ahora solo los materiales nativos (World GXM, shaders de vértice pequeños) llevan la niebla por
  vértice; la ruta GX vuelve a sus shaders del banco.

## GPU HW PROFILE con la 03.65 (35 capturas, 11 dic)

| Zona | Reparto del tiempo de fragmentos |
|---|---|
| Mar (sala 20) | cielo 46 % (dibujos sin nombre 32 %), 2D 22 %, actores 19 % (sombras 16 %), post 7 % |
| Caverna del Dragón entrada | actores 52 % (alpha_model 23 %, sombras 27 %), post/maskoff 17 %, mundo 18 % |
| Caverna sala 2 | actores 30 %, mundo 23 %, post 23 %, xlu_bg 17 % |
| Isla del Bosque (Omori) | cielo 43 %, actores 29 %, mundo 16 % |
| Bosque Prohibido (kindan) | cielo 50 %, actores 28 % (alpha_model 16 %), xlu 8 % |
| Hyrule / sala del castillo | post 47-68 %: profundidad de campo (dof) 30-39 % + TexCopyConv Z16 9-13 % |
| Templo del Viento (kaze) | 2D 43 %, actores 24 %, xlu 11 % |

- Candidatos: cielo (sprites/nubes sin nombre), DoF de Hyrule (y su copia Z16 de 196
  instrucciones), `alpha_model`, `post/maskoff`, el 2D del mar y del Templo del Viento, sombras.

## 03.66 (por probar) — cierre por memoria

- 03.65: un shader de vértice GX (`55238c6d2e486e96_v`, Templo del Viento) falló en el
  compilador y se quedó con ~28 MB del heap del juego; al llegar a Hyroom la FIFO de GX no pudo
  crecer de 4 a 8 MB y el juego se cerró. Ahora el compilador deja siempre 24 MB al juego (16 MB
  con poco margen) y la FIFO, si no puede crecer, descarta lo ya procesado en vez de cerrar.
  Log `kept_kb=` en `Compiler returned`.
- Siguen sin dibujarse objetos cuyos shaders de vértice GX no compilan (`37c32d3e`, `55238c6d`,
  y los de la 03.64): pendiente hacer más pequeños esos shaders.

## 03.67 (por probar) — nubes: composición ajustada

- La composición de LOW-RES CLOUDS era el dibujo más caro de las capturas (4,5-5,8 ms por
  fotograma en el mar, Isla del Bosque y Bosque Prohibido). CLOUD COMPOSITE FIT (ON) la limita
  al rectángulo de las nubes y le quita la prueba de alfa. Log `vita-cloud-fit`.

## Qué limita cada zona (log de la 03.65, informes de 10 s)

| Zona | fps | Espera a la GPU / fotograma | Hilo de juego | Hilo GX (worker) | Límite |
|---|---|---|---|---|---|
| Mar | 17 | 1,6-2,9 ms | 47 ms | 50 ms | CPU (los dos hilos) |
| Hyroom (sala del castillo) | 7-10 | ~0 | 73 ms | 132 ms (núcleo 1 al 99 %) | worker: fase `opa` 97 ms con 277 dibujos nativos |
| Hyrule | 16 | 24 ms | 32 ms | 35 ms | GPU (DoF) |
| Templo del Viento (kaze/kazeB) | 9-15 | 20-74 ms | 38-46 ms | 38-46 ms | GPU |
| Isla del Bosque / Bosque Prohibido | 14-17 | 8-12 ms | 38-59 ms | 49-55 ms | mixto |
| Caverna del Dragón sala 2 | 13 | 18-20 ms | 51 ms | 56 ms | GPU |

- En el mar la GPU apenas espera: recortar cielo/2D no subirá allí los fps. Hay que bajar CPU:
  partículas del pintor (10-12 ms), `xlu_bg` (4-5 ms), `opa_p` (5 ms), y el worker.
- Siguiente: worker de Hyroom (fase `opa`, 97 ms), CPU del mar (partículas), DoF de Hyrule.

## 03.67 probada (11 dic): sin ganancia

- Sin GPU HW PROFILE la GPU apenas espera (<1 ms por fotograma) en la Isla del Bosque y el
  Bosque Prohibido: CLOUD COMPOSITE FIT ON/OFF da 20,4/20,5 y 25,4/25,0 fps. Además casi siempre
  cae en pantalla completa (alguna nube detrás de la cámara). Se deja en ON; no rompe nada.
- Bosque Prohibido salas 0-1: no se ve el cielo. Isla del Bosque: sí, muy arriba.
- Cuerdas comprobadas (casa de la abuela): bien. Punto cerrado.

## LISTA ÚNICA DE PENDIENTES (11 dic) — la que manda

Límite actual en todas partes: CPU (hilo del juego o worker GX). Para 30 fps, los dos < 33 ms.

Worker GX:
1. **Fase `opa` del worker** (03.69 por probar): Hyroom 48-63 ms en quads inmediatos
   iluminados (`mDoExt_3DlineMat0_c`, ~1.200 quads con luz por vértice). 03.69 FAST VERTEX
   LIGHTING. Después: formas preparadas (~65 us cada una, 13-17 ms en Hyroom), lotes de clima
   del mar (~14 ms).
2. Bloques de material (uniforms, bind groups): a medias.
3. Sustituir la emulación GX ("GX replacement" de MH3): a medias (escenarios, modelos, 2D y
   partículas ya nativos, pero aún pasan por la FIFO).

Hilo del juego:
4. CPU del cielo (6-7 ms en la fase `sky` del pintor; 03.68 mide por paquete). Saltarlo en
   salas cerradas.
5. Partículas del mar (10-12 ms): productor nativo de JPA.
6. Modelos (`opa`, `opa_bg`, `xlu_bg`, 3-7 ms cada una).
7. Paso variable.

GPU (solo donde limita):
8. DoF de Hyrule a media resolución (y copia Z16).
9. 2D del Templo del Viento.
10. Sombras / `alpha_model` / `maskoff` (Caverna del Dragón).
11. Shaders fijos (poco margen según el diccionario).

Jugable de principio a fin:
12. Objetos invisibles por shaders de vértice GX que no compilan (Templo del Viento).
13. Fotos de la Cámara Luminográfica.
14. Sincronía de cinemáticas.
15. Memoria en sesiones largas.
16. Partida completa.

## 03.68 (por probar) — medir la fase `opa` del worker y la CPU del cielo

- Con CPU PROFILE: `vita-worker-tokens-0.1ms` (tiempo y número por fase de partículas nativas,
  quads inmediatos, lotes de clima y formas preparadas; y formas de más de 1 ms) y
  `vita-worker-prepared-top` (las 8 formas preparadas más lentas: us, vértices, índices, modo,
  fase, si cayeron a GX). El muestreo 1 de 8 por tipo de comando pasa a ser aleatorio.
- `vita-sky-cpu-0.01ms sun lensflare stars clouds`: CPU del juego por paquete del cielo.

## 03.68 probada (11 dic)

- Hyroom `opa`: tokens inmediatos 48-63 ms/fotograma (100-133 tokens, ~1.200 quads iluminados de
  `mDoExt_3DlineMat0_c`), formas preparadas 13-17 ms (200-260). Mar: lotes de clima ~14 ms en
  `particle`, formas de Link ~4 ms. Formas preparadas sueltas de 4-24 ms al entrar en zonas
  (creación de pipelines/texturas, una vez).
- CPU del cielo: nubes 1-2 ms, estrellas hasta 2 ms, sol <0,1 ms.

## 03.69 (por probar) — FAST VERTEX LIGHTING

- Luz por vértice en una pasada por color y ajuste TEV una sola vez por vértice. Probar Hyroom
  ON/OFF: `vita-imm-lit light_ms/tev_ms` y fps. Mirar que las líneas/estatuas se vean igual.

## 03.69 probada (11 dic): Hyroom ON 9,7 fps / OFF 7,3 fps (+33 %)

- Worker 133 -> 100 ms por fotograma; juego 72 ms. Luz 19,1 -> 12,8 ms, ajuste TEV 17,9 -> 9,5
  ms (5.200 vértices iluminados, 2.600 ajustes).

## 03.70 (por probar) — alfa en la misma pasada, redondeo en línea, caché de ajustes TEV

- Hyroom: `vita-imm-lit` light_ms/tev_ms/tev_fits_per_frame y fps (ON vs OFF). Después, si el
  worker baja de ~85 ms, el límite pasa al hilo del juego (72 ms en Hyroom).

## 03.70 probada (11 dic): Hyroom ON 11,0 fps / OFF 7,5-7,9

- Ajuste TEV 9,5 -> 2,2 ms; luz 12,4 ms; worker ~87 ms; juego 72 ms (siguiente límite).

## 03.71 (por probar) — vértices repetidos (luz) y FAST WEATHER QUADS (mar)

- Hyroom: `lit_reused_per_frame`, `light_ms`, fps. Mar con lluvia o tormenta: `vita-weather-fit`
  y fps con FAST WEATHER QUADS ON/OFF. Con CPU PROFILE ON en ambos sitios para tener el
  desglose del hilo del juego (siguiente objetivo en Hyroom).

## 03.71 probada (11-12 dic)

- FAST WEATHER QUADS: el ajuste se reutiliza (1.000 de 1.100) pero no cambia nada (16,2/16,0 fps):
  el coste de la lluvia está en otra parte. Reutilizar la luz de vértices repetidos tampoco bajó
  `light_ms`. CPU PROFILE añade ~12 ms al worker: medir fps siempre sin él.

## OBJETIVO ISLA INITIA (desde 12 dic) — 30 fps en los 5 puntos

Puntos: 1 puente de madera junto a la torre; 2 lo alto de la torre (3 casas y barco); 3 dentro
de la casa más alejada (Omasao); 4 fuera de esa casa; 5 bosque. Referencia 03.71 en README 03.72.
Límite: CPU en los puntos 1, 2, 4 y 5 (juego 65-87 ms, worker 48-88 ms); GPU 13-25 ms salvo el
bosque (36-39 ms) y la casa (espera 12 ms).

Orden de ataque:
1. Hilo del juego, modelos J3D (25-38 ms): 03.72 mide GXCallDisplayList por paso.
2. Hierba (4-15 ms en el juego): 03.72 mide construcción contra llamada.
3. Worker `opa` (dibujos por GX, 249/frame) y Link `opa_p` (fallbacks 203/frame en Initia).
4. Actores (execute 15-20 ms).
5. Bosque en GPU (`opa` 10-11 ms, 2D 6 ms, sombras 4-6 ms).
6. Mapa 2D (`dMap_2DAGBScrDsp_c`, 254 GXBegin por fotograma).

## 03.72 (por probar)

- Medir en Initia, puntos 2 y 4, 30 s con CPU PROFILE ON: `vita-game-lists`, `vita-grass-cpu`.
  Y 30 s con CPU PROFILE OFF para fps (LIST CENSUS OFF: comparar con la 03.71).

## 03.72 probada (12 dic, Initia punto 2)

- LIST CENSUS OFF: 10,7-10,9 fps (03.71: 10,2). Listas de forma: 1.155/fotograma, 11 ms en el hilo
  del juego (6,7 ms buscando forma preparada). Hierba rápida 2,3 ms (el resto del paquete fuera).
- La compilación de perfil instrumentado (`build-vita-gxm-prof`) está rota (zlib duplicado al
  regenerar): arreglarla para tener el perfil por funciones de Initia.

## 03.73 (por probar) — PREPARED LOOKUP CACHE

- Initia puntos 2 y 4: fps ON/OFF (CPU PROFILE OFF) y `vita-prepared-cache` (aciertos casi todos).
  Con CPU PROFILE ON, `vita-game-lists` shape tokens debería bajar de 6,7 ms.

## 03.73-prof (12 dic) — compilación de perfil por funciones rehecha

- `build-vita-gxm-prof2`: copia de la caché de `build-vita-gxm` con `-finstrument-functions`,
  `CMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY` y `-DBUILD_SHARED_LIBS=OFF` (sin esto Aurora
  pide zlib compartido y salen dos reglas para `libz.a`); hay que borrar `ZLIB_CONF_WRITTEN` de la
  caché copiada. Falla solo `examples/simple` (sin ganchos de perfil), las librerías salen bien.
- `build-vita-game-prof` apunta a `build-vita-gxm-prof2`. VPK: `tww-vita-03.73-prof.vpk`, ELF en
  `out/elf-03.73-prof`. Log: líneas `[prof]` cada 20 s por hilo (direcciones + dirección del
  muestreador para el desplazamiento).

## 03.73 probada (12 dic): caché sin ganancia; perfil por funciones de Initia

- Ver README 03.74. Núcleos 2 y 3 ~40 % libres: repartir trabajo del worker es otra vía.

## PLAN "FUERA EL GX" (desde 12 dic)

GPU: puntos 1-4 de la hoja de ruta hechos; sombras (5) a medias. El límite ahora es la CPU.
1. Matrices nativas (03.74).
2. Modelos J3D directos: un token por paquete de material (material preparado + formas +
   matrices + arrays), sin BP/XF/CP intermedios.
3. Estado de material en bloque en el worker (copiar el estado ya resuelto en vez de reaplicar
   ~400 registros por material).
4. Colisión de actores (medir en 03.74).
5. Repartir trabajo del worker en los núcleos libres.

## 03.74 (por probar)

- Initia puntos 2 y 4: NATIVE MATRICES ON/OFF (CPU PROFILE OFF), comprobar que modelos,
  personajes y Link se ven bien (si una matriz va mal, se nota mucho). Con CPU PROFILE ON:
  `vita-collision-cpu`.

## 03.75 (por probar) — 03.74 arreglada (id de token repetido, cierre en el título)

- Mismas pruebas que la 03.74. Al añadir tokens: comprobar los ids en todo `GXAurora.h` (hay
  definiciones al final del fichero, no solo junto a las demás).

## 03.76 (por probar) — NATIVE MATRICES solo en la FIFO en directo

- 03.75 se cerraba en el título: el token acababa dentro de display lists grabadas. Si vuelve a
  cerrarse: apagar NATIVE MATRICES en el menú antes de cargar partida.

## 03.77 (por probar) — NATIVE MATRICES con la lectura del token corregida

- Causa real de los cierres 03.74-03.76: el worker leía los floats del token un byte tarde y se
  comía el primer byte del siguiente.
- Probar: título y carga de partida con NATIVE MATRICES ON; Initia puntos 2 y 4 ON/OFF (CPU PROFILE
  OFF) mirando fps y que Link, NPC, casas y barco se vean bien; con CPU PROFILE ON,
  `vita-native-xf` (written ≈ processed) y `vita-collision-cpu`.

## 03.77 probada (21 dic) — sin cierres, matrices correctas

- NATIVE MATRICES ON/OFF: sin diferencia de tiempo (juego 89-92 ms en ambos), written = processed.
- `CrrPos`: 3,7 ms/imagen (24 llamadas), ~4 % del juego: descartada como prioridad.
- `J3DMatPacket::draw` ~30 ms del hilo del juego. ~520 listas de forma/imagen aún por GX; ~490
  rechazadas como listas de estado nativas por `ARRAYBASE` (rejected_op=10010).
- Worker ~94 ms (juego ~95 ms con perfil): igualados; c2/c3 ~40 % libres.

## 03.78 (por probar) — NATIVE ARRAY LISTS

- Initia punto 2 (torre) y punto 4 (frente a la casa), siempre en ese orden.
- CPU PROFILE OFF: NATIVE ARRAY LISTS ON y OFF en cada punto, fps y que todo se vea bien
  (modelos, Link, NPC, casas, barco; si un array va mal se ven vértices disparados).
- CPU PROFILE ON (ON): `vita-all-native state_rejected` debería caer de ~490 a casi 0,
  `vita-dl-coverage` shape_gx bajar, `vita-native-arrays` decir qué queda; `vita-cpu-packets`
  (J3DMatPacket 81d31c8c), `vita-game-lists`, `vita-worker-0.1ms` bp/cp/xf.

## 03.78 probada (21 dic) — NATIVE ARRAY LISTS correcta, ganancia pequeña

- Ver README 03.79. Lo que queda por GX son listas con geometría (draw 0x98 o >2 KB) que no
  tienen forma preparada: hay que saber de quién son.

## 03.79 (por probar) — censo de las listas con geometría

- Puntos 2 y 4 con CPU PROFILE ON y LIST CENSUS (LOG) ON, ~30 s cada uno: `vita-gx-shapes`
  (archivo/dirección, tipo, primer comando, bytes, llamadas) y `vita-gx-lists` (quién llama).

## 03.79 probada (22 dic) — censo: las listas GX son plantas y sombras simples (README 03.80)

## 03.80 (por probar) — GRASS PALETTE y PLANT BATCH

- Puntos 2 y 4. CPU PROFILE OFF: las dos ON, luego las dos OFF (fps). Mirar hierba, árboles,
  arbustos, flores, sus sombras; cortar hierba y un árbol/arbusto (listas de "cortado").
- CPU PROFILE ON: `vita-palette-batch`, `vita-grass-cpu` (a 0), `vita-cpu-packets` (hierba era
  12,2 ms, flores 2,7, árboles y arbustos ~3,5), `vita-worker-0.1ms` y `vita-worker-count unmerged`.
- Riesgo: el worker puede subir por más cargas de matriz; si es así, medir cada opción aparte.

## 03.80 probada (22 dic) — ver README 03.81: el juego baja 5 ms, el worker limita

## 03.81 (por probar) — FAST PIPELINE LOOKUP y árboles

- Puntos 2 y 4, CPU PROFILE OFF: FAST PIPELINE LOOKUP ON/OFF (GRASS PALETTE y PLANT BATCH en ON).
- CPU PROFILE ON, un tramo con la opción ON y otro OFF: `vita-fast-pipeline us_x10` y `wrong=0`.
- `vita-palette-batch not_understood=0`; si no, `last=`.
- Siguiente: el worker. Etapas por dibujo (uniforms 7 ms, bind_groups 3,6, arrays 3,1) y repartir su
  trabajo con los núcleos 2-3 (~38 % libres): es lo único que puede acercarse a 30 fps.

## 03.81 probada (22 dic) — ver README 03.82: el worker baja 11 ms, vuelve a limitar el juego

## 03.82 (por probar) — FAST LIST CALLS y árboles

- Puntos 2 y 4, CPU PROFILE OFF: FAST LIST CALLS ON/OFF. Mirar `game_run` y `worker_run`.
- CPU PROFILE ON: `vita-fast-lists` (`no_room=0`, `full_resets=0`), `vita-cpu-j3d` (era
  49/24/74/142), `vita-dirty xlu_bg draws` (era ~97) y `lists_per_frame` de las plantas (debe subir).
- Cortar un árbol: tronco cortado y copa, y los árboles de al lado.
- Siguiente: lo que quede de `J3DMatPacket::draw`; sombras simples; repartir el worker en 2-3.

## 03.82 probada (22 dic) — ver README 03.83: +2 fps en los dos puntos, juego 63 ms y worker 65 ms

## 03.83 (por probar) — SLEEPING THREADS y WORKER HELPER

- Puntos 2 y 4, CPU PROFILE OFF: cada opción ON/OFF. `idle_pct c2/c3` (era 37/40) y `worker_run`.
- `vita-worker-helper`: `by_helper` cerca de `jobs`, `wait_us` bajo. Vigilar el sonido.
- Siguiente reparto, en el hilo del juego: grabar por adelantado los `J3DMatPacket` en otro núcleo
  (~22 ms con perfil). Cada paquete no depende del anterior (`resetVcdVatCache` al final), pero
  `prepareDraw` escribe en la forma compartida y las tablas de listas son del hilo del juego: hace
  falta una versión nativa con su propio contexto, que deje al juego lo que no esté ya preparado, y
  comparar sus bytes con los del camino normal al empezar.
- Worker: ~390 formas preparadas a ~50 us. Partirlo por tramos de imagen exige dos estados GX y dos
  grabaciones; antes, abaratar cada dibujo.

## 03.83 probada (22 dic) — ver README 03.84: SLEEPING THREADS +1,3/+0,6 fps, WORKER HELPER sin ganancia

## 03.84 (por probar) — FAST REGISTERS y SKIP MATRIX ARRAYS

- Puntos 2 y 4, CPU PROFILE OFF: cada opción ON/OFF. `worker_run` (era 52 / 59 ms).
- CPU PROFILE ON: `vita-worker-real aurora` (era ~205), `vita-fast-pipeline found` (era ~490),
  `vita-fast-registers kept_back/sent` (`sent=0`).
- Siguiente: el hilo del juego (53 / 60 ms) limitará: grabar los `J3DMatPacket` en otro núcleo.

## 03.84 probada (22 dic) — ver README 03.85: worker −7 ms, limita el juego (53 / 58 ms)

## 03.85 (por probar) — MODELS ON TWO CORES

- Puntos 2 y 4, CPU PROFILE OFF: ON/OFF. `game_run` (era 53 / 57,7 ms).
- `vita-model-recorder`: `wrong=0`; `appended` frente a `taken`; `left_by`; `wait_us` bajo.
- CPU PROFILE ON: `vita-phase` menos `vita-phase-run` = sueño del hilo del juego (~3 ms por imagen).
- Siguiente en el juego: actores (`execute` ~17 ms, `draw_pass` ~18 ms con perfil).

## 03.85 probada (22 dic) — ver README 03.86: MODELS ON TWO CORES +1,2 / +0,8 fps, wrong=0

## 03.86 (por probar) — FAST LIST TABLES y MODEL LISTS WITHOUT OS LOCK

- Puntos 2 y 4, CPU PROFILE OFF: cada opción ON/OFF. `idle_pct c0` (era 5-7) y `game_run` (48 / 54 ms).
- CPU PROFILE ON: `vita-model-recorder left` (era 26-29), `vita-prepared-cache game_misses` (era ~247),
  `vita-os-lock`, `vita-phase` menos `vita-phase-run`.
- Candidatos para el ayudante: hierba, árboles y flores (`d_grass_exec` + `d_grass_draw` + ... ~3 ms),
  que necesitan su propio recorte y pila de matrices.
- El worker (45 / 52 ms) queda a 2-3 ms del juego: el siguiente ahorro tiene que ser en los dos.

## 03.86 probada (22 dic) — ver README 03.87: candado +1,3-1,8 fps, tablas +1 / +0,2 fps

## 03.87 (por probar) — STATIC PLANT BATCHES, y saber si la GPU limita

- Puntos 2 y 4, CPU PROFILE OFF: ON/OFF. `vita-static-plants draws` cerca de `draws_per_frame`.
- Punto 4: RESOLUTION 100 % frente a 50-75 %. Si suben los fps o baja `begin_frame`, limita la GPU.
- Punto 4: un tramo con GPU TIMING.
- CPU PROFILE ON: `vita-worker-0.1ms merged` (era 74), `searched_kb` (era 162), `aurora rest` (139).

## 03.88 (por probar) — cierre de RESOLUTION; medir la GPU en el punto 4

- Cambiar RESOLUTION varias veces seguidas: sin cierre.
- Punto 4 con GPU TIMING a 100 %: qué escena y qué fase cuestan los ~55 ms. Es lo que falta para
  elegir el recorte.
- CPU PROFILE ON: `merged`, `searched_kb`, `aurora rest` con STATIC PLANT BATCHES.

## 03.88 probada (22 dic) — sin cierre al cambiar RESOLUTION; GPU medida en el punto 4

- GPU TIMING a 100 % (cada escena por separado): ~69 ms por imagen, de ellos ~56,5 en la escena
  principal (960x594, ~590 dibujos) y ~1,7 + 3,0 + 0,9 + 1,7 + 1,2 en cinco escenas sin dibujos propios
  (guardar profundidad y copias). Sin medir, ~55 ms por imagen.
- CPU con perfil: juego `execute` 17,8, `draw_pass` 14,1, `painter` 28,2 ms; worker: formas preparadas
  ~18, repetir listas ~14, dibujos GX 5, cuadros ~6. STATIC PLANT BATCHES: `merged` 7,4 → 0,9 ms, 87 de
  87 tandas, 16 registradas.
- Descartar primero una regresión: la tabla de la 03.72 daba 16-25 ms de GPU, pero era una estimación,
  y la 03.80 cambió ~5.650 vértices de hierba ya transformados por ~39.000 con índice de matriz.
  Prueba: GPU TIMING con GRASS PALETTE y PLANT BATCH en OFF.

## Lo que falta frente a MH3 y otros ports (revisado el 22 dic)

Juego: 1) dibujar la imagen N en otro núcleo mientras se calcula la N+1 (MH3 pipelined draw);
2) partículas, hierba y plantas en el ayudante; 3) paso variable; 4) ThinLTO y PGO nueva (la actual es
del 5 dic); 5) búsquedas TLS cortas (fast_tls.c de MH3; quedan ~247 llamadas a emutls en el ELF).
Worker: 1) materiales compilados (no repetir ~62 registros por lista); 2) bloque de vista compartido y
uniforms solo si cambian; 3) no enviar formas fuera de pantalla (culling por forma); 4) partirlo en dos.
GPU: 1) desglose por grupos (GPU PROFILE AUTO); 2) follaje con recorte alfa, sin bajar densidad ni
resolución; 3) escenas vacías y copias; 4) más vértices en CDRAM (~18 % de los dibujos en el punto 4); 5) shaders fijos.
Otros núcleos: sonido nativo (hoy ~22 ms por imagen), reparto y prioridades (KH1).

## 03.89 (por probar) — SKY AFTER GROUND, SOLID BEFORE CUTOUTS, SKIP EMPTY SCENES

- Punto 4 con GPU TIMING: todo ON, y las tres en OFF. `vita-draw-order`: `moved` = `passes`, `ahead`
  (cuántos opacos van antes del cielo) y qué lo corta (`stop_alpha`, `stop_other`).
- fps sin GPU TIMING en los puntos 2 y 4. Ojo: sin medir, `begin_frame` era 1-2 ms en el punto 4: el juego
  (~49 ms) limita antes que la GPU, así que los fps pueden subir poco.
- Imagen: cielo, nubes, sol, horizonte, hierba y calcomanías sobre paredes.
- La copia 0x8920bfc0 (320x240) no se usa, pero cada 8 imágenes se rehace y parte la escena (~8 ms en esa
  imagen): estudiar cómo evitarla.
- Siguiente en GPU: vértices contra píxeles del follaje (GPU HW PROFILE). Siguiente en CPU: hilo del juego.

## 03.89 probada (22 dic) — sin ganancia: dos opciones no actuaban (ver README 03.90)

## 03.90 (por probar) — SKIP DISPLAY COPY, SKIP FINAL DEPTH STORE

- Puntos 2 y 4, por defecto, fps. En el punto 4 debería notarse: ahí limita la GPU.
- Punto 4 con GPU TIMING: todo ON, y solo SKY AFTER GROUND en OFF. Comparar con `vita-cloud-fit
  avg_rect_pct` parecido: el tamaño de las nubes cambia 1-4 ms.
- `vita-scenes-saved`: `spared` = `frames`, `made` = 0, `unstored` > 0. `vita-draw-order`: `moved` = `passes`.
- Imagen: cielo, sol y destello (lee la profundidad), pantallas de carga, fundidos, menús, fotos.
- El punto 2 lo limita el hilo del juego (45,8 ms de CPU).

## 03.90 probada (22 dic) — punto 4 de 17,9 a 19,0 fps; GPU ~6,5 ms menos

## 03.91 (por probar) — SKY AFTER GROUND actúa por primera vez

- `vita-draw-order`: `moved` = `passes`, `no_clear` = 0, `ahead` alto. GPU TIMING ON/OFF en el punto 4.
- Es la primera vez que se ejecuta en consola: mirar cielo, nubes, sol, horizonte, mar.
- Ahora los puntos 2 y 4 los limita el hilo del juego (45 y 48 ms de CPU): pedir CPU PROFILE en los dos.

## 03.91 probada; 03.91-pgo (por probar) — entrenar el perfil

- Con los `pgo-0391-N.stream`: `gcov-tool merge-stream` sobre un directorio nuevo y compilar la 03.92 con él.
  Las zonas sin entrenar pierden el perfil viejo: decidir si se conservan los `.gcda` de los objetos sin cambios.
- Después: solapar cálculo y dibujo del juego (execute 17 ms, draw_pass 14, painter 25 con perfil), y
  materiales resueltos en el worker (2.386 comandos de Aurora por imagen, 14 ms).

## 03.92 (por probar) — perfil PGO nuevo

- Puntos 2 y 4 por defecto. Comparar con la 03.91: 20,1-20,3 y 18,9-19,0 fps; `game_run` 45,4 y 48,8 ms,
  `worker_run` 41 y 44,5 ms.
- Los contadores salen con `sum_max=0` (volcado sin libc): GCC trata como caliente todo lo ejecutado. Probar
  más adelante a escribir el máximo real.

## 03.92 probada (23 dic) — punto 2 ~21 fps, punto 4 ~19,7

## 03.93 (por probar) — DRAW OVERLAP

- Sin probar en consola. Orden: OFF, SERIAL, ON en los puntos 2 y 4.
- `vita-overlap`: `frames` debe ser casi todas; `alone` dice por qué no; `sky_wait_us` y los joins
  tempranos (`free`, `heap`, `model`) son lo que falta por solapar. `heap` puede salir de Link:
  `resetActAnimeUpper` hace `freeAll` al cambiar de animación.
- OFF contra la 03.92: lo que cuesta elegir la copia de `j3dSys` y de la pila de matrices.
- Estimación: hilo del juego a ~33-35 ms; después limita el worker (~42 ms en el punto 4), a ~23-24 fps.

## 03.93 probada (23 dic) — ON deforma modelos; ganancia de ~1-2 fps

## 03.94 (por probar) — copia de las poses

- Imagen con ON en movimiento (Link, gorro, NPC). `vita-overlap-poses`: `wrong` = 0, `full` = 0.
- `painter_us` debería bajar de 30-33 ms a ~20; `models` en `vita-threads-cpu` > 0. Escuchar el sonido.
- Después limita el worker: 38 ms en el punto 2 y 42 en el 4.

## 03.94 probada (23 dic) — ON: +1,5-2,5 fps; hierba cortada, GPU a 150-200 ms por fotograma

## 03.95 (por probar) — datos de la hierba y del painter

- `vita-particle-census` tras varios ataques circulares: si `peak_screens_x100` es alto, es relleno; si no,
  buscar en el shader de esas partículas o en las listas de hierba cortada.
- `vita-overlap-painter-us`: fases con mucho más reloj que CPU.
- Después: aligerar el worker (~39 ms).

## 03.95 probada (23 dic) — peor por las esperas al ayudante de modelos

## 03.96 (por probar)

- `painter_us` debería bajar de 31 a ~22-24 ms. Escuchar el sonido (audio por detrás del painter).
- Hierba con CUT GRASS TEST: si TINY quita los tirones, es relleno; si no los quita y HIDDEN sí, el coste es
  por quad; si ninguno, no son las hojas. Quitar la opción cuando se sepa.

## 03.96 probada (23 dic) — +2,5 fps sobre la 03.95; limita el worker; cortes de sonido

## 03.97 (por probar)

- Sonido con DRAW OVERLAP ON (`vita-audio`). Ataques circulares: sin fotogramas de 150-250 ms.
- Siguiente: worker, 39 y 42,5 ms. Con CPU PROFILE en los dos puntos, y pensar en resolver el estado de cada
  material una vez (5,5 comandos de Aurora y 31 de BP por dibujo en `opa`) o repartirlo.

## Tras la 03.98

- Comprobar en el log `vita-audio-cuts` (cuts/stale/dsp_late a 0 con SOUND BUFFER 40 MS) y si la latencia molesta.
- Ver cuánto ahorra LIGHT QUADS con CUT GRASS LEAVES en FULL; si basta, FULL podría ser el valor por defecto.
- Worker: sigue siendo el límite (~39,5 ms en el punto 2, ~40,7 en el 4; objetivo 33). Datos de CPU PROFILE en el log de la 03.97.

## Tras la 03.99

- `vita-offscreen-shapes`: cuántas formas se saltan en los puntos 2 y 4 y cuánto baja `worker_run` (~41 ms).
- Si se saltan pocas, seguir con el coste por dibujo: en `opa`, ~15-17 ms para ~255-295 dibujos.
- El hilo del juego (~41 ms de CPU) limita justo después: aligerar los dos a la vez.

## Tras la 04.00

- Con `vita-samples-*` elegir qué reescribir en el worker y en el hilo del juego (los dos a ~39-40 ms; objetivo 33).
- Candidatos: buscar el pipeline sin rellenar ni comparar la configuración entera (~250 veces por fotograma,
  ~10 us cada una con el perfil activado), uniformes (~4,7 ms), grupos de texturas (~3,1 ms).

## Tras la 04.01

- `painter_us` (28 ms) debería bajar, y con él `2003` del hilo del juego. Vigilar `vita-audio-cuts`.
- El fotograma del juego es painter + ~15 ms (cámara, HUD, pasada de dibujo): para 33 ms, painter a ~18.
- El hilo del juego, mientras espera, podría hacer parte del trabajo del ayudante de modelos.
- Worker, siguientes: grupos de texturas (clave de 176 bytes + XXH3 por dibujo), despacho, pipeline.

## Tras la 04.02

- `vita-memos`: `short` mucho mayor que `made`, `found` que `new`, y `wrong` = 0. En `vita-samples-worker`,
  `replay` (3,8 ms) y `pipe_*` (2,6 ms) deberían bajar.
- Worker, siguientes: despacho (3,6), XF (3), grupos de texturas (2,8), inmediatos (2,7), uniformes (4,3).
- Juego: queda la espera a que el painter salga del cielo (~7,5 ms).

## Balance de Isla Initia (23 dic, con el log de la 04.01)

- DRAW OVERLAP pasa a ON por defecto desde la próxima versión (pedido del usuario; sin fallos vistos desde la 03.94).
- Puntos 2 y 4: 44-47 ms por imagen. Worker 41-44 ms. Juego: painter ~26,5 de reloj (17-18 de CPU) + ~18.
- GPU sin medir desde la 03.91 (~56 ms con GPU TIMING, que la infla). Hoy no se la espera, así que cabe en
  ~44 ms, pero no consta que quepa en 33. Medirla otra vez antes de dar por hecho el objetivo.
- Después de Initia: propuesta, repetir STUDY TOUR con la versión actual y seguir por el mar.

## Tras la 04.03

- Enemigo que no se ve: saber cuál y dónde. Ver si `e7887ac7f5df65c8_v` compila y si queda algún `vita-shader-failed`.
- `block_mb` debería ser ~30. Vigilar `free_user_kb` y los destinos de dibujo en el mar (el bloque se queda).
- DRAW OVERLAP durante los eventos (Isla del Dragón: 19 fps sin él).
- GPU: ~47 ms con GPU TIMING en Initia; la escena principal, ~40.
- Zonas más lentas del tour: Isla del Dragón 19, mar de la Fortaleza 23, Hyrule 23, Bosque Kolog 24 (espera a la GPU).

## Tras la 04.04

- Stalfos en `kaze` sala 0: entero, y sin `vita-shader-failed` ni `vita-shader-deferred`. `shader_gx` = 0.
- Repasar otros objetos invisibles: mismo motivo probable (un GX que nadie usa rompía el compilador).

## 04.04 probada (23 dic, log ee340f28)

- Stalfos arreglado. `kaze` 28,4-29,8 fps. Kalle Demos 28-29,8 (bajón a 23,7: worker 29 ms, ~300 cuadros).
- Gohma 23,6-29,7: los bajones son GPU (6-13 ms de espera), con 950-1.500 partículas grandes a la vez.
- Castillo de Hyrule: fuera, GPU (15-19 ms de espera, 25,5 fps). Dentro (`Hyroom`), CPU: worker 30-47 ms, procesos
  `bd` (MO2, 7-10 ms) y `c0` (TN, 5-10); hasta 14-19 fps en un evento con Link 18-30 ms. Los eventos van sin DRAW OVERLAP.

## Tras la 04.05

- Intro de Molgera e Hyrule exterior con NATIVE SMOKE / NATIVE DEPTH FILTER: `vita-native-smoke`, `gx` y `why`.
- PGO: 24 avisos en `command_processor.cpp` (handle_bp, handle_draw, replay_material, handle_prepared_shape...): sus
  contadores son de la 03.91 y ya no encajan. Entrenar otra vez puede bajar el worker en todas las zonas.

## Cierre del port (lista del 23 dic, tras la 04.05)

Objetivo Initia, puntos 2 y 4: de ~42,5 a 33 ms por imagen.
- Worker (~40 ms): replay 4,6-4,8, despacho 3,9-4,2, uniformes 3,8, XF 2,8-3,2, bind 2,7-2,9, inmediatos 2,7, preparados 2,5,
  cuadros 1,9+1,1, bp 2-2,2. Perfil PGO nuevo; juntar dibujos nativos; no repetir uniformes iguales.
- Juego (~34 ms de CPU, 6-7 de ellos esperando al painter): recorte del draw pass (`1007`), 5b, Link (`a9`), 145.
- CPU: DRAW OVERLAP en eventos; Hyroom (`bd`, `c0`, Link en eventos); repartir más trabajo con el ayudante de modelos.
- GPU: ~47 ms con GPU TIMING en Initia (la infla). Medirla otra vez sin ella. Hyrule exterior, humo de Molgera, Gohma.
- Funciones: cámara luminográfica (foto y reconocimiento): `pc_gph_capture_ready` rellena de gris y
  `pc_efb_peek_argb` devuelve siempre 0xffffffff, así que ningún motivo se reconoce. Hace falta leer del GPU
  la copia de la foto y la zona del obturador con su alfa (`dSnap_packet::PcJudgePixels`). `lib/gfx/efb_ram_copy.cpp`
  ya sabe leer texturas.
- Repaso: sincronía de cinemáticas, partida completa, memoria en sesiones largas, limpiar opciones del menú.

## Tras la 04.06

- Medir el perfil PGO en Initia, puntos 2 y 4 (04.05: 23,4-23,7 y 22,8-23,8 fps; worker 39,6-40,8 ms).
- Probar las fotos (`vita-photo`): blanco y negro, color, y un encargo de verdad (Lenzo o las figuras).

## Tras la 04.07

- Medir HIDE ACTORS BEHIND SCENERY (ON/OFF) en los tres puntos de Initia; vigilar personajes que desaparezcan estando a la vista.
- Fotos: encargo del buzón (motivo 01: más de 2000 píxeles y proporción mayor de 0,25).
- Por qué el alfa no llega a la copia en 04.06 (puede afectar a otros efectos que lean el alfa del EFB).
- El perfil PGO no da más: el worker baja solo con menos trabajo.

## Tras la 04.08

- Fotos: hecho (04.07). Queda compilar el programa de la copia Z24X8 antes de la primera foto (2,6 s de parón, una vez).
- Medir los tres puntos de Initia, Taura y el mar: DEFER SKINNED VERTICES ON/OFF donde esté el barco; `rays` y `us` de `vita-hidden-actors`.

## Tras la 04.09

- Intro y ataques de Molgera, escenas de Gohma: LOW-RES MIST WITH BLUR ON/OFF (`vita-mist`, `begin_frame`).
- Sesión larga por los jefes: que no salga `vita-shader-compiler-broken`; bichos de Molgera y gancho visibles.
- Escudo espejo: `a9:5` de `vita-overlap-processes` a ~0 con DEFER SKINNED VERTICES.
- Molgera, actor `dc`: 13 ms de CPU por imagen en combate.
- Gohma, última parte: 26-43 ms de GPU sin desenfoque ni partículas grandes; causa sin mirar.

## Tras la 04.10

- Probar el estado guardado: misma zona, otra zona, en el barco, dentro de una mazmorra, tras reiniciar, y con Medli o Makar de compañeros.
- Humo de Molgera: `vita-native-smoke` con `gx=0` y `particle_toon` más bajo en painter y worker.
- FPS pendientes: interior de Hyrule, mar, sala de lava de Dragon Roost, Puppet Ganon y Ganondorf (falta log), final de Gohma (GPU).

## Tras la 04.11

- `kenroom` con llamas: NATIVE FIRE ON/OFF (`vita-native-fire`, `begin_frame`). También la historia de Ganondorf con fuego de Taura.
- Puppet Ganon y Ganondorf por teletransporte.
- Cuerdas (`vita-gx-tev`): sala de lava y puentes de Initia, en nativo.
- Molgera: actor `dc`, 13-17 ms de CPU por imagen; falta saber en qué (los `Move()` de sus colisiones ya salen antes de tiempo).

## Tras la 04.12

- `Hyroom` con enemigos: `vita-native-lines` (`gx=0`), worker por debajo de 30 ms. Después manda el juego: `bd` (Moblins) 15 ms, `c0` (Darknuts) 9.
- Vídeo del castillo con enemigos: es un evento, sin DRAW OVERLAP.

## Tras el log f0ad4366 (04.12)

- 04.13 por confirmar: Puppet Ganon con bumerán sin pantalla negra (`overdue_tasks=0`), y `us` de `vita-native-lines`.
- Castillo con enemigos despiertos: casi siempre 25-29,5 fps, bajadas a 17,7-21. Tras las líneas quedan los uniformes y
  replay del worker (36-43 ms) y los Moblins (8-10 ms) y Darknuts (7-8 ms) del juego.
- Puppet Ganon: grupo `sky` (150-219 dibujos por imagen, 14-18 ms de worker); intro con 28-30 ms de GPU.
- Vídeos: sin DRAW OVERLAP (kenroom 21,8-24 fps con 23-28 ms de GPU).
- Forest Haven: el proceso `76:5` obliga a esperar unos 14 ms por imagen.
- Guardar y cargar estado: confirmado por el usuario.

# Lista completa (23 dic, tras el log 77c3b7c3 de la 04.13)

Hecho y confirmado: Puppet Ganon (3 formas) y Ganondorf sin pantalla negra; guardar y cargar estado.

**Zonas**
1. Puppet Ganon: REFLECTIONS ONCE (04.14) por medir. Forma 1 14,6-23,8 fps con tramos a 8-10; forma 2 22-29; forma 3 19-23.
   Vídeo de entrada 17,3 fps (GPU 29 ms, sin reflejos: otra causa); vídeo entre formas 9 fps (reflejo).
2. Ganondorf (`GTower`): vídeo de entrada 18-24 fps y final 15,7-27, GPU 16-37 ms; pelea 18,6-21,7 (worker 30-36,
   GPU 8-20). La niebla (`drawCloudShadow`) son 1.125 cuadros por imagen y 6 ms de worker; ondas del agua (`dPa_ripplePcallBack`)
   ~65 dibujos por GX en la pelea. Falta GPU TIMING para repartir la GPU entre niebla y cascada (`opa_p`).
   Último vídeo: ~4.000 cuadros de partículas al empezar, juego 38-45 ms.
3. Castillo con enemigos: LINE GROUPS por medir; `bd` y `c0` en el juego; uniformes y replay en el worker.
4. Castillo con inventario completo: NATIVE FIRE (04.11) sin probar. Lo mismo la historia de Ganondorf con fuego.
5. Sala de lava de Dragon Roost (cuerdas `mDoExt_3DlineMat1_c`), Forest Haven (`76:5`), mar, Initia puntos 2 y 4,
   Hyrule exterior, Molgera (`dc`), final de Gohma (GPU), kenroom en eventos (GPU).

**CPU / juego**: DRAW OVERLAP en eventos; actores caros (`bd`, `c0`, `dc`, `76:5`).
**Worker**: uniformes, replay, despacho, bind; ondas y cuerdas en nativo.
**GPU**: niebla y agua de GTower, entrada de GanonK, llamas, humo.
**Fallos**: barril a la Fortaleza y torre desincronizados; espuma del mar rayada; parón del primer revelado de fotos (Z24X8).
**Cierre**: memoria en sesiones largas, partida completa sin trucos, limpiar el menú.

## Tras la 04.15

- Vídeos: `alone` sin eventos (tercer número a ~0), fps y `vita-events` (`extra_ticks`, `max_debt_ms`, `lost_ms`). Vigilar cierres o piezas mal dibujadas.
- Fuego: `changes_before` y `after`. La historia de Ganondorf es GPU: queda el relleno (18 pantallas de llamas).
- `GTower`: escena principal, 29-35 ms de GPU (cascada, agua); `alpha0` de la niebla.
- `A_mori`: 19-22 fps en eventos por GPU (20-26 ms de espera).
- Vídeo de entrada de Puppet Ganon: 17,6 fps con 29 ms de espera a la GPU.
- Castillo con enemigos: sigue sin medir LINE GROUPS.
