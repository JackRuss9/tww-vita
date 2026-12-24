# Settings and cheats

- [Opening the menus](#opening-the-menus)
- [Settings](#settings)
- [Cheats](#cheats)
- [Skipping cutscenes](#skipping-cutscenes)
- [Save states](#save-states)
- [Advanced settings](#advanced-settings)

## Opening the menus

| Hold and press | Opens |
|---|---|
| **D-pad right + Square** | Settings |
| **D-pad left + Circle** | Cheats |

| Button | In a menu |
|---|---|
| D-pad up / down | choose a row |
| L / R | a page up or down |
| Cross or D-pad right | next value |
| D-pad left | previous value |
| Circle | back, or close |

The game does not see the buttons while a menu is open, and goes on running behind it. Changes are saved
at once. Rows marked **NEXT START** take effect when the game starts again.

## Settings

| Setting | Values | Default | |
|---|---|---|---|
| SHOW FPS | ON, OFF | OFF | Frame rate and render size on the screen. |
| RESOLUTION | 37, 50, 62, 75, 87, 100%, AUTO | 100% | Render size; 100% is the Vita's 960x544. AUTO lowers it when the GPU falls behind. |
| SCREEN (NEXT START) | 16:9, 4:3 | 16:9 | 16:9 widens the camera and moves the HUD to the edges. |
| CONTROLS | | | Aiming with the gyroscope or the right stick, inverted axes (below). |
| GAME OPTIONS | | | SwitchWaker's quality-of-life options (below). |
| ADVANCED SETTINGS | | | Picture, sound and the newest techniques (below). |

They are kept in `ux0:data/tww/settings.txt`. Delete the file to go back to the defaults.

### Controls

The aiming options work in every first-person view: bow, hookshot, grappling hook, boomerang, telescope, Picto Box and looking around.

| Setting | Values | Default | |
|---|---|---|---|
| AIM WITH GYROSCOPE | ON, OFF | OFF | Turning the console turns the view, on top of the stick. |
| AIM WITH RIGHT STICK | ON, OFF | OFF | The right stick aims too. In the telescope and the Picto Box its up and down stay as the zoom. |
| GYROSCOPE SENSITIVITY | 50 to 300% | 100% | At 100% the view turns as much as the console. |
| INVERT CAMERA LEFT/RIGHT, UP/DOWN | ON, OFF | OFF | The right stick when it moves the camera. |
| INVERT STICK AIM UP/DOWN | ON, OFF | OFF | On: stick up looks up. The gyroscope is not affected. |

### Game options

They come from SwitchWaker, which took most of them from [BetterWW](https://github.com/WideBoner/betterww) and
[wwrando](https://github.com/LagoLunatic/wwrando). All off is the original game. They change at once and none writes to the saved game,
except that the sail sets the wind as the Wind's Requiem does.

| Setting | What it does |
|---|---|
| CAMERA SHAKE | Quakes, hits and explosions shake the camera, as on the GameCube. |
| FAST BALLAD OF GALES | The warp starts without waiting for the boat to rise. |
| FAST BLOCK PUSHING | Blocks move in 12 frames instead of 20. |
| FAST CLIMBING AND CRAWLING | Also ladders, vines, ledges and the camera of conversations. |
| FAST GRAPPLING HOOK | Faster throw and grip. |
| FAST ROLL | |
| FIX BUGS OF THE ORIGINAL | Morths falling for ever, the Stalfos that cannot be killed after a Light Arrow and others. |
| FREE BOAT (NO STORY LIMITS) | The whole sea from the start. Places can be reached before the story expects it. |
| FULL SEA CHART | The chart shows every sector. |
| HEAT HAZE | The air wobbles over lava and fire, as on the GameCube. Costs GPU. |
| INSTANT TEXT (HOLD CIRCLE) | Text appears whole; holding Circle skips it. |
| NEW GAME WITHOUT THE LEGEND | |
| NO SONG REPLAYS | Link does not conduct the song again after you play it. |
| SAIL | ORIGINAL, WIND BEHIND (the wind follows the boat), SWIFT (and twice the speed, as in the HD version) or BRISK (and brakes harder). |
| TINGLE CHESTS WITH ANY BOMB | No Tingle Tuner needed. |
| TURN WHILE SWINGING | The left stick turns Link on a rope. |

## Cheats

| Cheat | |
|---|---|
| CLOCK SPEED | Time passes 1, 10 or 60 times as fast. |
| FAVOURABLE WIND | The wind blows from behind while you sail. |
| INFINITE HEALTH | |
| INFINITE MAGIC AND AMMO | |
| LINK CLOTHES | HERO GREEN, HERO RED, HERO BLUE, HERO PURPLE: the hero's tunic, in colours close to those of Four Swords Adventures. START OF GAME: the blue shirt Link begins with. GAME: the ones the story says. Only the look changes; it is not saved in your game. |
| STOP THE CLOCK | The hour does not change. |
| TIME OF DAY | Jumps to the chosen hour. |
| WEATHER | Sun, clouds, light rain, rain, storm or thunder; GAME leaves it to the game. |
| ADVANCED CHEATS | The ones below. |

**ADVANCED CHEATS** can spoil a saved game:

| Cheat | |
|---|---|
| ALL WIND WAKER SONGS | The baton and its six songs. |
| FULL INVENTORY (ALL UPGRADES) | Every item and upgrade. |
| PUPPET GANON AND GANONDORF FLAG | The story flag of the final fights. Needed to teleport to them; it also changes other scenes to how they are late in the story. |
| TELEPORT | Choose a place with left and right and press Cross or Square: towns, dungeons, bosses. |

They are kept in `ux0:data/tww/cheats.txt`.

- The advanced ones write to your game. **Save on another file before trying them.**
- With the complete Triforce, Hyrule Castle is as it is late in the story: no enemies in the hall and flames
  in the throne room. Without FULL INVENTORY you meet the castle of the first visit.
- Teleporting skips what the story does on the way, so characters or doors may be missing.

## Skipping cutscenes

Press **START** during a cutscene. A box asks: **Cross** skips it, **Circle** goes back to it. The scene does not stop
meanwhile, and the box closes by itself after eight seconds.

Nothing is jumped over: the game runs the cutscene as fast as it can on a black screen, so the items, the story and
the place you end up in are the ones it leaves. A long one takes some seconds. It stops at a change of area; if another cutscene
follows there, press START again. It works in the ones driven by a script (the large ones) and in the legend of a new game, not in short events such as
opening a chest. It can be turned off in ADVANCED SETTINGS, SKIP VIDEOS WITH START.

## Save states

| Hold and press | |
|---|---|
| **D-pad up + R** | Save the state |
| **D-pad down + L** | Load the state |

A message on the screen says what happened (STATE SAVED, LOADING STATE...).

It is not a copy of the memory, as in an emulator. It keeps the whole of the game's progress (items, chests,
switches, beaten enemies, story), the place, and Link's and the boat's position. Loading takes you back
there through the game's own scene change, so:

- enemies in the middle of a fight, puzzles in motion and conversations start again;
- it survives closing the game: it is a file, `ux0:data/tww/state.bin`, and the one before it is kept as
  `state.bak`;
- there is one state. It is separate from the game's own three save files, which work as usual.

Neither works (**NOT POSSIBLE NOW**) in cutscenes and conversations, menus, minigames, scene changes and
when Link is out of health. The shortcuts can be turned off in ADVANCED SETTINGS, SAVE STATE.

## Advanced settings

Most of them are there to compare the picture and the speed with and without a technique, and can be left
alone: the defaults are the best values measured. **(LOG)** rows only add data to the log, and several lower the
frame rate. If something looks wrong, turning rows off one at a time tells which technique is at fault; that is a
very useful thing to put in a bug report.

| Setting | Default | What it does |
|---|---|---|
| AUDIO (NEXT START) | ON | Sound on or off. |
| AUTO MIPMAPS (NEXT START) | OFF | Generates mipmaps for large sky textures. Off: it did not pay. |
| CORE LAYOUT (NEXT START) | MH3 | How threads are spread over the cores: MH3 (the game and the GX worker have a core each) or CLASSIC. |
| CUT GRASS LEAVES | FULL | Leaves flying off cut grass: FULL, LIMITED, TINY or HIDDEN. |
| CUTOUT TEXTURE COLOURS (NEXT START) | ON | With CMPR AS DXT1: textures with transparent texels go as DXT5, which keeps the colour under the transparency. Twice the memory for those textures. |
| CUTSCENES IN REAL TIME | ON | Scripted cutscenes advance with the clock, not with the frames drawn. |
| DRAW DISTANCE | 100% | Distance at which objects stop being drawn, in percent of the original. |
| DRAW OVERLAP | ON | The game computes a frame while another core draws the previous one. SERIAL uses the thread without overlapping (for tests). |
| EFB COPY FILTER | OFF | The GameCube's vertical filter on full-screen copies (6.9 instead of 2.7 ms of GPU). |
| EVENTS IN REAL TIME | ON | A cutscene that owes a whole frame runs its logic once more without drawing it, so the picture stays with the sound. |
| EXTRA DRAW BUFFER | OFF | A fourth draw buffer. Off: no gain. |
| FAST ANIMATIONS | ON | The skin of a character multiplies each joint once, and turns of 0 degrees are left out. |
| FAST COLLISION | ON | Questions to the collision world look only at the objects in it, and triangles out of reach are left out before any arithmetic. |
| FOG (NEXT START) | FAST | Fog precision: FULL, FAST or OFF. |
| GRASS DENSITY | 100% | Percentage of grass drawn. 100% is the original. |
| HIDE ACTORS BEHIND SCENERY | ON | Objects behind walls are not drawn. Never Link, enemies or anything near. |
| LOW-RES CLOUDS | ON | Sky cloud sprites at half size. |
| LOW-RES FIRE | OFF | Fire at half size. Off: it changes the picture. |
| LOW-RES MIST | ON | Mist at a quarter size, as it has no detail. |
| LOW-RES MIST WITH BLUR | ON | The same while the motion blur is on. |
| MIST IN ONE PASS | ON | Low-resolution mist draws its colour and its coverage together instead of drawing every sprite twice. |
| MODELS ON TWO CORES | ON | A second core prepares the model packets from the end of the list. |
| NATIVE ROPES | ON | Ropes, chains and tentacles with several combiner stages as native quads. |
| PICTO BOX PHOTOS | ON | Real photos in the Picto Box, recognised by the people who ask for them. |
| REAL SHADOWS | FULL | Shadows with the shape of the character: FULL, LIMIT 2 (two at most) or OFF (round shadows only). |
| SAVE STATE (UP+R / DOWN+L) | ON | Enables the two save-state shortcuts. |
| SHADER NOTICE | ON | Counts the shaders left to compile in the lower left corner, while something on the screen waits for them. |
| SHADERS ON TWO CORES (NEXT START) | ON | The shader compiler also uses what the third core leaves idle. |
| SHADOW SHAPES EVERY 2ND FRAME | ON | The shape of a shadow is redrawn every other frame. |
| SHORT SHADERS (NEXT START) | ON | Pixel programs without redundant arithmetic. The first time, each one is compiled in the background while the one from before draws. |
| SKIP INTRO (NEXT START) | OFF | Skips the logos and the opening story. |
| SKIP VIDEOS WITH START | ON | START in a cutscene offers to skip it. |
| SKY WITHOUT WAITING | ON | The sky and the sea are drawn from a copy of what they need, and the actors run meanwhile. |
| SOUND BUFFER | 40 ms | Sound prepared in advance: 40 ms, 80 ms or OFF. |
| STENCIL SHADOWS | ON | The volume of a real shadow is marked in the stencil, without running a program for each pixel. |
| STUDY TOUR (AUTO, ~20 MIN) | OFF | Visits the whole game by itself and logs the performance of each place. |
| TITLE SPARKLE | ON | The title logo's sparkle. |
| WORKER SAMPLES (LOG) | ON | Samples what the main threads are doing, for the log. |

### Developer settings

The rest of the port's techniques are settled and keep their default. To see their rows in ADVANCED SETTINGS, make an empty file
called `developer.txt` in `ux0:data/tww/`. Without it, they are neither shown nor read from `settings.txt`.

| Setting | Default | What it does |
|---|---|---|
| 2D FLAT MATRIX | ON | One matrix for every HUD draw, so that they can be joined. |
| 2D NATIVE (HUD) | ON | HUD pictures as native quads instead of GX draws. |
| 2D NATIVE TEXT/WINDOWS | ON | The same for text and message windows. |
| 2D SHARED TEV | ON | One colour-combiner setup for every HUD picture. |
| ALL MODELS NATIVE | ON | Material and shape lists of all models take the native path, not only Link. |
| ALPHA TEST AS BLEND | ON | Blended materials whose alpha test changes nothing are drawn without `discard`. |
| ASYNC DEPTH READBACK | ON | The depth the game reads back (sun, lens flare) comes from an earlier frame instead of a GPU wait. |
| ASYNC LOG | ON | The log is written by its own low-priority thread. |
| ASYNC OFFSCREEN (NO DRAINS) | ON | Changing to an off-screen target does not wait for the GX worker. |
| AUDIO OFF PAINTER CORE | ON | Audio threads leave core 3 while the painter draws there. |
| AUTO NATIVE IMMEDIATE | ON | Quads the game draws vertex by vertex become native quads when their material allows it. |
| AUTO SLOW-SCENE DIAG (LOG) | OFF | Turns GPU TIMING on by itself in very slow scenes. |
| BACKGROUND SHADERS | ON | New shaders compile on another thread; the object appears when they are ready. |
| BULK VERTICES (SEA) | ON | Large vertex runs (the sea) are written in one go. |
| BUNDLED SHADER BANK (NEXT START) | ON | A card without compiled shaders starts from the ones packed in the VPK. The released builds bring them. |
| CARRY CLEARED DEPTH | ON | A depth buffer known to be clear is cleared, not loaded, when the pass goes on. |
| CLEAR DEPTH FIRST | ON | Depth clears are joined to the start of the pass. |
| CLOUD COMPOSITE FIT | ON | LOW-RES CLOUDS are mixed only over the rectangle they cover. |
| CMPR AS DXT1 (NEXT START) | ON | GameCube compressed textures stay compressed. |
| CPU PROFILE (LOG) | OFF | Detailed CPU times. Costs several ms a frame. |
| DEFER SKINNED VERTICES | ON | Skinned vertices wait until the painter has finished instead of stopping the game for it. |
| DRAW OVERLAP IN EVENTS | ON | DRAW OVERLAP also in cutscenes and conversations. |
| EARLY DRAW BUFFER RETURN | OFF | Draw buffers come back before the GPU has finished the last pass. Off: no gain. |
| FAST ARRAYS | ON | Vertex arrays are matched without reading them again. |
| FAST COLOUR MIXING (NEXT START) | ON | Colour-combiner shaders in floating point instead of emulated integers. |
| FAST GRASS | ON | A room's grass in a few draws instead of one per tuft. |
| FAST LIST CALLS | ON | Display lists seen before are not parsed again. |
| FAST LIST TABLES | ON | Direct tables for those lists instead of searches. |
| FAST MIST | ON | Mist sprites travel in blocks and those with zero alpha are left out. |
| FAST PIPELINE LOOKUP | ON | Finds the pipeline of a draw from the state that changed. |
| FAST REGISTERS | ON | Direct decoding of the GX register writes that matter. |
| FAST SAND (MOLGERA) | ON | The arena's moving sand and its collision, calculated without a call and a matrix per vertex. |
| FAST SMOKE | ON | Lights and fog of the smoke puffs are prepared once per group. |
| FAST STRIPS | ON | Consecutive strips are joined. |
| FAST TEXCOORDS (NEXT START) | PIXEL | A cheaper way to compute texture coordinates in shaders: OFF, PIXEL or VERTEX. |
| FAST VERTEX LIGHTING | ON | Faster lighting of vertices sent one by one. |
| FAST VERTICES | ON | Faster vertex copies in the GX worker. |
| FAST WEATHER QUADS | ON | Rain and snow reuse the material of the previous drop. |
| FAST WORKER STATE | ON | Cheaper uniform and state checks in the GX worker. |
| FIXED WORLD SHADER | OFF | A fixed shader for common world materials. Experimental, off. |
| FLOAT INDIRECT (NEXT START) | ALL | Indirect (displaced) textures in floating point: OFF, ONE STAGE or ALL. |
| FLOAT INDIRECT NATIVE (NEXT START) | ON | The same in the native material path. |
| FOG PER VERTEX (NEXT START) | ON | Fog worked out per vertex in native materials. |
| GPU HW PROFILE (NEXT START, PLUGIN) | OFF | GPU hardware counters; needs the profiler plugin. |
| GPU PROFILE AUTO (SLOW, LOG) | OFF | Hides one group of draws after another to see what each costs the GPU. Parts of the picture disappear while it runs. |
| GPU PROFILE PROGRAMS (SLOW, LOG) | OFF | The same, shader by shader. |
| GPU TIMING (SLOW, LOG) | OFF | Times each GPU pass by itself. Lowers the frame rate. |
| GRASS PALETTE | ON | Grass uses ten matrices a draw, so that ten times fewer draws are needed. |
| GROUP PARTICLES | ON | Particles with the same or moving textures reach the worker together, not one by one. |
| GX BATCH | 16 KB | Bytes gathered before waking the GX worker. |
| GX QUEUE | 1 frame | Frames the game may be ahead of the GX worker. |
| GX THREAD (NEXT START) | FULL | Translates GX on its own core: OFF, ON or FULL (the end of the frame too). |
| GXBEGIN CENSUS (LOG) | ON | Counts who still draws through GX. |
| GXM DIRECT | WORLD | Room and world geometry through the native material path: OFF, BACKGROUNDS, COMBINED or WORLD. |
| HALF PRECISION COLOUR (NEXT START) | ON | 16-bit floats for colours in shaders. |
| INDIRECT DETAIL LEVEL (NEXT START) | ON | The mip level of textures displaced by another one (the sea) is taken before the displacement, as on the GameCube. |
| LAVA BUBBLES IN ONE DRAW | ON | Dragon Roost Cavern: 224 bubbles in one draw. |
| LIGHT QUADS | ON | A smaller shader for native quads that need no alpha test. |
| LINE GROUPS | ON | The strips of one object (Moblin manes, strings) share state, lights and vertices. |
| LINK ANIMATIONS WITHOUT WAITING | ON | Changing Link's animation does not wait for the GX worker. |
| LINK NATIVE | ON | Link's materials through the native path. |
| LIST CENSUS (LOG) | OFF | Counts repeated display lists. |
| LOW-RES SKY (TEST) | OFF | The whole sky at half size. Off: stars and edges suffer. |
| MASKED NO FOG | ON | Draws fully hidden by fog masks skip the fog. |
| MATERIAL BP FILTER | ON | Material lists send only registers that change. |
| MERGE COLOUR-ONLY DRAWS | ON | Draws that differ only in a colour are joined. |
| MERGE PARTICLE TEXTURES | ON | Joins particles whose texture changes when the pipeline allows it. |
| MERGE SAME-TEXTURE DRAWS | ON | Joins draws that load the same texture again. |
| MODEL LISTS WITHOUT OS LOCK | ON | Model lists are written without the emulated OS interrupt lock. |
| NATIVE ANIMATED PATCHES | ON | Animated material changes are applied natively. |
| NATIVE ARRAY LISTS | ON | State lists of model shapes, native. |
| NATIVE BLOCKS | ON | Particle quads travel in blocks of up to 128. |
| NATIVE DEPTH FILTER | ON | The game's depth-of-field pass with a fixed shader. |
| NATIVE FIRE | ON | Flames (displaced textures) as native quads. |
| NATIVE FOG | ON | Fog in native quads. |
| NATIVE LATE TEXTURE | ON | Native quads whose texture comes in a later combiner stage. |
| NATIVE LINES (HAIR, STRINGS) | ON | 3D line strips as native quads. |
| NATIVE MATRICES | ON | Matrices sent as floats instead of GX register writes. |
| NATIVE NO-TEXTURE QUADS | ON | Native quads without a texture. |
| NATIVE PARTICLES | ON | Particles as native quads. |
| NATIVE QUAD CACHE | ON | Consecutive quads with the same state resolve it once. |
| NATIVE RANGE FOG | ON | GX's sideways fog correction in native quads. |
| NATIVE RIPPLES | ON | Water ripples as native quads. |
| NATIVE SKINNED MODELS (NEXT AREA) | ON | Skinned models through the prepared path. |
| NATIVE SMOKE | ON | Toon smoke as native quads. |
| NATIVE STATE LISTS | ON | Common state lists applied natively. |
| NATIVE TEV STAGES | ON | Native quads with several combiner stages. |
| NATIVE TRANSLUCENT SHAPES | ON | Translucent room shapes through the native path. |
| NATIVE VERTEX LIGHTING | ON | Lighting of native quads. |
| NATIVE WEATHER (RAIN/SNOW) | ON | Rain, snow, ash and dust as native quads. |
| ONE LOGIC PASS IN CUTSCENES | ON | Cutscenes that follow the clock by themselves do not repeat the logic to keep up. |
| PAIR FRAMEBUFFER COPIES | OFF | Joins two framebuffer copies of the same picture. Off: rarely applies. |
| PARAM BUFFER (NEXT START) | 16 MB | Size of the GPU's parameter buffer. |
| PLANT BATCH | ON | Flowers, trees and bushes in batches of ten matrices. |
| PREPARED LOOKUP CACHE | ON | Remembers where each prepared shape is. |
| PREPARED MATERIALS | ON | Material lists parsed once. |
| PREPARED ROOM SHAPES | ON | Room geometry converted once, when the room loads. |
| QUAD CACHE SAME-VALUE SKIP | ON | Writing the same value does not empty the quad cache. |
| REFLECTIONS ONCE (GANON) | ON | Puppet Ganon's reflection drawn once per part instead of up to 14 times. |
| REMEMBER MATERIAL LISTS | OFF | Skips material lists already applied. Off: did not pay. |
| REMEMBER NATIVE TEXTURES | ON | Remembers each material's resolved textures. |
| REMEMBER PIPELINES | ON | Remembers the last pipeline of each material. |
| RENDER THREAD | ON | GXM draw calls recorded on their own thread. |
| RESIDENT ROOM GEOMETRY | ON | Room vertex arrays stay in GPU memory. |
| REUSE MATERIAL BINDINGS | ON | Reuses a material's texture bindings. |
| ROOM SHAPES CDRAM | ON | Room shapes in video memory. |
| SHADER COMPILER RESERVE | ON | Extra memory for the compiler when a large shader needs it. |
| SHADER DICTIONARY (LOG) | OFF | Writes the shaders in use to a file. |
| SHADER LAB (NEXT START) | OFF | Developer experiment on shader size. |
| SHADER TEST (NEXT START) | OFF | Developer test: grey, no textures, no fog, no alpha. |
| SHADOW CLEAR RECT | ON | Clears only the part of the screen the shadow used. |
| SHADOW MERGE FRONT | ON | Two shadow-volume passes in one. |
| SHADOW SCISSOR | FOOTPRINT | Shadow passes limited to the shadow's FOOTPRINT or to its RECEIVERS. |
| SHADOWS IN OWN TARGET | ON | Shadow shapes are drawn in their own small target instead of the frame. |
| SHARE TEXTURE READS | ON | A shader that samples a texture twice at one place reads it once. |
| SHIP WAKE IN ONE DRAW | ON | The wake behind the ship goes in one draw instead of about twenty. |
| SKINNED MODELS WITHOUT WAITING | ON | Models skinned by the CPU are calculated beside the painter, which draws the other half of a double buffer. |
| SKIP DISPLAY COPY | ON | Avoids the copy to the GameCube display buffer. |
| SKIP EMPTY SCENES | ON | GPU passes with nothing in them are not submitted. |
| SKIP FINAL DEPTH STORE | ON | Depth nobody reads is not written to memory. |
| SKIP MATRIX ARRAYS | ON | Array commands with nothing new are not sent. |
| SKIP NO-OP ALPHA TEST | ON | Particles whose alpha test changes nothing are drawn without it. |
| SKIP OFF-SCREEN SHAPES | ON | Model shapes outside the view are not sent. |
| SKIP REPEATED GX STATE | ON | Register writes with the value already set are dropped. |
| SKIP UNUSED COPIES | ON | Framebuffer copies nobody samples are not made. |
| SKY AFTER GROUND | ON | The sky is drawn after the solid world, only where it shows. |
| SKY CLOUDS ALPHA SKIP | ON | Cloud sprites with zero alpha are left out. |
| SLEEPING THREADS | ON | Idle game threads sleep instead of polling. |
| SOLID BEFORE CUTOUTS | OFF | Solid draws before those with holes. Off: no gain. |
| SORT ADDITIVE PARTICLES | ON | Flames are drawn grouped by texture, as their order does not change the picture. |
| SPARSE DEPTH PEEK | ON | Depth is read back only when the game has asked for it lately. |
| STARS IN ONE DRAW | ON | All the stars in one draw. |
| STATIC PLANT BATCHES | ON | Plant batches that did not change are not rebuilt. |
| STATIC TEXTURE REUSE | ON | Textures from the disc are not checked again each frame. |
| TRACK TEXTURE WRITES | ON | Textures are checked only when the game writes to their memory. |
| TRIM PARTICLES | ON | Particles are cut to the part of the texture that is not transparent. |
| WEATHER BATCH | ON | Rain and snow in blocks of 48 drops. |
| WORKER HELPER | OFF | Another core copies vertices for the GX worker. Off: no gain. |
