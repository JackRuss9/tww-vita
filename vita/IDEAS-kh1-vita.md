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
