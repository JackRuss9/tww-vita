# Pruebas de SwitchWaker en PS Vita

Los resultados corresponden a pruebas en una PS Vita real. El [historial de
integración](README.md) recoge los cambios y el contexto de cada versión. Las
referencias a `boot(…).log` identifican registros de prueba locales. Para los
ensayos de rendimiento se usan fotogramas presentados divididos por el tiempo
del tramo medido. Cada comparación indica su propia escena y configuración.

## Arranque y primeras partidas

| Prueba | Resultado observado |
|---|---|
| GXM básico | Se vieron los triángulos de color y los cuatro rectángulos. Al rectángulo rojo le faltaron algunos píxeles en la esquina superior izquierda. |
| Texturas de título | Tras varias ejecuciones en verde, una prueba dibujó el logo y la proa del barco. Otra mostró el logo grande y nítido sobre bandas verdes. Una ejecución posterior acabó en un cierre. |
| CISO, DVD, mando y arranque de SwitchWaker | [Sonda 01.15 y pruebas de arranque 01.16–01.35](README.md#build-the-game-vpk). La secuencia registró los bloqueos de GX y audio, el primer fotograma, el título y la llegada al selector de archivo. |
| Título y entrada de nombre | El título con fondo 3D se bloqueaba cerca del destello. Con el destello desactivado se llegó a «Press Start» y al selector de archivo. El primer intento de crear a Link terminó al confirmar el nombre. |
| Introducción y control de Link | La primera ejecución que completó la introducción quedó en negro. En pruebas posteriores se vio a Abril y se llegó a controlar a Link y la cámara. [Cambios desde 01.36](README.md#0136-frame-lifetime-during-the-first-quest). |
| Guardado, minimapa y agua | Se confirmó el guardado en la tarjeta virtual y, más adelante, la imagen del minimapa. La repetición del salto al agua no reprodujo el cierre anterior. [Guardado](README.md#0137-fast-start-and-persistent-saves) y [minimapa](README.md#0140-displayed-fps-and-minimap-mask). |
| Color de los personajes y ropajes | Se observó un brillo excesivo en Abril y la abuela. Una sesión llegó a obtener los ropajes antes de cerrarse. [Corrección del sombreado toon](README.md#0142-clocks-toon-shading-float-tev-and-a-resolution-setting). |

El historial de integración conserva también los resultados por versión de
[medidas de resolución y perfilado 01.45–01.74](README.md#0145-resolution-measurements-icon-trace-and-a-profiling-build)
y los [ensayos 01.75–01.99](README.md#0175) de shaders, CPU, GPU, EFB y PGO.

## Comparaciones recientes

| VPK | Cambio y escenario | Resultado en Vita | Log |
|---|---|---|---|
| 01.99 | FIFO limitado a 4 MiB, Fortaleza Abandonada exterior (`MajyuE`, sala 0) | La sesión cargó el exterior, guardó y mantuvo el FIFO en 4 MiB en los tramos de juego registrados. La transición del barco que falló en 01.98 queda por repetir. | `boot(20261128-164058).log` |
| 02.00 | Geometría residente, `MajyuE` al 100 % | 6,17 → 6,25 FPS. 20 dibujos residentes por fotograma. Las copias de atributos bajaron de 366 a 105 KiB por fotograma. | `boot(20261128-171856).log` |
| 02.01 | Reutilización de enlaces de materiales, `MajyuE` al 100 %, perfilado activo | 5,95 → 6,04 FPS. Se reutilizó el 89 % de los grupos medidos y su preparación pasó de 2,9 a 2,5 ms por fotograma. | `boot(20261128-172715).log` |
| 02.02 | Reutilización de texturas estáticas, `MajyuE` al 100 % | 5,88 → 5,91 FPS. Cero reutilizaciones durante la comparación. En toda la sesión, se registraron 122 en tres de las 110 ventanas con la opción activa. | `boot(20261128-175635).log` |
| 02.03 | Lectura asíncrona de profundidad, `MajyuE` al 100 % | Se completaron las 124 lecturas solicitadas durante la sesión. En el tramo A/B no hubo lecturas de profundidad, por lo que queda pendiente medir su impacto en FPS. | `boot(20261128-183333).log` |
| 02.04 | Geometría preparada en RAM, `MajyuE` al 100 % | 7,17 → 6,74 FPS. 20 dibujos preparados por fotograma. Bajó el tiempo muestreado en dibujos GX agrupados y subió la espera por buffers. | `boot(20261128-190246).log` |
| 02.05 | RAM → CDRAM → RAM, `MajyuE` al 100 % | 6,04 → 6,42 → 6,08 FPS. CDRAM cubrió los 20 dibujos preparados por fotograma en la comparación. La ganancia varió en el resto de la sesión. | `boot(20261128-191710).log` |
| 02.06 | Cuarto buffer de dibujo, `MajyuE` al 100 % | 6,42 → 6,49 → 6,41 FPS. Se usó el cuarto buffer 16–17 veces por ventana ON. Las esperas de staging siguieron en torno a 77–86 ms por fotograma con ON. | `boot(20261128-192555).log`. `boot_old.log` es otra sesión 02.06. |
| 02.07 | Devolución temprana de buffers con el cuarto buffer activado | `MajyuE` 6,56 → 6,23 → 6,32 FPS. Windfall 10,19 → 10,12 → 10,00 FPS. La ruta se ejecutó en casi todos los fotogramas ON. Sin mejora repetible en esos ensayos. | `boot(20261128-203130).log` |
| 02.08 | Geometría preparada en Windfall (`sea`, sala 11, 100 %) | 9,00 → 8,87 → 9,22 FPS. 27 dibujos de CDRAM y cinco listas enviadas a la ruta GX normal por fotograma. Sin mejora repetible en ese ensayo. | `boot(20261128-211050).log` |
| 02.09 | Límite de dos sombras proyectadas | VPK compilada. La prueba FULL frente a LIMIT 2 queda pendiente. | — |
| 02.10 | Materiales J3D preparados, Windfall al 100 % | El menú activó la opción, pero no hubo materiales preparados, descartes ni ahorro de FIFO. Los FPS no miden el efecto de la ruta nueva. | `boot(20261128-214133).log` |
| 02.11 | Carga de materiales J3D parcheados y bloqueados | VPK compilada. Pendiente verificar la cobertura y el tiempo del hilo GX en Windfall. | — |
| 02.12 | Dibujo GXM directo de fondos opacos compatibles en Windfall | 16,00 frente a 15,18 FPS y 13,93 frente a 13,43 FPS (ON frente a OFF final). 28 y 27 dibujos nativos por fotograma, respectivamente. | `boot(20261129-092143).log` |
| 02.13 | Ampliación de GXM directo en Windfall | El VPK salió sin memoria ampliada y falló al reservar los 128 MiB de MEM1. | `boot(20261129-113941).log` |
| 02.14 | Memoria ampliada restaurada. BACKGROUNDS frente a COMBINED, Windfall al 100 % | MEM1 se reservó correctamente. COMBINED pasó de 27 a 34 dibujos directos por fotograma. El hilo GX se mantuvo en unos 91 ms y no se observó mejora de FPS. | `boot(20261129-115251).log` |
| 02.19 | Agrupar copias EFB, Windfall al 100 % | 13,71 FPS con OFF y 13,82 con ON en ventanas comparables. Ningún par llegó a agruparse. | `boot(20261129-123047).log` |

## 02.10 en detalle

Windfall, `sea` sala 11. Resolución al 100 %, GX THREAD en FULL, CPU PROFILE
desactivado y geometría preparada en CDRAM. Se mantuvieron 27 dibujos
preparados desde CDRAM por fotograma durante los tramos comparados. Se
excluyó la primera ventana tras cada cambio porque podía incluir tiempo
del menú o de ambos modos.

| Tramo | Ventanas | Fotogramas presentados | Tiempo | FPS | Escenas GXM y copias de textura por fotograma |
|---|---:|---:|---:|---:|---:|
| OFF inicial | 3 | 284 | 30,139 s | 9,42 | De 22 escenas y 9 copias a 16 y 6 |
| ON | 3 | 416 | 30,133 s | 13,81 | De 14,7 escenas y 5,3 copias a 14 y 5 |
| OFF final | 3 | 425 | 30,107 s | 14,12 | En las dos primeras ventanas, 14 escenas y 5 copias. En la tercera, 16,6 y 6,3 |

Las dos últimas ventanas ON y las dos primeras ventanas completas del OFF
final comparten la misma carga registrada de 14 escenas y cinco copias
por fotograma. Dieron **14,00 y 14,30 FPS**, respectivamente.
Las cuatro ventanas con ON informaron `packets=0`, `fallback=0`,
`reg_ops=0`, `saved_fifo_bytes=0` y `cached=0`.

El código de la 02.10 conecta la carga compartida y la implementación base
de `J3DMaterial::load`. `J3DPatchedMaterial::load` y
`J3DLockedMaterial::load` todavía llaman directamente a la lista GX. Esa
omisión puede explicar la falta de cobertura. La 02.11 incorpora ambas
rutas y añade un contador por tipo de carga para comprobarlo en hardware.

## 02.12 en detalle

Windfall, 100 %, GX THREAD FULL, compilación en segundo plano y geometría
preparada en CDRAM. Se excluyeron las ventanas de cambio, las de compilación
y la primera ventana con todos los shaders listos cuando todavía arrastraba
una caída de rendimiento. Los valores se calculan con fotogramas presentados
y el tiempo real registrado.

| Punto | OFF inicial (3 ventanas) | ON estable (4 ventanas) | OFF final (3 ventanas) | Dibujos GXM directos por fotograma |
|---|---:|---:|---:|---:|
| 1 | 13,97 FPS | 16,00 FPS | 15,18 FPS | 28 |
| 2 | 12,25 FPS | 13,93 FPS | 13,43 FPS | 27 |

Tomando el OFF final como referencia, el aumento observado es del 5,4 % y
del 3,7 %. Los OFF iniciales fueron más lentos, así que la estimación es
orientativa. En ON estable no hubo sustituciones por shader pendiente en
estos tramos. En ambos puntos quedaron 13 y 12 listas candidatas por
fotograma, respectivamente, en GX por el estado del dibujo.

Después de las comparaciones, el jugador mantuvo la opción activada y
recorrió Windfall. Reportó hasta unos 28 FPS en interiores. La mejor ventana
interior registrada fue 24,89 FPS de media en unos 10 s, con cero dibujos
GXM directos. El jugador también obtuvo la vela y navegó a Dragon Roost
Island. El log recoge las cargas de `sea/Room12.arc`, `sea/Room13.arc` y
`Oship.arc`, dos guardados y la carga de `Vtact.arc` cerca del final.
El modo experimental no emitió dibujos nativos en el recorrido marítimo.
La sesión registró 58 compilaciones completadas con éxito (30 de vértice
y 28 de fragmento). Entre ellas, tres shaders de vértice del modo directo
aparecieron en las activaciones A/B/A. Durante la navegación hubo
compilaciones GX de vértice que tardaron hasta 32,4 s.

### Validación del banco de shaders de la 02.12

La captura de la Vita contiene 1.210 programas GXP en `cache.pack` y
1.053 entradas en `glsl.index`. Las 58 compilaciones del log de Windfall
y la travesía aparecen en el paquete con su hash de fuente indexado,
incluidos los tres shaders de vértice de GXM directo de Windfall. Se
comprobaron la integridad del ZIP y las referencias del índice. Queda
pendiente reproducir la ruta en Vita con el banco instalado desde cero.

## 02.14 en detalle

Windfall, resolución al 100 %, GX THREAD FULL y CORE LAYOUT CLASSIC por el
arranque de recuperación de la 02.13. La comparación usa ventanas completas
con 18 escenas GXM y siete copias de textura por fotograma. Se omite la
primera ventana tras cada cambio y el tramo final BACKGROUNDS porque la
carga registrada pasó a 16–16,5 escenas y 6–6,2 copias.

| Modo | Ventanas | Presentados | Tiempo | FPS | Hilo GX por fotograma | Dibujos GXM directos por fotograma |
|---|---:|---:|---:|---:|---:|---:|
| BACKGROUNDS | 2 | 188 | 20,159 s | 9,33 | 91,2 ms | 27 |
| COMBINED | 3 | 267 | 30,201 s | 8,84 | 91,4 ms | 34 |

COMBINED registró siete dibujos adicionales y 25 reutilizaciones de
enlaces de textura y sampler por fotograma. Las listas que siguieron
por GX fueron 12 y 17 por fotograma, respectivamente, todas por el modo
de mezcla. El retorno por shaders pendientes fue cero en ambos tramos.
El resultado valida la cobertura adicional, con el tiempo del hilo GX
prácticamente igual.

## 02.19 en detalle

Windfall, 100 %, sombras FULL, GX THREAD FULL, CORE LAYOUT MH3 y
WINDFALL GXM DIRECT en COMBINED. Las ventanas completas comparables
registraron 14 escenas GXM, cinco copias de textura y 33 dibujos nativos
por fotograma. Se excluyó la ventana que contiene la activación del
interruptor. Tras el retorno a OFF, la carga bajó a 12 escenas y cuatro
copias y corresponde a otro tramo.

| Modo | Ventanas | Presentados | Tiempo | FPS | Hilo GX | Pares agrupados |
|---|---:|---:|---:|---:|---:|---:|
| OFF inicial | 3 | 412 | 30,042 s | 13,71 | 71,5 ms | 0 |
| ON | 4 | 554 | 40,101 s | 13,82 | 71,2 ms | 0 |

El ensayo verificó el interruptor. El contador a cero indica que en
esas ventanas no se ejecutó la ruta de agrupación.

## Próxima prueba de cobertura del render

Completar la preparación de una clase de geometría en el juego entero
permite evaluar un salto mayor que ampliar una sola escena. El primer
alcance son los modelos J3D opacos rígidos, incluidos fondos de sala y
objetos del escenario. La preparación debe estar ligada a la vida de
sus recursos. Cada grupo de dibujo compatible debe disponer de
vértices nativos e índices residentes y rendir por GXM en el orden
original. La prueba conserva iluminación, matrices y materiales
dinámicos. Las listas incompatibles conservan la ruta GX y registran
su motivo de exclusión.

La prueba cubre el punto 1 para esa clase de modelos y amplía el punto 3
a distintas zonas. La preparación de materiales del punto 2 sigue siendo
una fase aparte. Para medir esta versión usar la misma base de render
con la ruta experimental activa o desactivada. Repetir recorridos
equivalentes en Outset, Windfall, Dragon Roost y un interior, con shaders
calientes, resolución al 100 %, distancia y hierba al 100 % y sombras
FULL. Comparar FPS presentados, tiempos por fotograma, cobertura real
de dibujos, memoria residente y fallos visuales durante las transiciones.

Para registrar una prueba nueva, apunta la versión, escena, configuración
fija, ventanas comparadas, cobertura, resultado visual y log de origen.
Si falta alguna comprobación, indícala en la entrada de esa versión.
