# Ideas de kh1-vita para cuando retomemos TWW (nota del 16-12-2026)

Origen: comparación de esta rama (03.77) con https://github.com/ShayVD/kh1-vita, hecha en otra
conversación leyendo el código, sin compilar ni ejecutar nada. Comprobado aquí: existen
`host/ovr/overrides.tsv` (14 funciones sustituidas) y `host/vita/fastcmp.c`.
Nada de esto está empezado. TWW sigue en pausa; antes van Dragon Quest IX y Chrono Trigger.

## Lo que ya tenemos igual o mejor que ellos
- Hilos por tarea (juego / traducción GX / envío a GPU) y el núcleo 3 con CapUnlocker.
- Geometría residente en la GPU y modelos con esqueleto por el camino nativo.
- Copias del EFB conservadas, sombras en su propio destino, sin vaciados al final del frame.
- Banco de shaders, log asíncrono y relojes al máximo.
- Cada mejora con su opción en el menú y contadores en el log.
- PGO y STUDY TOUR automático: ellos no los tienen.

## Ideas a probar, por orden

### 1. Primero lo que alivia a los dos hilos a la vez
En lo alto de la torre, el juego (86 ms) y el worker (85 ms) van igualados. kh1-vita comprobó varias
veces que recortar un solo hilo solo convierte ese tiempo en espera: por ejemplo, 91 ms menos de
grabación cada 2 s y los fps sin moverse.
- Lo primero sería terminar "Modelos J3D directos" (el plan "FUERA EL GX" de HANDOFF.md): el juego
  deja de escribir comandos GX y el worker deja de releerlos.
- kh1-vita dibuja así sus modelos, que nunca pasan por la cola de comandos.

### 2. Sustituir funciones calientes del juego por versiones a mano (NEON)
Así lo hace kh1-vita:
- Una tabla `overrides.tsv` con la función, su bit en una máscara y el fichero.
- La función original sigue compilada con otro nombre, así que cada sustitución se apaga por
  separado (`neon=MÁSCARA`).
- Un test en PC compara la versión nueva con la original usando llamadas grabadas de una partida real.

Para TWW encaja con la norma de opción en el menú más contadores: una máscara en el menú y un contador
de llamadas por sustitución. Candidatas:
- `dBgS_Acch::CrrPos`: según la comparación, 14 % del hilo del juego (unos 12 ms de 86 en la torre).
  **Hay que confirmarlo con nuestro perfil por funciones** (HANDOFF, "Compilación de perfil").
- Las matrices de J3D y `PSMTXConcat` (Aurora: `lib/dolphin/mtx/mtx.c`, escalar), si salen en el perfil.
- Referencias en mh3-wii (de donde viene Aurora): `runtime/src/mtx.cpp`, `g3d_calc_world.cpp` y
  `ground_hit.cpp`, que ya tienen versiones NEON.

### 3. NEON en el worker
Ahora no hay ni una línea de NEON en el proyecto. Puntos calientes medidos:
- Iluminación por vértice: 12,4 ms en Hyroom.
- Quads nativos: 17 % del worker.
- Registros BP/XF: 21 % del worker.

### 4. `memcmp` de 16 bytes por pasada
Es un cambio pequeño: un A/B rápido. Se engancha con `-Wl,--wrap=memcmp`; ver
`kh1-vita/host/vita/fastcmp.c` y su test `tests/host/fastcmp_test.c`.
- El memcmp de newlib compara palabra a palabra con bucle, y el worker compara mucho estado de
  material.
- Ellos no midieron la ganancia; el port de Tenkaichi 3 midió memcmp en un 6 % de su hilo de dibujo.

## Lo que no nos sirve
- **Su "gametime"** (mantener la velocidad del juego cuando bajan los fps): funciona porque KH1
  multiplica casi todo por los vblanks transcurridos. TWW usa paso fijo; las demos ya se cubrieron en
  la 02.62.
- **Sus arreglos de vitaGL:** nosotros usamos GXM directamente.

## Resultado de probar la técnica en Dragon Quest IX (v033, 16-12-2026)
En DQ9 se sustituyeron por versiones nativas cinco funciones de matemáticas (división, raíz y
vectores) que aparecían en el perfil.
- Se comprobaron en PC contra las originales: 0 diferencias en 10 millones de llamadas.
- **Ganancia medida en la consola: ninguna.** El log contó unas 40 divisiones y 20 normalizaciones
  por fotograma: aparecer en el perfil no significa pesar.

Conclusión para TWW: la técnica funciona y el método de prueba es bueno, pero solo hay que aplicarla
a funciones que pesen de verdad en el perfil por funciones, como CrrPos si se confirma su 14 %.
Y antes, lo que alivie a los dos hilos a la vez.

## Revisión del 21-12-2026: kh1-vita v0.4.5 (18-12) y Demon's Souls

kh1-vita sacó la v0.4.5 (desarrollo 0.4.1-0.4.44): la vista más pesada de Destiny Islands ya va a
30 fps con ~10 % de GPU libre. Lo aplicable a TWW, por orden de interés:

1. **Reparto de núcleos:** el hilo que graba los comandos de GPU va al núcleo 3 con prioridad alta y
   el mezclador de sonido baja a los núcleos 1-2 (`recprio`, `sndcore`). Su worker dejó de esperar al
   grabador. En TWW: comprobar dónde están el render thread, el audio y el log asíncrono, y si el
   render thread sufre expulsiones (c2/c3 están ~40 % libres, pero eso no dice si llega tarde).
2. **Recordar resultados caros cuando las entradas se repiten exactas:** orden de P3 memorizado
   (`rap3memo`), coeficientes de proyección de las matrices calculados una vez por cámara
   (`rbfoldctx`), P0 memorizado. Clave = entradas completas comparadas byte a byte, nunca por
   dirección. En TWW: el estado de material/forma que se repite entre fotogramas (ya hay cachés)
   y la carga de matrices de forma con la misma cámara.
3. **Prefetch en bucles calientes:** leer por adelantado las esquinas de las celdas (122 → 78 ms por
   2 s) y el plegado de matrices (-34 % por operación). En TWW: recorrido de paquetes J3D en el
   painter y el análisis de registros del worker (`handle_bp`/`handle_xf`).
4. **Búsqueda por hash en vez de recorrer la tabla:** su caché de paletas dejó de recorrer 256
   huecos. En TWW: `resolve_sampled_textures` (9 % del worker) y la búsqueda de TLUT/texobj.
5. **Método:** cada cambio con modo 0 (viejo), 1 (nuevo, por defecto) y 2 (calcula los dos y
   compara, ejecutando uno); repetición en PC que comprueba imágenes idénticas fotograma a
   fotograma. Advierten no sumar tiempos de hilos que se solapan: medir el camino crítico.

Demon's Souls (PS3) para Vita, de irxd: solo hay vídeos (30 fps estables en las primeras zonas,
salida prevista el año que viene). No hay código publicado.

## Revisión del 21-12-2026: Oblivion y Skyrim para Vita

**Oblivion — Ultimate Vita Edition** (github.com/patrickrasmussen1996/Oblivion-Ultimate-Vita-Edition, v0.0.3):
motor reconstruido (TES4Decomp/Viblivion) a ARMv7 con vitaGL/GXM. El repo solo tiene documentación,
sin código. Del devlog del 19-12:
- Método de medida: OFF → ON → ON → OFF en la misma escena; un cambio solo entra si ahorra ≥ 5 ms
  por fotograma sin cambio visible.
- Juntar un pase de luces dentro del pase de iluminación: −8,3 ms y 92 draws menos por fotograma.
  Fusionar más luces fue más lento (−3,7 ms): fusionar más no siempre es más rápido.
- Personajes invisibles actualizados cada 4 fotogramas: −7,7 a −9 ms (cambia la lógica del juego;
  en TWW sería tocar la ejecución de actores, con riesgo de gameplay).

**OpenSK-Vita** (github.com/j-w-i/OpenSK-Vita): motor nuevo para la Vita con SceGxm directo que
carga los datos de Skyrim. No es código de Skyrim, pero `HARDWARE_CONSTRAINTS.md` tiene
microbenchmarks medidos en una Vita real (444/222/222/166 MHz) que aplican a TWW:
- CPU por draw: ~0,45 µs solo el draw, ~1,7 µs con `setUniformData`, ~1,0 µs copiando un bloque
  de uniformes; cambio de textura o de programa ~2,5 µs. ~1.100 draws ≈ 1,1-1,9 ms de CPU.
- Alpha test (discard) a pantalla completa cuesta como el blending (~0,45-0,49 ms por capa, ~16× un
  opaco). Los opacos se pueden dibujar en cualquier orden (HSR).
- Half precision no es más rápida en el fragment shader.
- Sin mipmaps, minificar 4× cuesta ~6-8× más; texturas y vertex buffers en CDRAM (en RAM principal
  +31 % en vértices, +67 % en texturas).
- Cada escena (render target) cuesta ~0,5 ms; guardar y recargar profundidad entre escenas
  ~1,1-2,5 ms: minimizar escenas y no guardar profundidad.
- `sceKernelDelayThread(1)` duerme ~400 µs: no dormir para esperas cortas. lwmutex 0,29 µs frente a
  11,4 µs de un mutex SceUID.
- memcpy en RAM cacheada ~600 MB/s (1 MiB): los ~650 KB de listas que copia TWW por imagen son
  ~1,1 ms solo de copia.
- Latencia de memoria: L1 ~9 ns, L2 ~56 ns, DRAM ~250 ns: estructuras compactas.
