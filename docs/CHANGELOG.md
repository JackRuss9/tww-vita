# Changelog

Versions are builds tested on a console; the commits have the details of each. Dates are of 2026.

## 04 (December): bosses, castle, cutscenes

- **04.27** SHADER NOTICE: the shaders left to compile, in the lower left corner while something on the screen waits for them. The
  quick ones go first, and SHADERS ON TWO CORES lets the compiler use what the third core leaves idle. In a first run of 49
  minutes, 63 of the 287 programs (vertex programs of the characters) took three quarters of the 24 minutes of compiling.
  Released as **v0.9 beta**, with 4368 shaders compiled. Measured on a card without any: 59 quick ones left to compile in 20
  minutes, none of the slow ones.
- **04.26** Fixed: on a card without compiled shaders the port closed at start-up, because the shader compiler took its memory
  before the game had its own. A message says so if the shader compiler is missing or the disc is another one. LiveArea pictures
  of our own for the public build. Measured: it starts, and 287 programs compiled without a failure.
- **04.25** SHORT SHADERS: the programs of the scenery and the characters without the arithmetic that changes nothing. Until the
  console has compiled each short one, which it does behind everything else, the one from before draws. Ropes with a texture and
  Kalle Demos' tentacles leave as groups, each vertex lit once.
  Measured: the usual material of the scenery from 28 to 11-18 instructions; Kalle Demos from 22-29 to 26-30 fps.
- **04.24** Aiming with the gyroscope, and SwitchWaker's own options in the menu: CONTROLS and GAME OPTIONS. NINTENDO GALLERY COMPLETE cheat.
  FAST ANIMATIONS: over half of an enemy's time was its skeleton. Kalle Demos' tentacles share their colour set-ups.
  Measured: a Darknut's skeleton from 5.5 to 2.8 ms and a Moblin's from 5.7 to 4.2; the castle with enemies from 22-25 to 26-30 fps.
- **04.23** Ganondorf's fight. STENCIL SHADOWS: the volume of each real shadow runs no program and is not cleared; four of them close to
  the camera took ~20 ms of GPU. MIST IN ONE PASS: the mist was drawn twice. FAST COLLISION: every ray and wall check went over 256
  places and all the triangles near; for enemies and everything that walks. NATIVE ROPES: ropes, chains and Kalle Demos' tentacles.
  The water of the last scene (2456 particles) shares its colour set-ups. ADVANCED SETTINGS shows about 35 rows instead of 170; the
  others need `developer.txt`. Measured: the first phase of Ganondorf from 20 to 22 fps, the second from 20 to 24. Colour set-ups were
  not what the water of the last scene costs.
- **04.22** The disc can have any name: the only `.ciso` in `ux0:data/tww/` or, with several, `tww.ciso`. If there is none to open,
  a message says so instead of closing. A start without a disc no longer changes the core layout of the next one.
- **04.21** Sea foam: the detail level of displaced textures comes from the coordinates before the displacement, as on the
  GameCube (INDIRECT DETAIL LEVEL). The last rows of the picture, under the telescope's frame, are black. The ship's wake in one
  draw (SHIP WAKE IN ONE DRAW). Fixed: a block of rain or mist could reach the worker cut in two, and a frame lost draws (seen in
  logs since 04.12-04.15). None seen on a console yet.
- **04.20** SKY WITHOUT WAITING: the actors no longer wait in each frame until the sky is drawn (3-4 ms at sea, 7 on a night of
  stars). Measured: the wait went from 7.2 to 1.7 ms and the night cutscene of the Forsaken Fortress from 23 to 26.5 fps.
- **04.19** The hero's red, blue and purple clothes with two tones, tunic and shirt, measured on Four Swords Adventures' artwork.
  Transparent texels of compressed textures keep their colour (CUTOUT TEXTURE COLOURS), the likely cause of the grid in the sea's
  foam. The line under the telescope's frame, again: rows of the picture were drawn below its viewport. None seen on a console yet.
- **04.18** START also skips the legend of a new game. The hero's clothes in red, blue and purple.
- **04.17** START skips a cutscene. LINK CLOTHES cheat, ADVANCED CHEATS submenu. Cutscenes run the logic once a picture instead of
  twice; Link's animations and the Great Deku Tree no longer wait for other threads; faster sand in Molgera's arena; particles and
  smoke grouped better. Not measured yet.
- **04.16** Particles cut to the visible part of their texture. Sorted flames reach the worker in blocks. SHOW FPS off by default.
- **04.15** Drawing on another core in cutscenes too. Cutscenes keep time with the sound. Flames sorted by texture, faster mist and
  ripples.
- **04.14** Puppet Ganon's reflection drawn once per part.
- **04.13** Fixed: black screen in the Puppet Ganon fight, from the boomerang's trail. Hair and strings drawn in groups.
- **04.12** Hair and strings as native strips.
- **04.11** Native fire. Fixed: crash on entering Puppet Ganon's room.
- **04.10** Save states. Short settings menu. Companions no longer appear in the Jalhalla and Molgera fights.
- **04.09** Mist at low resolution under the motion blur. Memory reserve for the shader compiler; fixes invisible enemies in Molgera's
  room.
- **04.07-04.08** Actors behind scenery are not drawn. Picto Box subjects are recognised.
- **04.06** Picto Box photos. New compiler profile.
- **04.05** Native smoke and depth filter.
- **04.04** Fixed: invisible Stalfos in the Wind Temple.
- **04.00-04.03** Sampling profiler; audio leaves the painter's core; more memory for the compiler.

## 03 (December): leaving GX

- **03.93-03.98** DRAW OVERLAP: the game computes a frame while another core draws the previous one. Sound without cuts. LIGHT QUADS.
- **03.87-03.92** Sky after the ground, fewer passes and copies, static plant batches. New compiler profile.
- **03.80-03.86** Ten matrices a draw for plants, faster lists, pipelines and registers, models on two cores, sleeping threads.
- **03.73-03.78** Native matrices and state lists.
- **03.55-03.72** Shadows cut to their footprint, fog per vertex, faster vertex lighting.
- **03.38-03.51** Immediate quads, fog, lighting and several combiner stages in native quads. Asynchronous log.
- **03.11-03.36** Native HUD, materials, particles and weather.
- **03.00-03.08** Teleport, study tour, half-size clouds, stars and lava in one draw.

## 02 (late November, December): every place reachable

- **02.92-02.99** Cheats menu, GPU counters, new compiler profile.
- **02.69-02.91** Prepared models and materials, tracked texture writes, particles joined.
- **02.36-02.68** Half-precision shaders, cheaper fog and alpha tests, cutscenes by the clock. Fixed: warp jars and Picto Box.
- **02.00-02.35** Room geometry kept in GPU memory, prepared materials, longer sessions.

## 01 (November): first steps

- **01.60-01.99** Sound, 16:9, background shader compilation, button icons, the GX worker's own core, first compiler profile.
- **01.42-01.59** Clocks, settings menu, resolution, GX on a second core, grass in one draw per room.
- **01.36-01.41** First quest, saves, minimap.
- **01.15-01.35** Start-up, disc, first frame, title and file select.

Before that the repository held a different port, over the Super Mario Sunshine PC port, up to finishing Outset Island on PC. It is
still in the history, up to commit `9c38a48`.
