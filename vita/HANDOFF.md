# Retomar el proyecto (pausa tras la 03.77, 14-12-2026)

Este documento basta para continuar en otra sesión sin el historial de la conversación.
Detalle de cada versión: `README.md` (una sección por versión, al final). Pendientes y
resultados de pruebas: `PENDING.md` (la "LISTA ÚNICA DE PENDIENTES" y las secciones por versión).

## Dónde estamos

- Última versión: **03.77** (commit "03.77: NATIVE MATRICES token parse fixed"), rama
  `vita/switchwaker`. **Sin probar** en la consola.
- 03.74-03.76 se colgaban o cerraban con NATIVE MATRICES en ON. Causa real (arreglada en la 03.77):
  el worker leía los floats del token `GX_LOAD_AURORA_NATIVE_XF` en `pos + 7` en vez de `pos + 6`
  y se comía el 0x50 del token siguiente. Con la opción en OFF el juego era jugable.
- Pruebas pendientes de la 03.77 (ver `PENDING.md`): título y carga de partida con NATIVE MATRICES ON;
  Initia puntos 2 y 4 ON/OFF con CPU PROFILE OFF (fps y que los modelos se vean bien); con
  CPU PROFILE ON, `vita-native-xf` (written ≈ processed) y `vita-collision-cpu`.

## Objetivo actual: Isla Initia a 30 fps

Puntos de prueba fijos:
1. Puente de madera junto a la torre de observación.
2. Lo alto de la torre (3 casas y el barco pirata a la vista).
3. Dentro de la casa más alejada.
4. Fuera de esa casa.
5. El bosque.

Referencia 03.71 (CPU PROFILE OFF):

| Punto | fps | Hilo de juego | Worker GX |
|---|---|---|---|
| 1 | 13.8 | 65 ms | 48 ms |
| 2 | 10.2 | 86 ms | 85 ms |
| 3 | 26 | — | — (la GPU espera 12 ms) |
| 4 | 10.7 | 83 ms | 74 ms |
| 5 | 9-14 | — | — (GPU 36-39 ms) |

Fuera del bosque la GPU va a 13-25 ms. **El cuello de botella es la CPU**, en los dos hilos.

Perfil por funciones (compilación instrumentada 03.73-prof, Initia):
- **Hilo de juego:**
  - Execute de actores: 35 % (`dBgS_Acch::CrrPos` 14 %).
  - Painter: 39 % (J3D DrawBuffer 20 %, J3DMatPacket 13 %, drawFast 10.5 %).
- **Worker:**

  | Función | Peso |
  |---|---|
  | handle_bp + handle_xf | 21 % |
  | handle_prepared_shape | 18 % |
  | vita_native_quads | 17 % |
  | handle_draw_unmerged | 14 % |
  | replay_material | 12 % |
  | resolve_sampled_textures | 9 % |

- Los núcleos c2 y c3 están ~40 % libres.

## Plan "FUERA EL GX" (siguiente trabajo)

1. Matrices nativas: hecho en 03.74-03.77 (falta confirmar en la consola).
2. Modelos J3D directos: un token por paquete de material, en vez de los comandos GX que el
   juego escribe y el worker vuelve a interpretar.
3. Estado de material en bloque en el worker: copiar el estado ya resuelto en vez de reaplicar
   ~400 registros por material.
4. Colisión de actores (`CrrPos`): decidir con los datos de `vita-collision-cpu`.
5. Repartir trabajo del worker en los núcleos libres (c2/c3).

Del plan de GPU, los puntos 1-4 están hechos y el 5 (sombras) a medias.

## Ideas pendientes de otros ports

Ver `vita/IDEAS-kh1-vita.md` (16-12-2026): qué hace kh1-vita que nosotros no, y en qué orden probarlo.

## Normas del proyecto

- Responder siempre en español. Versiones en formato ##.## (`TWW_VITA_GAME_VERSION` en
  `vita/probe/CMakeLists.txt`).
- Cada mejora tiene su opción en el menú y contadores en el log. Se valida con logs, no solo
  con fps. Los fps se miden con CPU PROFILE OFF (añade ~12 ms al worker).
- Varias mejoras independientes por versión están bien, cada una con su opción.
- La resolución solo se baja si el cambio es imperceptible.
- En cada versión:
  1. Añadir una sección al final de `README.md` y actualizar `PENDING.md`.
  2. Registrar el parche nuevo en la línea 117 de `README.md` (parches de SwitchWaker) o en la
     119 (parches de aurora).
  3. Decir exactamente qué hay que probar.
- **Nunca** subir a GitHub las imágenes de `vita/livearea/` ni el banco de shaders
  (`cache.pack`, `glsl.index`).
- Al añadir tokens Aurora, revisar todos los ids de `include/dolphin/gx/GXAurora.h`: hay
  definiciones al final del fichero (0x39 NATIVE_QUAD, 0x3C NATIVE_PARTICLES,
  0x3D NATIVE_IMMEDIATE, 0x3E NATIVE_XF).

## Reconstruir el entorno

Repositorios base y sus commits:

| Directorio | Origen | Commit base |
|---|---|---|
| `sw` | https://github.com/centollOS/SwitchWaker | `c764d6d703497d8a02fbc55189607b75a49786ef` |
| `mh3-wii` (se usa `aurora-main`) | https://github.com/Grarak/mh3-wii | `e31cf58f77b3b03c405d3622fc2d539e6744ebf6` |
| `aurora-up` | https://github.com/encounter/aurora | `3227d76c60e1e782ca576610bce61c9e7744d8be` |

`snapshot-03.77/` guarda el **estado exacto** de los tres árboles de trabajo en la 03.77, incluidos
los ficheros nuevos. Son equivalentes a aplicar todos los parches de `vita/patches/` en orden, y
son la forma rápida y segura de volver a este punto:

```sh
git -C sw         checkout c764d6d7 && git -C sw         apply "$TWW/vita/snapshot-03.77/switchwaker-full.diff"
git -C mh3-wii    checkout e31cf58  && git -C mh3-wii    apply "$TWW/vita/snapshot-03.77/mh3-aurora-main-full.diff"
git -C aurora-up  checkout 3227d76c && git -C aurora-up  apply "$TWW/vita/snapshot-03.77/aurora-up-full.diff"
tar -C "$HOME_DIR" -xJf "$TWW/vita/snapshot-03.77/pgo-data.tar.xz"   # da pgo-data/{game,gxm}
```

Los tres diffs se comprobaron con `git apply --check` sobre checkouts limpios de esos commits.

Otras piezas (todas en `/home/claude` en la sesión original):

- **VitaSDK** de octubre o noviembre de 2026 en `/opt/vitasdk`. Hace falta GNU ld con soporte de
  `__sce_headroom`.
- **`shark/`:** prefijo con VitaShaRK, SceShaccCgExt y stubs de taiHEN.
- **`stubs/`:** assets de SwitchWaker.
- **`fmt/`, `depsrc/zlib`.**
- **`sw/ref/recompcore`:** se baja con `bash sw/native/tools/fetch_recompcore.sh`.
- **`shader-bank/`:** NO está en GitHub, por norma. Si se pierde, el juego vuelve a compilar los
  shaders en la consola y los guarda: la primera partida va a tirones.
- **`vita/livearea/`:** imágenes locales, fuera de GitHub. El usuario las tiene.
- **`vita-parse-core`:** https://github.com/xyzz/vita-parse-core. Lee los volcados `.psp2dmp`:

  ```sh
  python3 main.py <core> out/elf-XX.YY/switchwaker-vita
  ```

### Configurar y compilar

La línea de configuración completa de `build-vita-gxm` está en la sección
"Build the game VPK" de `README.md`. En la sesión original, `CMAKE_C_FLAGS` y `CMAKE_CXX_FLAGS`
eran:

```
-fno-short-enums -fprofile-use=<pgo-data>/gxm -fprofile-prefix-path=<build-vita-gxm>
-fprofile-partial-training -fno-profile-values -fno-vpt -Wno-missing-profile
-Wno-coverage-mismatch -fprofile-correction
```

Valores de la caché de `build-vita-game`:

```
TWW_SWITCHWAKER_DIR=sw  TWW_AURORA_DIR=aurora-up  TWW_GXM_AURORA_DIR=mh3-wii/aurora-main
TWW_GXM_BUILD_DIR=build-vita-gxm  TWW_SWITCHWAKER_ASSETS=stubs  TWW_VITASHARK_PREFIX=shark
TWW_FMT_INCLUDE_DIR=fmt/include  TWW_RECOMPCORE_DIR=sw/ref/recompcore
TWW_ZLIB_INCLUDE_DIR=depsrc/zlib;build-vita-gxm/_deps/zlib-build
TWW_SDL_INCLUDE_DIR=build-vita-gxm/_deps/sdl-src/include;build-vita-gxm/_deps/sdl-build/include;build-vita-gxm/_deps/sdl-build/include-config-release
TWW_VITA_PGO=use  TWW_VITA_PGO_DIR=pgo-data/game  TWW_VITA_PROFILE=OFF
TWW_VITA_SHADER_BANK_DIR=shader-bank  TWW_VITA_LIVEAREA_DIR=tww-vita/vita/livearea
TWW_BUILD_GAME_OBJECTS=ON  TWW_BUILD_RUNTIME_DVD=ON
```

Compilación habitual:

```sh
export VITASDK=/opt/vitasdk PATH=/opt/vitasdk/bin:$PATH
cmake --build build-vita-gxm -j2        # termina con un error "collect2" de examples/simple, que no importa
cmake --build build-vita-game --target switchwaker-vita.vpk -j2   # ejecutar dos veces
```

Salida: el VPK se copia a `out/tww-vita-XX.YY.vpk`, y `switchwaker-vita` y `.velf` a
`out/elf-XX.YY/` (para leer volcados).

### Parches nuevos (procedimiento)

1. Copiar los ficheros "antes" a `/tmp/pXXX/a/<ruta>` y los "después" a `/tmp/pXXX/b/<ruta>`.
2. Generar el parche:

   ```sh
   diff -ruN a b | sed -E 's#^diff -ruN? a/(\S+) b/(\S+)#diff --git a/\1 b/\2#; s#^(---|\+\+\+) ([ab]/\S+)\t.*#\1 \2#'
   ```

3. Comprobarlo con `git apply --check -R` en `mh3-wii/aurora-main` (aurora) o en `sw` (juego).

### Compilación de perfil por funciones (opcional, ~30 min)

- **Lado GXM:** `build-vita-gxm-prof2`, copia de la caché de `build-vita-gxm`.
  - Quitar `CMAKE_C(XX)_FLAGS`, `CMAKE_TRY_COMPILE_TARGET_TYPE` y `ZLIB_CONF_WRITTEN`.
  - Configurar con `-finstrument-functions` (más las listas de exclusión),
    `-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY` y `-DBUILD_SHARED_LIBS=OFF`.
- **Lado juego:** `build-vita-game-prof` con
  `TWW_GXM_BUILD_DIR=build-vita-gxm-prof2`.
- **Lectura:** el log trae informes `[prof]` cada 20 s por hilo. Se simbolizan con
  `vita/tools`; desplazamiento = dirección del sampler en tiempo de ejecución − símbolo
  `sampler` del ELF.

## Formato del token Aurora en la FIFO

`[0x50 GX_LOAD_AURORA][sub u16 BE][datos]`. En `process()` (`lib/gx/command_processor.cpp`), `pos`
ya apunta después del byte 0x50.

NATIVE_XF:

```
[0x50][0x003E][dirección XF u16 BE][count u16 BE][count floats en orden del host]
```

Los floats empiezan en `pos + 6`.

Los lectores de display lists del lado del juego solo conocen comandos GX, así que los tokens
nativos no deben ir dentro de listas grabadas (`fifo::in_display_list()`).
