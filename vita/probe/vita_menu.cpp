// Settings menu (D-pad right + Square), as in sms-vita. It owns
// ux0:data/tww/settings.txt: read at start-up, written on every change.
// 02.92: cheats menu (D-pad left + Circle), as in sms-vita, saved to ux0:data/tww/cheats.txt.
// The game applies the cheats each frame (d_kankyo.cpp, switchwaker-vita-cheats.patch).
// The menu takes the pad while open and is drawn by the GXM display callback
// into each finished frame, so it costs the game and GPU nothing.

#include <dolphin/gx/GXAurora.h>
#include "pc/pc_controls.h"
#include "pc/pc_qol.h"
#include <cstdlib>
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
extern "C" int aurora_vita_razor_enabled;    // 02.98 vita_razor.cpp
extern "C" int aurora_vita_gpucap_enabled;   // 02.99 vita_gpucap.cpp
extern "C" int aurora_vita_param_buffer_mb;  // 02.98 device.cpp

extern "C" {
extern volatile int aurora_vita_show_fps;
extern void (*volatile aurora_vita_overlay_hook)(void* address, unsigned stride, unsigned width, unsigned height);
void aurora_vita_set_efb_scale(unsigned percent);
void aurora_vita_apply_efb_scale(unsigned percent);
void aurora_vita_set_float_tev(int enabled);
void aurora_vita_set_half_colour(int enabled);
void aurora_vita_set_gx_thread(int enabled);
void aurora_vita_set_async_shaders(int enabled);
void aurora_vita_set_cmpr_bc1(int enabled);
void aurora_vita_set_gpu_timing(int enabled);
void aurora_vita_set_gpu_profile_skip(int skip);
void aurora_vita_set_blend_test(int enabled);
void aurora_vita_set_copy_filter(int enabled);
void aurora_vita_set_native_xlu(int enabled);
void aurora_vita_set_bp_filter(int enabled);
void aurora_vita_set_async_offscreen(int enabled);
void aurora_vita_set_render_thread(int enabled);
void aurora_vita_set_shader_test(int mode);
void aurora_vita_set_fast_texcoords(int enabled);
void aurora_vita_set_float_indirect(int enabled); // mh3-aurora-vita-float-indirect.patch (02.93: 2 = all stages)
void aurora_vita_set_float_indirect_native(int enabled); // 03.63 aurora shader.cpp
void aurora_vita_set_fog_per_vertex(int enabled); // 03.64 aurora shader.cpp
void aurora_vita_set_tex_alias(int enabled);      // mh3-aurora-vita-sky-gpu.patch
void aurora_vita_set_auto_mips(int enabled);      // mh3-aurora-vita-auto-mips.patch
void aurora_vita_set_fog(int mode);
int aurora_vita_shaders_compiling();
int aurora_vita_shaders_waiting(); // 04.27
extern int tww_vita_fast_grass_enabled;
extern "C" int aurora_vita_sky_late, aurora_vita_solid_first, aurora_vita_skip_empty_scenes, aurora_vita_skip_display_copy, aurora_vita_skip_final_depth; // 03.89 aurora common.cpp
extern "C" int tww_vita_static_plants; // 03.87 d_grass.cpp STATIC PLANT BATCHES
extern "C" int aurora_vita_fast_list_tables; // 03.86 command_processor.cpp FAST LIST TABLES
extern "C" int tww_vita_gd_own_lock; // 03.86 vita_cores.cpp MODEL LISTS WITHOUT OS LOCK
extern "C" int tww_vita_model_recorder; // 03.85 vita_model_recorder.cpp MODELS ON TWO CORES
extern "C" int aurora_vita_fast_registers; // 03.84 command_processor.cpp FAST REGISTERS
extern "C" int aurora_vita_skip_matrix_arrays; // 03.84 GXGeometry.cpp SKIP MATRIX ARRAYS
extern "C" int aurora_vita_worker_helper; // 03.83 vita_fill.cpp WORKER HELPER
extern "C" int tww_vita_cut_grass_leaves; // 03.98 vita_particle_census.cpp CUT GRASS LEAVES
extern "C" int aurora_vita_skip_offscreen; // 03.99 command_processor.cpp SKIP OFF-SCREEN SHAPES
extern "C" int tww_vita_audio_away; // 04.01 vita_cores.cpp AUDIO OFF PAINTER CORE
extern "C" int aurora_vita_list_memo, aurora_vita_pipe_memo; // 04.02 aurora command_processor.cpp REMEMBER...
extern "C" int aurora_vita_fast_state; // 04.01 aurora command_processor.cpp FAST WORKER STATE
extern "C" int tww_vita_samples; // 04.00 vita_samples.cpp WORKER SAMPLES
extern "C" int tww_vita_sound_buffer; // 03.98 AI.cpp SOUND BUFFER
extern "C" int aurora_vita_light_quads; // 03.98 aurora renderer.cpp LIGHT QUADS
extern "C" void tww_vita_state_request(int what); // 04.10 vita_state.cpp
extern "C" int aurora_vita_native_lines; // 04.12 aurora GXVert.cpp
extern "C" int tww_vita_reflect_once; // 04.14 d_a_bgn.cpp
extern "C" int tww_vita_overlap_events, tww_vita_event_realtime; // 04.15 f_pc_manager.cpp
extern "C" int tww_vita_particle_sort;  // 04.15 JPADraw.cpp
extern "C" int tww_vita_fast_mist;      // 04.15 d_kankyo_rain.cpp
extern "C" int tww_vita_ripple_native;  // 04.15 d_particle.cpp
extern "C" int aurora_vita_trim_particles; // 04.16 aurora command_processor.cpp
extern "C" int aurora_vita_line_groups; // 04.13 aurora command_processor.cpp
extern "C" int aurora_vita_native_fire; // 04.11 aurora command_processor.cpp
extern "C" int tww_vita_mist_blur; // 04.09 vita_runtime_hooks.cpp
extern "C" int aurora_vita_compiler_reserve; // 04.09 aurora runtime_shader.cpp
extern "C" int tww_vita_defer_skinned; // 04.08 vita_overlap.cpp
extern "C" int tww_vita_hidden_actors; // 04.07 vita_hidden.cpp
extern "C" int tww_vita_picto_photos; // 04.06 vita_photo.cpp
extern "C" int aurora_vita_native_smoke, aurora_vita_native_depth_filter; // 04.05 aurora command_processor.cpp
extern "C" int tww_vita_draw_overlap; // 03.93 vita_overlap.cpp DRAW OVERLAP
extern "C" int tww_vita_sleeping_threads; // 03.83 vita_cores.cpp SLEEPING THREADS
extern "C" int aurora_vita_fast_lists; // 03.82 command_processor.cpp FAST LIST CALLS
extern "C" int aurora_vita_fast_pipeline; // 03.81 command_processor.cpp FAST PIPELINE LOOKUP
extern "C" int tww_vita_grass_palette; // 03.80 d_grass.cpp GRASS PALETTE
extern "C" int tww_vita_plant_batch;   // 03.80 d_grass.cpp PLANT BATCH
extern "C" int tww_vita_grass_density; // d_grass.cpp (switchwaker-vita-fast-grass.patch)
extern "C" int tww_vita_draw_distance; // m_Do_lib.cpp (switchwaker-vita-draw-distance.patch)
extern "C" int tww_vita_fire_lowres; // vita_runtime_hooks.cpp, JPAEmitterManager.cpp (switchwaker-vita-lowres-fire.patch)
extern "C" volatile int tww_vita_auto_diag; // vita_gxm_frames.cpp (02.82)
extern "C" int tww_vita_cpu_profile; // vita_runtime_hooks.cpp, f_pc_manager.cpp (switchwaker-vita-cpu-profile.patch)
extern "C" int tww_vita_native_skinned; // vita_runtime_hooks.cpp (02.49)
// 04.17
extern "C" volatile int tww_vita_video_skip; // f_pc_manager.cpp
extern "C" int tww_vita_video_playing();
extern "C" int aurora_vita_cmpr_clear; // 04.19
extern "C" int aurora_vita_indirect_lod; // 04.21
extern "C" int tww_vita_fast_anim; // 04.24
extern "C" int aurora_vita_native_ropes; // 04.23
extern "C" void aurora_vita_set_short_tev(int enabled); // 04.25
extern "C" int aurora_vita_compile_two_cores; // 04.27
extern "C" int tww_vita_fast_collision; // 04.23
extern "C" int tww_vita_stencil_shadows;
extern "C" int tww_vita_mist_one_pass; // 04.23
extern "C" int tww_vita_wake_batch;
extern "C" int tww_vita_sky_nowait; // 04.20
extern "C" int tww_vita_fast_sand, aurora_vita_fast_smoke, tww_vita_particle_groups, tww_vita_link_anm_nowait, tww_vita_demo_one_pass, tww_vita_skin_nowait;
extern "C" int tww_vita_gpu_profile; // vita_runtime_hooks.cpp: painter phase markers (02.43)
extern int tww_vita_mist_lowres; // vita_runtime_hooks.cpp: LOW-RES MIST divisor (02.46)
extern "C" int tww_vita_sky_lowres; // vita_runtime_hooks.cpp LOW-RES SKY (02.86)
extern "C" void aurora_vita_set_merge_runs(int enabled);
extern "C" void aurora_vita_set_colour_merge(int enabled); // mh3-aurora-vita-colour-merge.patch
extern "C" void aurora_vita_set_tex_id_merge(int enabled); // mh3-aurora-vita-tex-id-merge.patch
extern "C" void aurora_vita_set_tex_swap_join(int enabled); // mh3-aurora-vita-tex-slots.patch
extern "C" void aurora_vita_set_native_tex_memo(int enabled); // mh3-aurora-vita-native-tex-memo.patch
extern "C" void aurora_vita_set_guest_tracking(int on); // mh3-aurora-vita-guest-writes.patch (02.82)
extern "C" void aurora_vita_set_gx_queue(int frames);
extern "C" void aurora_vita_set_publish_batch(int bytes);
extern "C" void aurora_vita_set_fast_arrays(int enabled);
extern "C" void aurora_vita_set_room_arrays(int enabled);
extern "C" void aurora_vita_set_material_bindings(int enabled);
extern "C" void aurora_vita_set_static_texture_reuse(int enabled);
extern "C" void aurora_vita_set_async_depth_peek(int enabled);
extern "C" void aurora_vita_set_prepared_materials(int enabled);
extern "C" void aurora_vita_set_native_room(int enabled);
extern "C" void aurora_vita_set_fixed_world_tev(int enabled);
extern "C" void aurora_vita_set_shader_seed(int enabled);
extern "C" void aurora_vita_set_shader_lab(int enabled);
extern "C" void aurora_vita_set_skip_unused_copies(int enabled);
extern "C" void aurora_vita_set_efb_copy_pairs(int enabled);
extern "C" void aurora_vita_set_prepared_shapes(int enabled);
extern "C" void aurora_vita_set_prepared_shape_cdram(int enabled);
extern "C" void aurora_vita_set_extra_staging(int enabled);
extern "C" void aurora_vita_set_early_staging(int enabled);
extern "C" void tww_vita_pgo_dump(const char* why); // vita_pgo.cpp
extern "C" int tww_vita_core_layout; // vita_cores.cpp
extern "C" int tww_vita_core3;
extern "C" int tww_vita_real_shadows; // d_drawlist.cpp (switchwaker-vita-real-shadows.patch)
extern "C" int tww_vita_shadow_scissor; // 03.02 d_drawlist.cpp
extern "C" int tww_vita_shadow_clear_rect; // 03.56 d_drawlist.cpp
extern "C" int tww_vita_shadow_merge_front; // 03.58 d_drawlist.cpp
extern "C" int tww_vita_sky_alpha_skip; // 03.02 d_kankyo_rain.cpp
extern "C" int tww_vita_cloud_lowres; // 03.04 d_kankyo_rain.cpp LOW-RES CLOUDS
extern "C" int tww_vita_cloud_fit; // 03.67 d_kankyo_rain.cpp CLOUD COMPOSITE FIT
extern "C" int tww_vita_magma_batch; // 03.05 d_magma.cpp MAGMA BATCH
extern "C" int tww_vita_star_batch; // 03.07 d_kankyo_rain.cpp STAR BATCH
extern "C" int tww_vita_j2d_flat; // 03.11 J2DPicture.cpp 2D FLAT MATRIX
extern "C" int tww_vita_j2d_shared_tev; // 03.12 J2DPicture.cpp 2D SHARED TEV
extern "C" int tww_vita_j2d_native; // 03.13 J2DPicture.cpp 2D NATIVE
extern "C" int aurora_vita_material_bp_filter; // 03.17 GXDispList.cpp MATERIAL BP FILTER
extern "C" int tww_vita_link_native; // 03.19 J3DMaterial.cpp LINK NATIVE
extern "C" int tww_vita_all_native; // 03.20 J3DMaterial.cpp ALL MODELS NATIVE
extern "C" int aurora_vita_native_state_lists; // 03.20 GXDispList.cpp NATIVE STATE LISTS
extern "C" int aurora_vita_native_arrays; // 03.78 command_processor.cpp NATIVE ARRAY LISTS
extern "C" int aurora_vita_native_patches; // 03.21 command_processor.cpp NATIVE ANIMATED PATCHES
extern "C" int tww_vita_particle_native; // 03.22 JPADrawVisitor.cpp NATIVE PARTICLES (game side)
extern "C" int aurora_vita_native_particles; // 03.22 command_processor.cpp (worker side)
extern "C" int aurora_vita_fast_vertices; // 03.31 GXVert.cpp FAST VERTICES
extern "C" int aurora_vita_bulk_vertices; // 03.31 GXVert.cpp BULK VERTICES
extern "C" int tww_vita_weather_native; // 03.32 d_kankyo_rain.cpp NATIVE WEATHER
extern "C" int aurora_vita_noop_alpha_test; // 03.32 command_processor.cpp NO-OP ALPHA TEST
extern "C" int aurora_vita_n2d_cache; // 03.33 command_processor.cpp NATIVE QUAD CACHE
extern "C" int tww_vita_weather_batch; // 03.36 d_kankyo_rain.cpp WEATHER BATCH
extern "C" int aurora_vita_n2d_same_skip; // 03.36 command_processor.cpp
extern "C" int aurora_vita_auto_lists; // 03.36 GXDispList.cpp AUTO NATIVE LISTS
extern "C" int aurora_vita_begin_census; // 03.36 GXVert.cpp GXBEGIN CENSUS
extern "C" int aurora_vita_auto_immediate; // 03.38 GXVert.cpp AUTO NATIVE IMMEDIATE
extern "C" int aurora_vita_auto_lists_direct; // 03.38 GXDispList.cpp AUTO LISTS DIRECT
extern "C" int aurora_vita_native_blocks; // 03.40 GXVert.cpp NATIVE BLOCKS
extern "C" int aurora_vita_native_fog, aurora_vita_native_notex; // 03.41 command_processor.cpp
extern "C" int aurora_vita_native_range_fog; // 03.42 command_processor.cpp
extern "C" int aurora_vita_native_stages; // 03.44 command_processor.cpp NATIVE TEV STAGES
extern "C" int aurora_vita_native_lighting; // 03.45 command_processor.cpp NATIVE VERTEX LIGHTING
extern "C" int aurora_vita_fast_imm_light; // 03.69 command_processor.cpp FAST VERTEX LIGHTING
extern "C" int aurora_vita_weather_fit_reuse; // 03.71 command_processor.cpp FAST WEATHER QUADS
extern "C" int aurora_vita_list_census; // 03.72 GXDispList.cpp LIST CENSUS (LOG)
extern "C" int aurora_vita_prepared_cache; // 03.73 command_processor.cpp PREPARED LOOKUP CACHE
extern "C" int aurora_vita_native_xf; // 03.74 command_processor.cpp NATIVE MATRICES
extern "C" int aurora_vita_native_late_texture; // 03.47 command_processor.cpp NATIVE LATE TEXTURE
extern "C" int aurora_vita_clear_depth_first;   // 03.47 aurora common.cpp CLEAR DEPTH FIRST
extern "C" int tww_vita_async_log;              // 03.48 vita_game_entry.cpp ASYNC LOG
extern "C" int aurora_vita_sparse_depth_peek;   // 03.48 aurora depth_peek.cpp SPARSE DEPTH PEEK
extern "C" int aurora_vita_carry_cleared_depth; // 03.50 aurora renderer.cpp CARRY CLEARED DEPTH
extern "C" int aurora_vita_gpu_program_profile; // 03.53 aurora device.cpp GPU PROFILE PROGRAMS
extern "C" int aurora_vita_shader_dictionary;   // 03.60 aurora device.cpp SHADER DICTIONARY
extern "C" int aurora_vita_masked_no_fog;       // 03.55 aurora gx.cpp MASKED NO FOG
extern "C" int tww_vita_j2d_native_text; // 03.19 JUTResFont.cpp/J2DWindow.cpp 2D NATIVE TEXT/WINDOWS
extern "C" int tww_vita_shadow_offscreen; // d_drawlist.cpp (switchwaker-vita-shadow-offscreen.patch)
extern "C" int tww_vita_shadow_half_rate; // d_drawlist.cpp (switchwaker-vita-shadow-half-rate.patch)
extern "C" int tww_vita_demo_realtime; // d_demo.cpp (switchwaker-vita-demo-realtime.patch)
unsigned aurora_vita_efb_width();
unsigned aurora_vita_efb_height();
void pc_milestone(const char* name);
}
namespace pc {
void writef(int, const char* format, ...);
}

// 02.92: cheats, read by the game thread (d_kankyo.cpp).
extern "C" {
volatile int tww_vita_cheat_clothes = 0;     // 04.17: 0 the story's, 1 the hero's, 2 the blue ones
volatile int tww_vita_cheat_songs = 0;       // all six Wind Waker songs (and the baton)
volatile int tww_vita_cheat_weather = 0;     // 0 game, 1 sun, 2 clouds, 3 light rain, 4 rain, 5 storm, 6 thunder
volatile int tww_vita_cheat_time = -1;       // hour to jump to (-1: keep); applied when the serial changes
volatile int tww_vita_cheat_time_serial = 0;
volatile int tww_vita_cheat_freeze_time = 0; // the clock stops
volatile int tww_vita_cheat_wind = 0; // 03.52 the wind follows the boat (d_kankyo_wether.cpp)
// 02.93
volatile int tww_vita_cheat_health = 0;        // life refilled
volatile int tww_vita_cheat_ammo = 0;          // magic, arrows and bombs refilled
volatile int tww_vita_cheat_clock_speed = 1;   // 1, 10 or 60 times the game's clock
volatile int tww_vita_cheat_teleport = 0;      // destination (d_kankyo.cpp kVitaTeleports); action
volatile int tww_vita_cheat_teleport_serial = 0;
volatile int tww_vita_cheat_gallery = 0;        // 04.24: the 134 figurines
volatile int tww_vita_cheat_final_bosses = 0;   // 04.07: event 2D01, for Puppet Ganon and Ganondorf
volatile int tww_vita_cheat_inventory = 0;      // 03.24: every item and upgrade, once when turned on
}

namespace {
constexpr char kFile[] = "ux0:data/tww/settings.txt";
constexpr char kDefaultsTag[] = "# perf_defaults=4\n";

volatile int g_showFps = 0;
volatile int g_resolution = 100; // percent of the GX frame in each dimension (live); 0: AUTO
volatile int g_autoPercent = 100; // AUTO's current choice
volatile int g_floatTev = 1;     // read at start-up
volatile int g_halfColour = 1;   // read at start-up (02.37)
volatile int g_audio = 1;        // read at start-up
volatile int g_titleSparkle = 1; // live
volatile int g_skipIntro = 0;    // read at start-up: 1 skips the legend and the prologue
volatile int g_shaderTest = 0;   // read at start-up, diagnostic: 1 flat grey shading, 2 no alpha test, 3 no texture reads, 4 no fog, 5 fog without range adjust, 6 fog without position reads
int g_shortShaders = 1; // 04.25
volatile int g_shaderNotice = 1; // 04.27
volatile int g_gpuTiming = 0;    // live diagnostic: GPU time of each scene (slow)
volatile int g_renderThread = 1; // 02.54: GPU submission on its own thread (core 2); default since 02.55
volatile int g_asyncOffscreen = 1; // 02.53: offscreen switches (low-res mist) without FIFO drains
volatile int g_bpFilter = 1; // 02.52: the game thread drops BP writes the worker would ignore
volatile int g_nativeSkinned = 1; // 02.49: skeleton models registered for the native path as they load
volatile int g_nativeXlu = 1;    // 02.48: blended parts of registered models use the native vertex path
volatile int g_lowresFire = 0;  // 02.74: additive distortion particles at half resolution (02.75: off by default)
volatile int g_lowresSky = 0;    // 02.86: sky lists at half resolution (m_Do_graphic.cpp); 02.89: off by default (water layers, stars)
volatile int g_lowresMist = 1;   // 02.46: mist at 1/4 resolution (pc_gpu_hooks.cpp)
volatile int g_copyFilter = 0;   // 02.45: GX vertical copy filter on EFB copies
volatile int g_blendTest = 1;    // 02.44: alpha test of blended draws as a zero output
volatile int g_gpuProfile = 0;   // 02.43: GPU timing + one painter group skipped per 10 s window
// GPU PROFILE implies GPU TIMING; the 10 s report (vita_gxm_frames.cpp) moves the skip on.
void vita_apply_gpu_profile()
{
    tww_vita_gpu_profile = g_gpuProfile; // 1 all windows, 2 cloud tests only (02.97)
    aurora_vita_set_gpu_profile_skip(0);
    aurora_vita_set_gpu_timing(g_gpuTiming || g_gpuProfile || aurora_vita_gpu_program_profile);
}
volatile int g_fog = 1;          // read at start-up: 0 FULL, 1 FAST (no range adjustment), 2 OFF
volatile int g_floatIndirect = 2; // 02.70 read at start-up: plain indirect stages in floats (02.93: 2 = ALL)
volatile int g_floatIndirectNative = 1; // 03.63 FLOAT INDIRECT NATIVE: also the native world materials
volatile int g_fogPerVertex = 1; // 03.64 FOG PER VERTEX
volatile int g_texAlias = 1;      // 02.93 live: maps holding the same image share one texture read
volatile int g_razor = 0;         // 02.99: Razor HUD is not on retail Vitas (menu entry removed)
volatile int g_gpuHwProfile = 0;  // 02.99 GPU HW PROFILE (next start): psp2_gpuprof.skprx captures
volatile int g_paramBuffer = 16;  // 02.98 PARAM BUFFER (next start), MB
volatile int g_autoMips = 0;      // 02.95 read at start-up: mip chains for big textures given without them (02.96: off, no gain)
volatile int g_fastTex = 1;      // read at start-up: float texture coordinates and fog; 1 PIXEL, 2 VERTEX (slow vertex recompiles)
volatile int g_cmprBc1 = 1;      // read at start-up: CMPR textures stay compressed (UBC1) when enabled
volatile int g_aspect = 1;       // read at start-up: 0 4:3, 1 16:9
volatile int g_asyncShaders = 1; // live: 1 new shaders compile in the background
volatile int g_gxThread = 2;     // read at start-up: 0 off, 1 on, 2 full
volatile int g_nativeTexMemo = 1; // live: native texture bindings remembered (02.78)
volatile int g_saveState = 1;     // 04.10 vita_state.cpp: D-pad up + R saves, D-pad down + L loads
volatile int g_guestWrites = 1;   // live: texture caches trust the write log instead of re-hashing (02.82)
volatile int g_texIdMerge = 1; // live: same image under a new texture id keeps merging (02.72)
volatile int g_texSwapJoin = 1; // live: particles with different textures join one draw (02.91)
volatile int g_colourMerge = 1; // live: draws that differ only in TEV/konst colours merge (02.63)
volatile int g_mergeRuns = 1;    // live: Aurora takes runs of strips in one pass
volatile int g_gxQueue = 1;      // live: frames the GX worker may lag behind (GX THREAD FULL)
volatile int g_gxBatch = 16;     // live: KB the game thread gathers before waking the GX worker
volatile int g_fastArrays = 1;   // live: vertex arrays deduplicated by a sampled hash
volatile int g_roomArrays = 0;
volatile int g_materialBindings = 0;
volatile int g_staticTextureReuse = 1; // 02.02, on by default since 02.75
volatile int g_asyncDepthPeek = 1;
volatile int g_preparedMaterials;
volatile int g_nativeRoom;
volatile int g_fixedWorldTev;
volatile int g_shaderSeed = 1;
volatile int g_shaderLab = 0; // 02.31; off since 02.60
volatile int g_skipUnusedCopies = 1; // 02.35
volatile int g_efbCopyPairs = 0;
int g_preparedShapes = 0;
volatile int g_preparedShapeCdram = 0;
volatile int g_extraStaging = 0;
volatile int g_studyTour = 0; // 03.06 STUDY TOUR (not kept between starts)
extern "C" void tww_vita_study_tick();
volatile int g_earlyStaging = 0;
int g_appliedResolution = -1;

// RESOLUTION AUTO: lowers the render size only while the game waits for the
// GPU (the frame admission wait), as sms-vita's AUTO does; raises it again
// when the GPU has had time to spare for a while.
constexpr int kAutoSteps[] = {100, 87, 75, 62, 50};
struct AutoRes {
    uint64_t waitUs = 0, frameUs = 0, windowStart = 0;
    int calmWindows = 0, busyWindows = 0;
    bool settle = false;
    // A size AUTO stepped down from stays out of reach for a while: 01.47
    // went back and forth between 62% and 75% every few seconds, and each
    // change rebuilds the render targets.
    int blockedPercent = 0;
    uint64_t blockedUntil = 0;
} g_auto;

enum Shown { ON_OFF, PERCENT, GX_MODE, ASPECT, SHADER_TEST, FAST_TEX, FOG_MODE, FRAMES, KBYTES, CORES, SHADOWS, WINDFALL_GXM, WEATHER, HOUR, FLOAT_IND, SPEED, PLACE, PROFILE, MEGABYTES, SCISSOR, OVERLAP, LEAVES, MILLISECONDS, SUBMENU, CLOTHES, SENSE, SAIL };
struct Item {
    const char* key;
    const char* label;
    volatile int* value;
    const int* choices;
    int count;
    Shown shown;
    int def;
    int legacyDefault = -1;
    int performanceDefault = -1;
    int fidelityDefault = -1;
    int shaderDefault = -1;
};
constexpr int Item::*kPreviousDefaults[] = {
    &Item::legacyDefault, &Item::performanceDefault, &Item::fidelityDefault, &Item::shaderDefault,
};
const int kOnOff[] = {1, 0};
const int kFloatInd[] = {2, 1, 0};
const int kProfileSets[] = {0, 1, 2}; // 02.97 GPU PROFILE AUTO: OFF, ALL, CLOUDS
const int kParamBuffers[] = {16, 24, 32}; // 02.98 GXM parameter buffer (MB)
const int kScissorModes[] = {2, 1, 0}; // 03.03 SHADOW SCISSOR: FOOTPRINT, RECEIVERS, OFF
const int kOverlapModes[] = {2, 1, 0}; // 03.93 DRAW OVERLAP: ON, SERIAL, OFF
const int kLeafModes[] = {3, 2, 1, 0}; // 03.98 CUT GRASS LEAVES: FULL (03.99), LIMITED, TINY, HIDDEN
const int kSoundBuffers[] = {40, 80, 0}; // 03.98 SOUND BUFFER (ms)
const int kShadowModes[] = {1, 2, 0};
const int kGxThread[] = {0, 1, 2};
const int kNativeGxm[] = {0, 1, 2, 3};
const int kShaderTests[] = {0, 1, 2, 3, 4, 5, 6};
const int kScales[] = {0, 100, 87, 75, 62, 50, 37};
const int kDistances[] = {100, 75, 50, 35};
const int kDensities[] = {100, 50, 25};
volatile int g_skipVideos = 1; // 04.17: START in a cutscene offers to skip it
const int kQueue[] = {1, 2};
const int kBatch[] = {0, 16, 64};
const Item kItems[] = {
    {"show_fps2", "SHOW FPS", &g_showFps, kOnOff, 2, ON_OFF, 0} /* 04.16: OFF by default, with a new key */,
    {"resolution", "RESOLUTION", &g_resolution, kScales, 7, PERCENT, 100, 0, 0},
    {"aspect", "SCREEN (NEXT START)", &g_aspect, kOnOff, 2, ASPECT, 1},
    // 04.10: everything below is in the ADVANCED SETTINGS list, in alphabetical order of its label.
    {"j2d_flat", "2D FLAT MATRIX", &tww_vita_j2d_flat, kOnOff, 2, ON_OFF, 1},
    {"j2d_native", "2D NATIVE (HUD)", &tww_vita_j2d_native, kOnOff, 2, ON_OFF, 1},
    {"j2d_native_text", "2D NATIVE TEXT/WINDOWS", &tww_vita_j2d_native_text, kOnOff, 2, ON_OFF, 1},
    {"j2d_shared_tev", "2D SHARED TEV", &tww_vita_j2d_shared_tev, kOnOff, 2, ON_OFF, 1},
    {"all_native", "ALL MODELS NATIVE", &tww_vita_all_native, kOnOff, 2, ON_OFF, 1},
    {"blend_test", "ALPHA TEST AS BLEND", &g_blendTest, kOnOff, 2, ON_OFF, 1},
    {"async_depth_peek2", "ASYNC DEPTH READBACK", &g_asyncDepthPeek, kOnOff, 2, ON_OFF, 1},
    {"async_log", "ASYNC LOG", &tww_vita_async_log, kOnOff, 2, ON_OFF, 1},
    {"async_offscreen", "ASYNC OFFSCREEN (NO DRAINS)", &g_asyncOffscreen, kOnOff, 2, ON_OFF, 1},
    {"audio", "AUDIO (NEXT START)", &g_audio, kOnOff, 2, ON_OFF, 1},
    {"audio_away", "AUDIO OFF PAINTER CORE", &tww_vita_audio_away, kOnOff, 2, ON_OFF, 1},
    {"auto_mips", "AUTO MIPMAPS (NEXT START)", &g_autoMips, kOnOff, 2, ON_OFF, 0},
    {"auto_immediate", "AUTO NATIVE IMMEDIATE", &aurora_vita_auto_immediate, kOnOff, 2, ON_OFF, 1},
    {"auto_diag", "AUTO SLOW-SCENE DIAG (LOG)", &tww_vita_auto_diag, kOnOff, 2, ON_OFF, 0},
    {"async_shaders", "BACKGROUND SHADERS", &g_asyncShaders, kOnOff, 2, ON_OFF, 1},
    {"bulk_vertices", "BULK VERTICES (SEA)", &aurora_vita_bulk_vertices, kOnOff, 2, ON_OFF, 1},
    {"shader_seed", "BUNDLED SHADER BANK (NEXT START)", &g_shaderSeed, kOnOff, 2, ON_OFF, 1},
    {"carry_cleared_depth", "CARRY CLEARED DEPTH", &aurora_vita_carry_cleared_depth, kOnOff, 2, ON_OFF, 1},
    {"clear_depth_first", "CLEAR DEPTH FIRST", &aurora_vita_clear_depth_first, kOnOff, 2, ON_OFF, 1},
    {"cloud_fit", "CLOUD COMPOSITE FIT", &tww_vita_cloud_fit, kOnOff, 2, ON_OFF, 1},
    {"cmpr_bc1", "CMPR AS DXT1 (NEXT START)", &g_cmprBc1, kOnOff, 2, ON_OFF, 1, -1, -1, 0, 0},
    {"core_layout", "CORE LAYOUT (NEXT START)", &tww_vita_core_layout, kOnOff, 2, CORES, 1},
    {"cpu_profile", "CPU PROFILE (LOG)", &tww_vita_cpu_profile, kOnOff, 2, ON_OFF, 0},
    {"cut_grass_leaves2", "CUT GRASS LEAVES", &tww_vita_cut_grass_leaves, kLeafModes, 4, LEAVES, 3},
    {"cmpr_clear", "CUTOUT TEXTURE COLOURS (NEXT START)", &aurora_vita_cmpr_clear, kOnOff, 2, ON_OFF, 1},
    {"demo_realtime", "CUTSCENES IN REAL TIME", &tww_vita_demo_realtime, kOnOff, 2, ON_OFF, 1},
    {"defer_skinned", "DEFER SKINNED VERTICES", &tww_vita_defer_skinned, kOnOff, 2, ON_OFF, 1},
    {"draw_distance", "DRAW DISTANCE", &tww_vita_draw_distance, kDistances, 4, PERCENT, 100, -1, 35},
    {"draw_overlap", "DRAW OVERLAP", &tww_vita_draw_overlap, kOverlapModes, 3, OVERLAP, 2},
    {"overlap_events", "DRAW OVERLAP IN EVENTS", &tww_vita_overlap_events, kOnOff, 2, ON_OFF, 1},
    {"early_staging", "EARLY DRAW BUFFER RETURN", &g_earlyStaging, kOnOff, 2, ON_OFF, 0},
    {"copy_filter", "EFB COPY FILTER", &g_copyFilter, kOnOff, 2, ON_OFF, 0},
    {"event_realtime", "EVENTS IN REAL TIME", &tww_vita_event_realtime, kOnOff, 2, ON_OFF, 1},
    {"extra_staging", "EXTRA DRAW BUFFER", &g_extraStaging, kOnOff, 2, ON_OFF, 0},
    {"fast_anim", "FAST ANIMATIONS", &tww_vita_fast_anim, kOnOff, 2, ON_OFF, 1},
    {"fast_arrays", "FAST ARRAYS", &g_fastArrays, kOnOff, 2, ON_OFF, 1},
    {"fast_collision", "FAST COLLISION", &tww_vita_fast_collision, kOnOff, 2, ON_OFF, 1},
    {"float_tev", "FAST COLOUR MIXING (NEXT START)", &g_floatTev, kOnOff, 2, ON_OFF, 1, -1, -1, 0},
    {"fast_grass", "FAST GRASS", &tww_vita_fast_grass_enabled, kOnOff, 2, ON_OFF, 1},
    {"fast_lists", "FAST LIST CALLS", &aurora_vita_fast_lists, kOnOff, 2, ON_OFF, 1},
    {"fast_list_tables", "FAST LIST TABLES", &aurora_vita_fast_list_tables, kOnOff, 2, ON_OFF, 1},
    {"fast_mist", "FAST MIST", &tww_vita_fast_mist, kOnOff, 2, ON_OFF, 1},
    {"fast_pipeline", "FAST PIPELINE LOOKUP", &aurora_vita_fast_pipeline, kOnOff, 2, ON_OFF, 1},
    {"fast_registers", "FAST REGISTERS", &aurora_vita_fast_registers, kOnOff, 2, ON_OFF, 1},
    {"fast_sand", "FAST SAND (MOLGERA)", &tww_vita_fast_sand, kOnOff, 2, ON_OFF, 1},
    {"fast_smoke", "FAST SMOKE", &aurora_vita_fast_smoke, kOnOff, 2, ON_OFF, 1},
    {"merge_runs", "FAST STRIPS", &g_mergeRuns, kOnOff, 2, ON_OFF, 1},
    {"fast_tex", "FAST TEXCOORDS (NEXT START)", &g_fastTex, kGxThread, 3, FAST_TEX, 1, -1, -1, 0},
    {"fast_imm_light", "FAST VERTEX LIGHTING", &aurora_vita_fast_imm_light, kOnOff, 2, ON_OFF, 1},
    {"fast_vertices", "FAST VERTICES", &aurora_vita_fast_vertices, kOnOff, 2, ON_OFF, 1},
    {"weather_fit", "FAST WEATHER QUADS", &aurora_vita_weather_fit_reuse, kOnOff, 2, ON_OFF, 1},
    {"fast_state", "FAST WORKER STATE", &aurora_vita_fast_state, kOnOff, 2, ON_OFF, 1},
    {"fixed_world_tev", "FIXED WORLD SHADER", &g_fixedWorldTev, kOnOff, 2, ON_OFF, 0},
    {"float_indirect2", "FLOAT INDIRECT (NEXT START)", &g_floatIndirect, kFloatInd, 3, FLOAT_IND, 2},
    {"float_indirect_native", "FLOAT INDIRECT NATIVE (NEXT START)", &g_floatIndirectNative, kOnOff, 2, ON_OFF, 1},
    {"fog", "FOG (NEXT START)", &g_fog, kGxThread, 3, FOG_MODE, 1, -1, -1, 0},
    {"fog_per_vertex", "FOG PER VERTEX (NEXT START)", &g_fogPerVertex, kOnOff, 2, ON_OFF, 1},
    {"gpu_hw_profile", "GPU HW PROFILE (NEXT START, PLUGIN)", &g_gpuHwProfile, kOnOff, 2, ON_OFF, 0},
    {"gpu_profile", "GPU PROFILE AUTO (SLOW, LOG)", &g_gpuProfile, kProfileSets, 3, PROFILE, 0},
    {"gpu_program_profile", "GPU PROFILE PROGRAMS (SLOW, LOG)", (volatile int*)&aurora_vita_gpu_program_profile, kOnOff, 2, ON_OFF, 0},
    {"gpu_timing", "GPU TIMING (SLOW, LOG)", &g_gpuTiming, kOnOff, 2, ON_OFF, 0},
    {"grass_density", "GRASS DENSITY", &tww_vita_grass_density, kDensities, 3, PERCENT, 100, -1, 25},
    {"grass_palette", "GRASS PALETTE", &tww_vita_grass_palette, kOnOff, 2, ON_OFF, 1},
    {"particle_groups", "GROUP PARTICLES", &tww_vita_particle_groups, kOnOff, 2, ON_OFF, 1},
    {"gx_batch", "GX BATCH", &g_gxBatch, kBatch, 3, KBYTES, 16},
    {"gx_queue", "GX QUEUE", &g_gxQueue, kQueue, 2, FRAMES, 1},
    {"gx_thread", "GX THREAD (NEXT START)", &g_gxThread, kGxThread, 3, GX_MODE, 2},
    {"begin_census", "GXBEGIN CENSUS (LOG)", &aurora_vita_begin_census, kOnOff, 2, ON_OFF, 1},
    {"native_room", "GXM DIRECT", &g_nativeRoom, kNativeGxm, 4, WINDFALL_GXM, 3, 0},  // 02.55: WORLD by default
    {"half_colour", "HALF PRECISION COLOUR (NEXT START)", &g_halfColour, kOnOff, 2, ON_OFF, 1, -1, -1, 0},
    {"hidden_actors", "HIDE ACTORS BEHIND SCENERY", &tww_vita_hidden_actors, kOnOff, 2, ON_OFF, 1},
    {"indirect_lod", "INDIRECT DETAIL LEVEL (NEXT START)", &aurora_vita_indirect_lod, kOnOff, 2, ON_OFF, 1},
    {"magma_batch", "LAVA BUBBLES IN ONE DRAW", &tww_vita_magma_batch, kOnOff, 2, ON_OFF, 1},
    {"light_quads", "LIGHT QUADS", &aurora_vita_light_quads, kOnOff, 2, ON_OFF, 1},
    {"line_groups", "LINE GROUPS", &aurora_vita_line_groups, kOnOff, 2, ON_OFF, 1},
    {"link_anm_nowait", "LINK ANIMATIONS WITHOUT WAITING", &tww_vita_link_anm_nowait, kOnOff, 2, ON_OFF, 1},
    {"link_native", "LINK NATIVE", &tww_vita_link_native, kOnOff, 2, ON_OFF, 1},
    {"list_census", "LIST CENSUS (LOG)", &aurora_vita_list_census, kOnOff, 2, ON_OFF, 0},
    {"cloud_lowres", "LOW-RES CLOUDS", &tww_vita_cloud_lowres, kOnOff, 2, ON_OFF, 1},
    {"lowres_fire2", "LOW-RES FIRE", &g_lowresFire, kOnOff, 2, ON_OFF, 0},
    {"lowres_mist", "LOW-RES MIST", &g_lowresMist, kOnOff, 2, ON_OFF, 1},
    {"lowres_mist_blur", "LOW-RES MIST WITH BLUR", &tww_vita_mist_blur, kOnOff, 2, ON_OFF, 1},
    {"lowres_sky2", "LOW-RES SKY (TEST)", &g_lowresSky, kOnOff, 2, ON_OFF, 0},
    {"masked_no_fog", "MASKED NO FOG", &aurora_vita_masked_no_fog, kOnOff, 2, ON_OFF, 1},
    {"material_bp_filter", "MATERIAL BP FILTER", &aurora_vita_material_bp_filter, kOnOff, 2, ON_OFF, 1},
    {"colour_merge", "MERGE COLOUR-ONLY DRAWS", &g_colourMerge, kOnOff, 2, ON_OFF, 1},
    {"tex_swap_join", "MERGE PARTICLE TEXTURES", &g_texSwapJoin, kOnOff, 2, ON_OFF, 1},
    {"tex_id_merge", "MERGE SAME-TEXTURE DRAWS", &g_texIdMerge, kOnOff, 2, ON_OFF, 1},
    {"mist_one_pass", "MIST IN ONE PASS", &tww_vita_mist_one_pass, kOnOff, 2, ON_OFF, 1},
    {"gd_own_lock", "MODEL LISTS WITHOUT OS LOCK", &tww_vita_gd_own_lock, kOnOff, 2, ON_OFF, 1},
    {"model_recorder2", "MODELS ON TWO CORES", &tww_vita_model_recorder, kOnOff, 2, ON_OFF, 1},
    {"native_patches", "NATIVE ANIMATED PATCHES", &aurora_vita_native_patches, kOnOff, 2, ON_OFF, 1},
    {"native_arrays", "NATIVE ARRAY LISTS", &aurora_vita_native_arrays, kOnOff, 2, ON_OFF, 1},
    {"native_blocks", "NATIVE BLOCKS", &aurora_vita_native_blocks, kOnOff, 2, ON_OFF, 1},
    {"native_depth_filter", "NATIVE DEPTH FILTER", &aurora_vita_native_depth_filter, kOnOff, 2, ON_OFF, 1},
    {"native_fire", "NATIVE FIRE", &aurora_vita_native_fire, kOnOff, 2, ON_OFF, 1},
    {"native_fog", "NATIVE FOG", &aurora_vita_native_fog, kOnOff, 2, ON_OFF, 1},
    {"native_late_texture", "NATIVE LATE TEXTURE", &aurora_vita_native_late_texture, kOnOff, 2, ON_OFF, 1},
    {"native_lines", "NATIVE LINES (HAIR, STRINGS)", &aurora_vita_native_lines, kOnOff, 2, ON_OFF, 1},
    {"native_xf", "NATIVE MATRICES", &aurora_vita_native_xf, kOnOff, 2, ON_OFF, 1},
    {"native_notex", "NATIVE NO-TEXTURE QUADS", &aurora_vita_native_notex, kOnOff, 2, ON_OFF, 1},
    {"particle_native", "NATIVE PARTICLES", &aurora_vita_native_particles, kOnOff, 2, ON_OFF, 1},
    {"n2d_cache", "NATIVE QUAD CACHE", &aurora_vita_n2d_cache, kOnOff, 2, ON_OFF, 1},
    {"native_range_fog", "NATIVE RANGE FOG", &aurora_vita_native_range_fog, kOnOff, 2, ON_OFF, 1},
    {"ripple_native", "NATIVE RIPPLES", &tww_vita_ripple_native, kOnOff, 2, ON_OFF, 1},
    {"native_ropes", "NATIVE ROPES", &aurora_vita_native_ropes, kOnOff, 2, ON_OFF, 1},
    {"native_skinned", "NATIVE SKINNED MODELS (NEXT AREA)", &g_nativeSkinned, kOnOff, 2, ON_OFF, 1},
    {"native_smoke", "NATIVE SMOKE", &aurora_vita_native_smoke, kOnOff, 2, ON_OFF, 1},
    {"native_state_lists", "NATIVE STATE LISTS", &aurora_vita_native_state_lists, kOnOff, 2, ON_OFF, 1},
    {"native_stages", "NATIVE TEV STAGES", &aurora_vita_native_stages, kOnOff, 2, ON_OFF, 1},
    {"native_xlu", "NATIVE TRANSLUCENT SHAPES", &g_nativeXlu, kOnOff, 2, ON_OFF, 1},
    {"native_lighting", "NATIVE VERTEX LIGHTING", &aurora_vita_native_lighting, kOnOff, 2, ON_OFF, 1},
    {"weather_native", "NATIVE WEATHER (RAIN/SNOW)", &tww_vita_weather_native, kOnOff, 2, ON_OFF, 1},
    {"demo_one_pass", "ONE LOGIC PASS IN CUTSCENES", &tww_vita_demo_one_pass, kOnOff, 2, ON_OFF, 1},
    {"efb_copy_pairs", "PAIR FRAMEBUFFER COPIES", &g_efbCopyPairs, kOnOff, 2, ON_OFF, 0},
    {"param_buffer", "PARAM BUFFER (NEXT START)", &g_paramBuffer, kParamBuffers, 3, MEGABYTES, 16},
    {"picto_photos", "PICTO BOX PHOTOS", &tww_vita_picto_photos, kOnOff, 2, ON_OFF, 1},
    {"plant_batch", "PLANT BATCH", &tww_vita_plant_batch, kOnOff, 2, ON_OFF, 1},
    {"prepared_cache", "PREPARED LOOKUP CACHE", &aurora_vita_prepared_cache, kOnOff, 2, ON_OFF, 1},
    {"prepared_materials2", "PREPARED MATERIALS", &g_preparedMaterials, kOnOff, 2, ON_OFF, 1},
    {"prepared_shapes", "PREPARED ROOM SHAPES", &g_preparedShapes, kOnOff, 2, ON_OFF, 1, 0},
    {"n2d_same_skip", "QUAD CACHE SAME-VALUE SKIP", &aurora_vita_n2d_same_skip, kOnOff, 2, ON_OFF, 1},
    {"real_shadows", "REAL SHADOWS", &tww_vita_real_shadows, kShadowModes, 3, SHADOWS, 1, -1, 0},
    {"reflect_once", "REFLECTIONS ONCE (GANON)", &tww_vita_reflect_once, kOnOff, 2, ON_OFF, 1},
    {"list_memo2", "REMEMBER MATERIAL LISTS", &aurora_vita_list_memo, kOnOff, 2, ON_OFF, 0},
    {"native_tex_memo", "REMEMBER NATIVE TEXTURES", &g_nativeTexMemo, kOnOff, 2, ON_OFF, 1},
    {"pipe_memo", "REMEMBER PIPELINES", &aurora_vita_pipe_memo, kOnOff, 2, ON_OFF, 1},
    {"render_thread", "RENDER THREAD", &g_renderThread, kOnOff, 2, ON_OFF, 1},
    {"room_arrays", "RESIDENT ROOM GEOMETRY", &g_roomArrays, kOnOff, 2, ON_OFF, 1, 0},
    {"material_bindings", "REUSE MATERIAL BINDINGS", &g_materialBindings, kOnOff, 2, ON_OFF, 1, 0},
    {"prepared_shape_cdram", "ROOM SHAPES CDRAM", &g_preparedShapeCdram, kOnOff, 2, ON_OFF, 1, 0},
    {"save_state", "SAVE STATE (UP+R / DOWN+L)", &g_saveState, kOnOff, 2, ON_OFF, 1},
    {"shader_reserve", "SHADER COMPILER RESERVE", &aurora_vita_compiler_reserve, kOnOff, 2, ON_OFF, 1},
    {"shader_dictionary", "SHADER DICTIONARY (LOG)", (volatile int*)&aurora_vita_shader_dictionary, kOnOff, 2, ON_OFF, 0},
    {"shader_lab2", "SHADER LAB (NEXT START)", &g_shaderLab, kOnOff, 2, ON_OFF, 0},
    {"shader_notice", "SHADER NOTICE", &g_shaderNotice, kOnOff, 2, ON_OFF, 1},
    {"shader_test", "SHADER TEST (NEXT START)", &g_shaderTest, kShaderTests, 7, SHADER_TEST, 0},
    {"compile_two_cores", "SHADERS ON TWO CORES (NEXT START)", &aurora_vita_compile_two_cores, kOnOff, 2, ON_OFF, 1},
    {"shadow_clear_rect", "SHADOW CLEAR RECT", &tww_vita_shadow_clear_rect, kOnOff, 2, ON_OFF, 1},
    {"shadow_merge_front", "SHADOW MERGE FRONT", &tww_vita_shadow_merge_front, kOnOff, 2, ON_OFF, 1},
    {"shadow_scissor2", "SHADOW SCISSOR", &tww_vita_shadow_scissor, kScissorModes, 3, SCISSOR, 2},
    {"shadow_half_rate", "SHADOW SHAPES EVERY 2ND FRAME", &tww_vita_shadow_half_rate, kOnOff, 2, ON_OFF, 1},
    {"shadow_offscreen", "SHADOWS IN OWN TARGET", &tww_vita_shadow_offscreen, kOnOff, 2, ON_OFF, 1},
    {"tex_alias", "SHARE TEXTURE READS", &g_texAlias, kOnOff, 2, ON_OFF, 1},
    {"wake_batch", "SHIP WAKE IN ONE DRAW", &tww_vita_wake_batch, kOnOff, 2, ON_OFF, 1},
    {"short_shaders", "SHORT SHADERS (NEXT START)", &g_shortShaders, kOnOff, 2, ON_OFF, 1},
    {"skin_nowait", "SKINNED MODELS WITHOUT WAITING", &tww_vita_skin_nowait, kOnOff, 2, ON_OFF, 1},
    {"skip_display_copy", "SKIP DISPLAY COPY", &aurora_vita_skip_display_copy, kOnOff, 2, ON_OFF, 1},
    {"skip_empty_scenes", "SKIP EMPTY SCENES", &aurora_vita_skip_empty_scenes, kOnOff, 2, ON_OFF, 1},
    {"skip_final_depth", "SKIP FINAL DEPTH STORE", &aurora_vita_skip_final_depth, kOnOff, 2, ON_OFF, 1},
    {"skip_intro", "SKIP INTRO (NEXT START)", &g_skipIntro, kOnOff, 2, ON_OFF, 0},
    {"skip_matrix_arrays", "SKIP MATRIX ARRAYS", &aurora_vita_skip_matrix_arrays, kOnOff, 2, ON_OFF, 1},
    {"noop_alpha_test", "SKIP NO-OP ALPHA TEST", &aurora_vita_noop_alpha_test, kOnOff, 2, ON_OFF, 1},
    {"skip_offscreen", "SKIP OFF-SCREEN SHAPES", &aurora_vita_skip_offscreen, kOnOff, 2, ON_OFF, 1},
    {"bp_filter", "SKIP REPEATED GX STATE", &g_bpFilter, kOnOff, 2, ON_OFF, 1},
    {"skip_unused_copies", "SKIP UNUSED COPIES", &g_skipUnusedCopies, kOnOff, 2, ON_OFF, 1},
    {"skip_videos", "SKIP VIDEOS WITH START", &g_skipVideos, kOnOff, 2, ON_OFF, 1},
    {"sky_late", "SKY AFTER GROUND", &aurora_vita_sky_late, kOnOff, 2, ON_OFF, 1},
    {"sky_alpha_skip", "SKY CLOUDS ALPHA SKIP", &tww_vita_sky_alpha_skip, kOnOff, 2, ON_OFF, 1},
    {"sky_nowait", "SKY WITHOUT WAITING", &tww_vita_sky_nowait, kOnOff, 2, ON_OFF, 1},
    {"sleeping_threads", "SLEEPING THREADS", &tww_vita_sleeping_threads, kOnOff, 2, ON_OFF, 1},
    {"solid_first2", "SOLID BEFORE CUTOUTS", &aurora_vita_solid_first, kOnOff, 2, ON_OFF, 0},
    {"particle_sort", "SORT ADDITIVE PARTICLES", &tww_vita_particle_sort, kOnOff, 2, ON_OFF, 1},
    {"sound_buffer", "SOUND BUFFER", &tww_vita_sound_buffer, kSoundBuffers, 3, MILLISECONDS, 40},
    {"sparse_depth_peek", "SPARSE DEPTH PEEK", &aurora_vita_sparse_depth_peek, kOnOff, 2, ON_OFF, 1},
    {"star_batch", "STARS IN ONE DRAW", &tww_vita_star_batch, kOnOff, 2, ON_OFF, 1},
    {"static_plants", "STATIC PLANT BATCHES", &tww_vita_static_plants, kOnOff, 2, ON_OFF, 1},
    {"static_texture_reuse2", "STATIC TEXTURE REUSE", &g_staticTextureReuse, kOnOff, 2, ON_OFF, 1},
    {"stencil_shadows", "STENCIL SHADOWS", &tww_vita_stencil_shadows, kOnOff, 2, ON_OFF, 1},
    {"study_tour", "STUDY TOUR (AUTO, ~20 MIN)", &g_studyTour, kOnOff, 2, ON_OFF, 0},
    {"title_sparkle", "TITLE SPARKLE", &g_titleSparkle, kOnOff, 2, ON_OFF, 1},
    {"guest_writes", "TRACK TEXTURE WRITES", &g_guestWrites, kOnOff, 2, ON_OFF, 1},
    {"trim_particles", "TRIM PARTICLES", &aurora_vita_trim_particles, kOnOff, 2, ON_OFF, 1},
    {"weather_batch", "WEATHER BATCH", &tww_vita_weather_batch, kOnOff, 2, ON_OFF, 1},
    {"worker_helper2", "WORKER HELPER", &aurora_vita_worker_helper, kOnOff, 2, ON_OFF, 0}, // 03.84: OFF, no gain (03.83 log)
    {"worker_samples", "WORKER SAMPLES (LOG)", &tww_vita_samples, kOnOff, 2, ON_OFF, 1},
};
constexpr int kCount = int(sizeof kItems / sizeof kItems[0]);
constexpr int kBasicCount = 3; // SHOW FPS, RESOLUTION, SCREEN: the ones a player may want
volatile int g_submenu = 0;
const int kNone[] = {0};
// 04.24: options of SwitchWaker itself (pc_controls.h, pc_qol.h), all off by default as there: the original game.
volatile int g_aimGyro, g_gyroSense = 100, g_aimStick, g_aimInvert, g_cameraInvertX, g_cameraInvertY;
volatile int g_qol[PC_QOLS], g_cameraShake, g_heatHaze;
const int kSenses[] = {100, 150, 200, 300, 50};
const int kSails[] = {0, PC_QOL_SAIL_WIND, PC_QOL_SAIL_SWIFT, PC_QOL_SAIL_BRISK};
const Item kControls[] = {
    {"aim_gyro", "AIM WITH GYROSCOPE", &g_aimGyro, kOnOff, 2, ON_OFF, 0},
    {"aim_right_stick", "AIM WITH RIGHT STICK", &g_aimStick, kOnOff, 2, ON_OFF, 0},
    {"gyro_sense", "GYROSCOPE SENSITIVITY", &g_gyroSense, kSenses, 5, SENSE, 100},
    {"camera_invert_x", "INVERT CAMERA LEFT/RIGHT", &g_cameraInvertX, kOnOff, 2, ON_OFF, 0},
    {"camera_invert_y", "INVERT CAMERA UP/DOWN", &g_cameraInvertY, kOnOff, 2, ON_OFF, 0},
    {"aim_invert_y", "INVERT STICK AIM UP/DOWN", &g_aimInvert, kOnOff, 2, ON_OFF, 0},
};
const Item kExtras[] = {
    {"camera_shake", "CAMERA SHAKE", &g_cameraShake, kOnOff, 2, ON_OFF, 0},
    {"qol_fast_ballad", "FAST BALLAD OF GALES", &g_qol[PC_QOL_FAST_BALLAD], kOnOff, 2, ON_OFF, 0},
    {"qol_fast_blocks", "FAST BLOCK PUSHING", &g_qol[PC_QOL_FAST_BLOCKS], kOnOff, 2, ON_OFF, 0},
    {"qol_fast_climb", "FAST CLIMBING AND CRAWLING", &g_qol[PC_QOL_FAST_CLIMB], kOnOff, 2, ON_OFF, 0},
    {"qol_fast_grapple", "FAST GRAPPLING HOOK", &g_qol[PC_QOL_FAST_GRAPPLE], kOnOff, 2, ON_OFF, 0},
    {"qol_fast_roll", "FAST ROLL", &g_qol[PC_QOL_FAST_ROLL], kOnOff, 2, ON_OFF, 0},
    {"qol_fix_bugs", "FIX BUGS OF THE ORIGINAL", &g_qol[PC_QOL_FIX_BUGS], kOnOff, 2, ON_OFF, 0},
    {"qol_free_boat", "FREE BOAT (NO STORY LIMITS)", &g_qol[PC_QOL_FREE_BOAT], kOnOff, 2, ON_OFF, 0},
    {"qol_reveal_chart", "FULL SEA CHART", &g_qol[PC_QOL_REVEAL_CHART], kOnOff, 2, ON_OFF, 0},
    {"heat_haze", "HEAT HAZE", &g_heatHaze, kOnOff, 2, ON_OFF, 0},
    {"qol_instant_text", "INSTANT TEXT (HOLD CIRCLE)", &g_qol[PC_QOL_INSTANT_TEXT], kOnOff, 2, ON_OFF, 0},
    {"qol_skip_intro", "NEW GAME WITHOUT THE LEGEND", &g_qol[PC_QOL_SKIP_INTRO], kOnOff, 2, ON_OFF, 0},
    {"qol_no_song_replay", "NO SONG REPLAYS", &g_qol[PC_QOL_NO_SONG_REPLAY], kOnOff, 2, ON_OFF, 0},
    {"qol_sail", "SAIL", &g_qol[PC_QOL_SAIL], kSails, 4, SAIL, 0},
    {"qol_tingle_chests", "TINGLE CHESTS WITH ANY BOMB", &g_qol[PC_QOL_TINGLE_CHESTS], kOnOff, 2, ON_OFF, 0},
    {"qol_swing_turn", "TURN WHILE SWINGING", &g_qol[PC_QOL_SWING_TURN], kOnOff, 2, ON_OFF, 0},
};
constexpr int kControlCount = int(sizeof kControls / sizeof kControls[0]);
constexpr int kExtraCount = int(sizeof kExtras / sizeof kExtras[0]);
void apply_switchwaker()
{
    pc_aim_gyro_set(g_aimGyro);
    pc_aim_gyro_sens_set(float(g_gyroSense) / 100.0f);
    pc_aim_right_stick_set(g_aimStick);
    pc_aim_invert_y_set(g_aimInvert);
    pc_camera_invert_x_set(g_cameraInvertX);
    pc_camera_invert_y_set(g_cameraInvertY);
    pc_camera_shake_set(g_cameraShake);
    pc_heat_haze_set(g_heatHaze);
    static const char* const kSailValues[] = {"0", "swift", "brisk", "wind"};
    for (int i = 0; i < PC_QOLS; ++i) {
        const int value = g_qol[i];
        pc_qol_set(pc_qol_key(PcQol(i)), i == PC_QOL_SAIL ? kSailValues[value & 3] : value ? "1" : "0");
    }
}
const Item kMainItems[] = {
    kItems[0],
    kItems[1],
    kItems[2],
    {"@controls", "CONTROLS", &g_submenu, kNone, 1, SUBMENU, 0},
    {"@extras", "GAME OPTIONS", &g_submenu, kNone, 1, SUBMENU, 0},
    {"", "ADVANCED SETTINGS", &g_submenu, kNone, 1, SUBMENU, 0},
};

// 02.92: the cheats menu. TIME OF DAY is an action (not saved): choosing an hour jumps to it.
const int kWeathers[] = {0, 1, 2, 3, 4, 5, 6};
const int kHours[] = {-1, 6, 9, 12, 15, 18, 21, 0, 3};
const int kSpeeds[] = {1, 10, 60};
// Same order as kVitaTeleports in d_kankyo.cpp (switchwaker-vita-cheats.patch).
const char* const kPlaceNames[] = {"CHOOSE", "WINDFALL", "DRAGON ROOST CAVE", "GOHMA", "FOREST HAVEN",
                                   "FORBIDDEN WOODS", "KALLE DEMOS", "TOWER OF THE GODS", "GOHDAN",
                                   "FORSAKEN FORTRESS", "HYRULE CASTLE", "EARTH TEMPLE", "JALHALLA",
                                   "WIND TEMPLE", "MOLGERA", "GANON TOWER", "PUPPET GANON", "GANONDORF",
                                   "OUTSET ISLAND"};
constexpr int kPlaceCount = int(sizeof kPlaceNames / sizeof kPlaceNames[0]);
const int kPlaces[kPlaceCount] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
const int kClothes[] = {0, 1, 3, 4, 5, 2}; // 04.18: 3-5 the hero's in red, blue and purple
// 04.17: the first kCheatBasic rows, then the ones that can spoil a saved game (ADVANCED CHEATS).
const Item kCheats[] = {
    {"clock_speed", "CLOCK SPEED", &tww_vita_cheat_clock_speed, kSpeeds, 3, SPEED, 1},
    {"cheat_wind", "FAVOURABLE WIND", &tww_vita_cheat_wind, kOnOff, 2, ON_OFF, 0},
    {"health", "INFINITE HEALTH", &tww_vita_cheat_health, kOnOff, 2, ON_OFF, 0},
    {"ammo", "INFINITE MAGIC AND AMMO", &tww_vita_cheat_ammo, kOnOff, 2, ON_OFF, 0},
    {"clothes", "LINK CLOTHES", &tww_vita_cheat_clothes, kClothes, 6, CLOTHES, 0},
    {"freeze_time", "STOP THE CLOCK", &tww_vita_cheat_freeze_time, kOnOff, 2, ON_OFF, 0},
    {"time", "TIME OF DAY", &tww_vita_cheat_time, kHours, 9, HOUR, -1},
    {"weather", "WEATHER", &tww_vita_cheat_weather, kWeathers, 7, WEATHER, 0},
    {"all_songs", "ALL WIND WAKER SONGS", &tww_vita_cheat_songs, kOnOff, 2, ON_OFF, 0},
    {"inventory", "FULL INVENTORY (ALL UPGRADES)", &tww_vita_cheat_inventory, kOnOff, 2, ON_OFF, 0},
    {"gallery", "NINTENDO GALLERY COMPLETE", &tww_vita_cheat_gallery, kOnOff, 2, ON_OFF, 0},
    {"final_bosses", "PUPPET GANON AND GANONDORF FLAG", &tww_vita_cheat_final_bosses, kOnOff, 2, ON_OFF, 0},
    {"teleport", "TELEPORT (CROSS/SQUARE: GO)", &tww_vita_cheat_teleport, kPlaces, kPlaceCount, PLACE, 0},
};
constexpr int kCheatCount = int(sizeof kCheats / sizeof kCheats[0]);
constexpr int kCheatBasic = 8;
const Item kMainCheats[] = {
    kCheats[0], kCheats[1], kCheats[2], kCheats[3], kCheats[4], kCheats[5], kCheats[6], kCheats[7],
    {"", "ADVANCED CHEATS", &g_submenu, kNone, 1, SUBMENU, 0},
};
constexpr char kCheatFile[] = "ux0:data/tww/cheats.txt";

// The open menu's list.
struct MenuList {
    const char* title;
    const Item* items;
    int count;
};
const MenuList kSettingsMenu{"SETTINGS", kMainItems, kBasicCount + 3};
const MenuList kControlMenu{"CONTROLS", kControls, kControlCount};
const MenuList kExtraMenu{"GAME OPTIONS", kExtras, kExtraCount};
// 04.23: ADVANCED SETTINGS shows what a player may want to change, and what is new. The rest are the port's own techniques,
// settled long ago: they keep their default, whatever settings.txt says, unless ux0:data/tww/developer.txt exists.
const char* const kShownKeys[] = {
    "audio", "auto_mips", "cloud_lowres", "cmpr_clear", "compile_two_cores", "core_layout", "cut_grass_leaves2",
    "demo_realtime", "draw_distance", "draw_overlap", "event_realtime", "extra_staging", "fast_anim", "fast_collision",
    "fog", "copy_filter", "grass_density", "hidden_actors", "lowres_fire2", "lowres_mist",
    "lowres_mist_blur", "mist_one_pass", "model_recorder2", "native_ropes", "picto_photos", "real_shadows",
    "save_state", "shader_notice", "shadow_half_rate", "short_shaders", "skip_intro", "skip_videos", "sky_nowait", "sound_buffer",
    "stencil_shadows", "study_tour", "title_sparkle", "worker_samples",
};
bool g_developer;
bool listed(const Item& it)
{
    if (g_developer || &it < kItems + kBasicCount)
        return true;
    for (const char* key : kShownKeys)
        if (!std::strcmp(key, it.key))
            return true;
    return false;
}
Item g_advancedItems[kCount];
MenuList kAdvancedMenu{"ADVANCED SETTINGS", g_advancedItems, 0};
void list_advanced()
{
    SceIoStat st;
    g_developer = sceIoGetstat("ux0:data/tww/developer.txt", &st) >= 0;
    int n = 0;
    for (int i = kBasicCount; i < kCount; ++i)
        if (listed(kItems[i]))
            g_advancedItems[n++] = kItems[i];
    kAdvancedMenu.count = n;
}
const MenuList kCheatMenu{"CHEATS", kMainCheats, kCheatBasic + 1};
const MenuList kAdvancedCheatMenu{"ADVANCED CHEATS", kCheats + kCheatBasic, kCheatCount - kCheatBasic};
const MenuList* volatile g_menu = &kSettingsMenu;
int g_settingsSelected, g_settingsTop, g_advancedSelected, g_advancedTop, g_cheatSelected, g_cheatTop, g_advancedCheatSelected;

volatile bool g_open;
volatile int g_selected;
volatile int g_top;  // the first row shown
uint32_t g_prev;
bool g_waitRelease;  // after closing: buttons stay away from the game until let go

void save()
{
    const SceUID file = sceIoOpen(kFile, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (file < 0)
        return;
    // 03.59: 1024 bytes no longer held every setting (~1.7 KB): the tail was cut and the
    // offset ran past the buffer. Bigger buffer, and stop at the end instead of running over.
    static char text[8192];
    int length = std::snprintf(text, sizeof text,
        "%s# SwitchWaker Vita settings. The in-game menu (D-pad right + Square) writes this file.\n",
        kDefaultsTag);
    for (const Item& it : kItems) {
        if (!listed(it))
            continue;
        const int room = int(sizeof text) - length;
        const int n = std::snprintf(text + length, room, "%s=%d\n", it.key, *it.value);
        if (n < 0 || n >= room)
            break;
        length += n;
    }
    for (const MenuList* list : {&kControlMenu, &kExtraMenu})
        for (int i = 0; i < list->count && length < int(sizeof text) - 64; ++i)
            length += std::snprintf(text + length, sizeof text - length, "%s=%d\n", list->items[i].key, *list->items[i].value);
    sceIoWrite(file, text, static_cast<SceSize>(length));
    sceIoClose(file);
}

void save_cheats()
{
    const SceUID file = sceIoOpen(kCheatFile, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (file < 0)
        return;
    char text[512];
    int length = std::snprintf(text, sizeof text, "# SwitchWaker Vita cheats. The in-game menu (D-pad left + Circle) writes this file.\n");
    for (const Item& it : kCheats)
        if (it.value != &tww_vita_cheat_time && it.value != &tww_vita_cheat_teleport)
            length += std::snprintf(text + length, sizeof text - length, "%s=%d\n", it.key, *it.value);
    sceIoWrite(file, text, static_cast<SceSize>(length));
    sceIoClose(file);
}

void load_cheats()
{
    const SceUID file = sceIoOpen(kCheatFile, SCE_O_RDONLY, 0);
    if (file < 0)
        return;
    char text[512];
    const int length = sceIoRead(file, text, sizeof text - 1);
    sceIoClose(file);
    text[length > 0 ? length : 0] = '\0';
    for (const Item& it : kCheats) {
        if (it.value == &tww_vita_cheat_time || it.value == &tww_vita_cheat_teleport)
            continue;
        char key[40];
        std::snprintf(key, sizeof key, "\n%s=", it.key);
        const char* at = std::strstr(text, key);
        int value = 0;
        if (at && std::sscanf(at + std::strlen(key), "%d", &value) == 1)
            for (int k = 0; k < it.count; ++k)
                if (it.choices[k] == value)
                    *it.value = value;
    }
}

void step(const Item& it, int dir)
{
    int i = 0;
    while (i < it.count && it.choices[i] != *it.value)
        ++i;
    if (i == it.count)
        i = 0;
    i = (i + dir + it.count) % it.count;
    *it.value = it.choices[i];
    pc::writef(2, "vita-menu %s=%d\n", it.key, *it.value);
    if (g_menu == &kCheatMenu || g_menu == &kAdvancedCheatMenu) {
        if (it.value == &tww_vita_cheat_time)
            ++tww_vita_cheat_time_serial;
        if (it.value != &tww_vita_cheat_teleport)
            save_cheats();
        return;
    }
    if (g_menu == &kControlMenu || g_menu == &kExtraMenu) {
        apply_switchwaker();
        save();
        return;
    }
    if (it.value == &g_showFps)
        aurora_vita_show_fps = g_showFps;
    if (it.value == &g_asyncShaders)
        aurora_vita_set_async_shaders(g_asyncShaders);
    if (it.value == &g_blendTest)
        aurora_vita_set_blend_test(g_blendTest);
    if (it.value == &g_copyFilter)
        aurora_vita_set_copy_filter(g_copyFilter);
    if (it.value == &g_lowresMist)
        tww_vita_mist_lowres = g_lowresMist ? 4 : 0;
    if (it.value == &g_lowresSky)
        tww_vita_sky_lowres = g_lowresSky ? 2 : 0;
    if (it.value == &g_lowresFire)
        tww_vita_fire_lowres = g_lowresFire ? 2 : 0;
    if (it.value == &g_nativeXlu)
        aurora_vita_set_native_xlu(g_nativeXlu);
    if (it.value == &g_nativeSkinned)
        tww_vita_native_skinned = g_nativeSkinned;
    if (it.value == &g_bpFilter)
        aurora_vita_set_bp_filter(g_bpFilter);
    if (it.value == &g_asyncOffscreen)
        aurora_vita_set_async_offscreen(g_asyncOffscreen);
    if (it.value == &g_renderThread)
        aurora_vita_set_render_thread(g_renderThread);
    if (it.value == &g_gpuTiming || it.value == &g_gpuProfile || it.value == (volatile int*)&aurora_vita_gpu_program_profile)
        vita_apply_gpu_profile();
    if (it.value == &g_mergeRuns)
        aurora_vita_set_merge_runs(g_mergeRuns);
    if (it.value == &g_colourMerge)
        aurora_vita_set_colour_merge(g_colourMerge);
    if (it.value == &g_texIdMerge)
        aurora_vita_set_tex_id_merge(g_texIdMerge);
    if (it.value == &g_texSwapJoin)
        aurora_vita_set_tex_swap_join(g_texSwapJoin);
    if (it.value == &g_texAlias)
        aurora_vita_set_tex_alias(g_texAlias);
    if (it.value == &g_nativeTexMemo)
        aurora_vita_set_native_tex_memo(g_nativeTexMemo);
    if (it.value == &g_guestWrites)
        aurora_vita_set_guest_tracking(g_guestWrites);
    if (it.value == &g_gxQueue)
        aurora_vita_set_gx_queue(g_gxQueue);
    if (it.value == &g_gxBatch)
        aurora_vita_set_publish_batch(g_gxBatch * 1024);
    if (it.value == &g_fastArrays)
        aurora_vita_set_fast_arrays(g_fastArrays);
    if (it.value == &g_roomArrays)
        aurora_vita_set_room_arrays(g_roomArrays);
    if (it.value == &g_materialBindings)
        aurora_vita_set_material_bindings(g_materialBindings);
    if (it.value == &g_staticTextureReuse)
        aurora_vita_set_static_texture_reuse(g_staticTextureReuse);
    if (it.value == &g_asyncDepthPeek)
        aurora_vita_set_async_depth_peek(g_asyncDepthPeek);
    if (it.value == &g_preparedMaterials)
        aurora_vita_set_prepared_materials(g_preparedMaterials);
    if (it.value == &g_nativeRoom)
        aurora_vita_set_native_room(g_nativeRoom);
    if (it.value == &g_fixedWorldTev) {
        aurora_vita_set_fixed_world_tev(g_fixedWorldTev);
        pc::writef(2, "vita-fixed-world-tev-toggle mode=%d\n", g_fixedWorldTev);
    }
    if (it.value == &g_efbCopyPairs) {
        aurora_vita_set_efb_copy_pairs(g_efbCopyPairs);
        pc::writef(2, "vita-efb-copy-pairs-toggle mode=%d\n", int(g_efbCopyPairs));
    }
    if (it.value == &g_preparedShapes)
        aurora_vita_set_prepared_shapes(g_preparedShapes);
    if (it.value == &g_preparedShapeCdram)
        aurora_vita_set_prepared_shape_cdram(g_preparedShapeCdram);
    if (it.value == &g_extraStaging)
        aurora_vita_set_extra_staging(g_extraStaging);
    if (it.value == &g_earlyStaging)
        aurora_vita_set_early_staging(g_earlyStaging);
    save();
}

// ---- drawing: a 5x7 font, scaled 2x, straight into the display buffer
struct Glyph {
    char c;
    uint8_t rows[7];
};
const Glyph kFont[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}}, {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}},
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}}, {'%', {0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}, {'/', {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}},
    {':', {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}}, {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}}, {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}}, {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}}, {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}}, {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}}, {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}}, {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}}, {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}}, {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}}, {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}}, {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}}, {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}}, {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}}, {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}}, {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}}, {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}}, {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}}, {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
    {'?', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
};

const uint8_t* glyph(char c)
{
    if (c >= 'a' && c <= 'z')
        c = char(c - 'a' + 'A');
    for (const Glyph& g : kFont)
        if (g.c == c)
            return g.rows;
    return kFont[0].rows;
}

constexpr int kScale = 2, kCellW = 6 * kScale, kLineH = 10 * kScale;
constexpr int kRowsShown = 18;  // rows on the screen at once; the list scrolls past them (as in sms-vita)

struct Canvas {
    volatile uint32_t* pixels;
    unsigned stride, width, height;
    uint32_t color;  // A8B8G8R8: 0xAABBGGRR

    void rect(int x, int y, int w, int h) const
    {
        const int x1 = x + w < int(width) ? x + w : int(width);
        const int y1 = y + h < int(height) ? y + h : int(height);
        for (int yy = y < 0 ? 0 : y; yy < y1; ++yy)
            for (int xx = x < 0 ? 0 : x; xx < x1; ++xx)
                pixels[unsigned(yy) * stride + unsigned(xx)] = color;
    }

    void text(int x, int y, const char* s) const
    {
        for (; *s; ++s, x += kCellW) {
            const uint8_t* g = glyph(*s);
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 5; ++col)
                    if (g[row] & (0x10 >> col))
                        rect(x + col * kScale, y + row * kScale, kScale, kScale);
        }
    }
};

} // namespace

// 04.22: a message on a plain screen, before the graphics start; returns when a button is pressed and released.
extern "C" void tww_vita_notice(const char* const* lines, int count)
{
    constexpr unsigned W = 960, H = 544, Size = 2u << 20;
    const SceUID block = sceKernelAllocMemBlock("tww_notice", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, Size, nullptr);
    void* base = nullptr;
    if (block < 0 || sceKernelGetMemBlockBase(block, &base) < 0)
        return;
    Canvas c{static_cast<volatile uint32_t*>(base), W, W, H, 0xff201008};
    c.rect(0, 0, W, H);
    c.color = 0xffffffff;
    for (int i = 0; i < count; ++i)
        c.text((int(W) - int(std::strlen(lines[i])) * kCellW) / 2, int(H) / 2 - count * 14 + i * 28, lines[i]);
    SceDisplayFrameBuf frame{};
    frame.size = sizeof frame;
    frame.base = base;
    frame.pitch = W;
    frame.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    frame.width = W;
    frame.height = H;
    sceDisplaySetFrameBuf(&frame, SCE_DISPLAY_SETBUF_NEXTFRAME);
    for (bool released = false, pressed = false;;) {
        sceDisplayWaitVblankStart();
        SceCtrlData pad{};
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons == 0) {
            if (pressed)
                break;
            released = true;
        } else if (released)
            pressed = true;
    }
}

namespace {
// Display callback thread (core 3): reads the menu state, writes nothing back.
// 04.10: a line at the bottom of the screen for two seconds (vita_state.cpp).
volatile bool g_skipPrompt = false; // 04.17
uint32_t g_skipPromptMs = 0;
const char* volatile g_message = nullptr;
volatile uint32_t g_messageMs = 0;

void draw_menu(void* address, unsigned stride, unsigned width, unsigned height)
{
    if (tww_vita_video_skip) { // 04.17: the scene goes by unseen
        Canvas c{static_cast<volatile uint32_t*>(address), stride, width, height, 0xff000000};
        c.rect(0, 0, int(width), int(height));
        const char* text = "SKIPPING THE VIDEO...";
        c.color = 0xffffffff;
        c.text((int(width) - int(std::strlen(text)) * kCellW) / 2, int(height) / 2 - 7, text);
        return;
    }
    if (!g_open) {
        if (g_skipPrompt) {
            Canvas c{static_cast<volatile uint32_t*>(address), stride, width, height, 0};
            const char* lines[2] = {"SKIP THIS VIDEO?", "CROSS: SKIP   CIRCLE: BACK"};
            const int w = int(std::strlen(lines[1])) * kCellW + 40, x = (int(width) - w) / 2, y = int(height) - 100;
            c.color = 0xff1ac0f2;
            c.rect(x - 2, y - 2, w + 4, 64);
            c.color = 0xff301010;
            c.rect(x, y, w, 60);
            c.color = 0xffffffff;
            for (int i = 0; i < 2; ++i)
                c.text((int(width) - int(std::strlen(lines[i])) * kCellW) / 2, y + 12 + i * 22, lines[i]);
        }
        if (const char* message = g_message) {
            if (uint32_t(sceKernelGetProcessTimeWide() / 1000) - g_messageMs < 2000u) {
                Canvas c{static_cast<volatile uint32_t*>(address), stride, width, height, 0};
                const int tw = int(std::strlen(message)) * kCellW + 16;
                const int x = (int(width) - tw) / 2, y = int(height) - 46;
                c.color = 0xff181818;
                c.rect(x, y, tw, 24);
                c.color = 0xffffffff;
                c.text(x + 8, y + 5, message);
            } else
                g_message = nullptr;
        }
        // 04.27: some objects are missing while their shaders compile, the first time in each place. The last count
        // stays for a second, so that it does not flicker between one program and the next.
        if (g_shaderNotice) {
            static int shown = 0;
            static uint32_t since = 0;
            const uint32_t now = uint32_t(sceKernelGetProcessTimeWide() / 1000);
            if (const int waiting = aurora_vita_shaders_waiting()) {
                shown = waiting;
                since = now;
            } else if (now - since > 1000u)
                shown = 0;
            if (shown) {
                Canvas c{static_cast<volatile uint32_t*>(address), stride, width, height, 0};
                char line[40];
                std::snprintf(line, sizeof line, "COMPILING SHADERS: %d", shown);
                const int tw = int(std::strlen(line)) * kCellW + 8;
                c.color = 0xff181818;
                c.rect(8, int(height) - 26, tw, 18);
                c.color = 0xffffffff;
                c.text(12, int(height) - 24, line);
            }
        }
        // Under Aurora's FPS counter: the render size in use (with AUTO, its current step).
        if (g_showFps) {
            Canvas c{static_cast<volatile uint32_t*>(address), stride, width, height, 0};
            char res[32];
            const int percent = g_resolution ? g_resolution : g_autoPercent;
            std::snprintf(res, sizeof res, "%d%% %uX%u%s", percent, aurora_vita_efb_width(), aurora_vita_efb_height(),
                          aurora_vita_shaders_compiling() ? " SHADERS" : "");
            const int tw = int(std::strlen(res)) * kCellW + 8;
            const int x = (int(width) - tw) / 2;
            c.color = 0xff181818;
            c.rect(x, 24, tw, 18);
            c.color = g_resolution ? 0xffffffff : 0xff99e6ff;  // AUTO in yellow
            c.text(x + 4, 26, res);
        }
        return;
    }
    Canvas c{static_cast<volatile uint32_t*>(address), stride, width, height, 0};
    const MenuList& menu = *g_menu;
    const int listCount = menu.count;
    const int shown = listCount < kRowsShown ? listCount : kRowsShown;
    const int top = g_top;
    const int x0 = 40, y0 = 30, pad = 14, valueCol = 34 * kCellW;
    const int w = 52 * kCellW + 2 * pad, h = (shown + 5) * kLineH + 2 * pad;
    c.color = 0xff301010;
    c.rect(x0, y0, w, h);
    c.color = 0xff1ac0f2;
    c.text(x0 + pad, y0 + pad, menu.title);
    if (shown < listCount) {  // where the shown rows are in the list
        char where[32];
        std::snprintf(where, sizeof where, "%d-%d OF %d", top + 1, top + shown, listCount);
        c.color = 0xffb3b3b3;
        c.text(x0 + w - pad - int(std::strlen(where)) * kCellW, y0 + pad, where);
    }
    const int selected = g_selected;
    for (int i = top; i < top + shown; ++i) {
        const Item& it = menu.items[i];
        const int y = y0 + pad + (i - top + 1) * kLineH + kLineH / 2;
        if (i == selected) {
            c.color = 0xff994d33;
            c.rect(x0 + pad / 2, y - 3, w - pad, kLineH);
        }
        c.color = 0xffffffff;
        c.text(x0 + pad, y, it.label);
        char v[24];
        if (it.shown == ON_OFF)
            std::snprintf(v, sizeof v, "%s", *it.value ? "ON" : "OFF");
        else if (it.shown == SUBMENU)
            std::snprintf(v, sizeof v, "CROSS: OPEN");
        else if (it.shown == ASPECT)
            std::snprintf(v, sizeof v, "%s", *it.value ? "16:9" : "4:3");
        else if (it.shown == SHADER_TEST)
            std::snprintf(v, sizeof v, "%s", *it.value == 6 ? "FOG FIXED Z" : *it.value == 5 ? "FOG NO RANGE" : *it.value == 4 ? "NO FOG" : *it.value == 3 ? "NO TEXTURES" : *it.value == 2 ? "NO ALPHA" : *it.value ? "GREY" : "OFF");
        else if (it.shown == FOG_MODE)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "OFF" : *it.value ? "FAST" : "FULL");
        else if (it.shown == FAST_TEX)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "VERTEX" : *it.value ? "PIXEL" : "OFF");
        else if (it.shown == SHADOWS)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "LIMIT 2" : *it.value ? "FULL" : "OFF");
        else if (it.shown == CORES)
            std::snprintf(v, sizeof v, "%s", *it.value ? (tww_vita_core3 ? "MH3 4 CORES" : "MH3 3 CORES") : "CLASSIC");
        else if (it.shown == KBYTES)
            std::snprintf(v, sizeof v, *it.value ? "%d KB" : "OFF", *it.value);
        else if (it.shown == FRAMES)
            std::snprintf(v, sizeof v, "%d FRAME%s", *it.value, *it.value == 1 ? "" : "S");
        else if (it.shown == WINDFALL_GXM)
        {
            static constexpr const char* modes[] = {"OFF", "BACKGROUNDS", "COMBINED", "WORLD"};
            std::snprintf(v, sizeof v, "%s", modes[*it.value]);
        }
        else if (it.shown == WEATHER)
        {
            static constexpr const char* weathers[] = {"GAME", "SUN", "CLOUDS", "LIGHT RAIN", "RAIN", "STORM", "THUNDER"};
            std::snprintf(v, sizeof v, "%s", weathers[*it.value]);
        }
        else if (it.shown == FLOAT_IND)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "ALL" : *it.value ? "ONE STAGE" : "OFF");
        else if (it.shown == OVERLAP)
            std::snprintf(v, sizeof v, "%s", *it.value == 0 ? "OFF" : *it.value == 1 ? "SERIAL" : "ON");
        else if (it.shown == LEAVES)
        {
            static constexpr const char* modes[] = {"HIDDEN", "TINY", "LIMITED", "FULL"};
            std::snprintf(v, sizeof v, "%s", modes[*it.value]);
        }
        else if (it.shown == MILLISECONDS && *it.value == 0)
            std::snprintf(v, sizeof v, "OFF");
        else if (it.shown == MILLISECONDS)
            std::snprintf(v, sizeof v, "%d MS", *it.value);
        else if (it.shown == SCISSOR)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "FOOTPRINT" : *it.value ? "RECEIVERS" : "OFF");
        else if (it.shown == MEGABYTES)
            std::snprintf(v, sizeof v, "%d MB", *it.value);
        else if (it.shown == PROFILE)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "CLOUDS" : *it.value ? "ALL" : "OFF");
        else if (it.shown == SPEED)
            std::snprintf(v, sizeof v, "X%d", *it.value);
        else if (it.shown == PLACE)
            std::snprintf(v, sizeof v, "%s", kPlaceNames[*it.value]);
        else if (it.shown == CLOTHES)
        {
            static constexpr const char* clothes[] = {"GAME", "HERO GREEN", "START OF GAME", "HERO RED", "HERO BLUE", "HERO PURPLE"};
            std::snprintf(v, sizeof v, "%s", clothes[*it.value]);
        }
        else if (it.shown == HOUR)
        {
            if (*it.value < 0)
                std::snprintf(v, sizeof v, "KEEP");
            else
                std::snprintf(v, sizeof v, "%02d:00", *it.value);
        }
        else if (it.shown == SENSE)
            std::snprintf(v, sizeof v, "%d%%", *it.value);
        else if (it.shown == SAIL)
            std::snprintf(v, sizeof v, "%s", *it.value == PC_QOL_SAIL_WIND ? "WIND BEHIND" : *it.value == PC_QOL_SAIL_SWIFT ? "SWIFT"
                                             : *it.value == PC_QOL_SAIL_BRISK ? "BRISK" : "ORIGINAL");
        else if (it.shown == GX_MODE)
            std::snprintf(v, sizeof v, "%s", *it.value == 2 ? "FULL" : *it.value ? "ON" : "OFF");
        else if (*it.value == 0)
            std::snprintf(v, sizeof v, "AUTO %d%%", g_autoPercent);
        else
            std::snprintf(v, sizeof v, "%d%%", *it.value);
        c.color = *it.value != it.def ? 0xff66ff66 : 0xff999999;  // green: changed from the default
        c.text(x0 + pad + valueCol, y, v);
    }
    char info[64];
    if (&menu == &kAdvancedMenu)
        std::snprintf(info, sizeof info, "LEAVE THESE ALONE TO PLAY. GREEN: CHANGED");
    else if (&menu == &kControlMenu)
        std::snprintf(info, sizeof info, "AIMING: BOW, HOOKS, BOOMERANG, TELESCOPE, PHOTOS");
    else if (&menu == &kExtraMenu)
        std::snprintf(info, sizeof info, "ALL OFF: THE ORIGINAL GAME");
    else if (&menu == &kAdvancedCheatMenu)
        std::snprintf(info, sizeof info, "THESE CAN SPOIL A SAVED GAME");
    else
        std::snprintf(info, sizeof info, "RENDER %uX%u", aurora_vita_efb_width(), aurora_vita_efb_height());
    c.color = 0xffb3b3b3;
    c.text(x0 + pad, y0 + pad + (shown + 2) * kLineH, info);
    c.text(x0 + pad, y0 + pad + (shown + 3) * kLineH + kLineH / 2, (&menu == &kAdvancedMenu || &menu == &kAdvancedCheatMenu || &menu == &kControlMenu || &menu == &kExtraMenu) ? "CROSS/RIGHT: CHANGE  LEFT: BACK  CIRCLE: RETURN"
                                                                              : "CROSS/RIGHT: CHANGE  LEFT: BACK  CIRCLE: CLOSE");
    c.text(x0 + pad, y0 + pad + (shown + 4) * kLineH + kLineH / 2, "L/R: PAGE UP/DOWN");
}
} // namespace

// Start-up: the saved choices, applied before Aurora creates its targets.
extern "C" void tww_vita_menu_message(const char* text)
{
    g_messageMs = uint32_t(sceKernelGetProcessTimeWide() / 1000);
    g_message = text;
}

extern "C" void tww_vita_settings_load()
{
    for (const Item& it : kItems)
        *it.value = it.def;
    list_advanced();
    for (const MenuList* list : {&kControlMenu, &kExtraMenu})
        for (int i = 0; i < list->count; ++i)
            *list->items[i].value = list->items[i].def;

    const SceUID file = sceIoOpen(kFile, SCE_O_RDONLY, 0);
    if (file >= 0) {
        // 04.10: 2048 bytes no longer held the file: the settings past it went back to their default at each start.
        static char text[8192];
        const int length = sceIoRead(file, text, sizeof text - 1);
        sceIoClose(file);
        text[length > 0 ? length : 0] = '\0';
        // Older versions saved every row, including untouched defaults.
        unsigned profile = 0;
        std::sscanf(text, "# perf_defaults=%u", &profile);
        const auto previousDefault = profile < sizeof kPreviousDefaults / sizeof kPreviousDefaults[0]
            ? kPreviousDefaults[profile] : nullptr;
        for (char* line = text; line && *line;) {
            char* next = std::strchr(line, '\n');
            if (next)
                *next++ = '\0';
            for (const Item& it : kItems) {
                const size_t n = std::strlen(it.key);
                if (std::strncmp(line, it.key, n) || line[n] != '=' || !listed(it))
                    continue;
                int value = 0;
                if (std::sscanf(line + n + 1, "%d", &value) != 1)
                    continue;
                const int oldDefault = previousDefault ? it.*previousDefault : -1;
                if (oldDefault >= 0 && value == oldDefault)
                    value = it.def;
                if (it.shown == PERCENT)  // 0 (AUTO) or any percent from a hand-edited file
                    *it.value = value <= 0 ? 0 : value < 25 ? 25 : value > 100 ? 100 : value;
                else {
                    // Only a listed choice (GX THREAD has 0/1/2); anything else keeps the default.
                    for (int k = 0; k < it.count; ++k)
                        if (it.choices[k] == value)
                            *it.value = value;
                }
            }
            for (const MenuList* list : {&kControlMenu, &kExtraMenu})
                for (int i = 0; i < list->count; ++i) {
                    const Item& it = list->items[i];
                    const size_t n = std::strlen(it.key);
                    int value = 0;
                    if (std::strncmp(line, it.key, n) || line[n] != '=' || std::sscanf(line + n + 1, "%d", &value) != 1)
                        continue;
                    for (int k = 0; k < it.count; ++k)
                        if (it.choices[k] == value)
                            *it.value = value;
                }
            line = next;
        }
    }
    apply_switchwaker();
    g_studyTour = 0;
    save();
    load_cheats();
    pc::writef(2, "vita-settings-0423 advanced_rows=%d of %d developer=%d\n", kAdvancedMenu.count, kCount - kBasicCount, int(g_developer));
    pc::writef(2, "vita-cheats all_songs=%d weather=%d freeze_time=%d inventory=%d\n", int(tww_vita_cheat_songs),
               int(tww_vita_cheat_weather), int(tww_vita_cheat_freeze_time), int(tww_vita_cheat_inventory));
    aurora_vita_show_fps = g_showFps;
    aurora_vita_set_efb_scale(unsigned(g_resolution ? g_resolution : g_autoPercent));
    aurora_vita_set_float_tev(g_floatTev);
    aurora_vita_set_half_colour(g_halfColour);
    pc::writef(2, "vita-settings-0237 half_colour=%d async_depth_peek=%d\n", int(g_halfColour), int(g_asyncDepthPeek));
    aurora_vita_set_gx_thread(g_gxThread);
    aurora_vita_set_async_shaders(g_asyncShaders);
    aurora_vita_set_cmpr_bc1(g_cmprBc1);
    vita_apply_gpu_profile();
    aurora_vita_set_blend_test(g_blendTest);
    aurora_vita_set_copy_filter(g_copyFilter);
    tww_vita_mist_lowres = g_lowresMist ? 4 : 0;
    tww_vita_sky_lowres = g_lowresSky ? 2 : 0;
    pc::writef(2, "vita-settings-0286 lowres_sky=%d\n", int(g_lowresSky));
    tww_vita_fire_lowres = g_lowresFire ? 2 : 0;
    pc::writef(2, "vita-settings-0274 lowres_fire=%d\n", int(g_lowresFire));
    pc::writef(2, "vita-settings-0246 blend_test=%d copy_filter=%d lowres_mist=%d\n", int(g_blendTest), int(g_copyFilter), int(g_lowresMist));
    aurora_vita_set_native_xlu(g_nativeXlu);
    tww_vita_native_skinned = g_nativeSkinned;
    pc::writef(2, "vita-settings-0248 native_xlu=%d native_skinned=%d\n", int(g_nativeXlu), int(g_nativeSkinned));
    aurora_vita_set_bp_filter(g_bpFilter);
    pc::writef(2, "vita-settings-0252 bp_filter=%d\n", int(g_bpFilter));
    aurora_vita_set_async_offscreen(g_asyncOffscreen);
    pc::writef(2, "vita-settings-0253 async_offscreen=%d\n", int(g_asyncOffscreen));
    aurora_vita_set_render_thread(g_renderThread);
    pc::writef(2, "vita-settings-0254 render_thread=%d\n", int(g_renderThread));
    pc::writef(2, "vita-settings-0256 shadow_offscreen=%d\n", tww_vita_shadow_offscreen);
    pc::writef(2, "vita-settings-0257 shadow_half_rate=%d\n", tww_vita_shadow_half_rate);
    pc::writef(2, "vita-settings-0262 demo_realtime=%d\n", tww_vita_demo_realtime);
    pc::writef(2, "vita-settings-0263 colour_merge=%d\n", g_colourMerge);
    pc::writef(2, "vita-settings-0272 tex_id_merge=%d\n", g_texIdMerge);
    pc::writef(2, "vita-settings-0291 tex_swap_join=%d\n", g_texSwapJoin);
    pc::writef(2, "vita-settings-0278 native_tex_memo=%d\n", g_nativeTexMemo);
    pc::writef(2, "vita-settings-0282 guest_writes=%d auto_diag=%d\n", g_guestWrites, tww_vita_auto_diag);
    aurora_vita_set_shader_test(g_shaderTest);
    aurora_vita_set_short_tev(g_shortShaders);
    aurora_vita_set_fast_texcoords(g_fastTex);
    aurora_vita_set_float_indirect(g_floatIndirect);
    aurora_vita_set_float_indirect_native(g_floatIndirectNative);
    aurora_vita_set_fog_per_vertex(g_fogPerVertex);
    aurora_vita_set_tex_alias(g_texAlias);
    aurora_vita_set_auto_mips(g_autoMips);
    aurora_vita_razor_enabled = 0;
    aurora_vita_gpucap_enabled = g_gpuHwProfile;
    aurora_vita_param_buffer_mb = g_paramBuffer;
    pc::writef(2, "vita-settings-0299 gpu_hw_profile=%d param_buffer_mb=%d\n", g_gpuHwProfile, g_paramBuffer);
    pc::writef(2, "vita-settings-0350 carry_cleared_depth=%d masked_no_fog=%d shadow_clear_rect=%d shadow_merge_front=%d shader_dictionary=%d\n", aurora_vita_carry_cleared_depth, aurora_vita_masked_no_fog, tww_vita_shadow_clear_rect, tww_vita_shadow_merge_front, aurora_vita_shader_dictionary);
    pc::writef(2, "vita-settings-0348 async_log=%d sparse_depth_peek=%d\n", tww_vita_async_log, aurora_vita_sparse_depth_peek);
    pc::writef(2, "vita-settings-0347 native_late_texture=%d clear_depth_first=%d\n", aurora_vita_native_late_texture, aurora_vita_clear_depth_first);
    pc::writef(2, "vita-settings-0345 native_lighting=%d native_stages=%d native_range_fog=%d native_fog=%d native_notex=%d native_blocks=%d auto_immediate=%d auto_lists_direct=%d auto_lists=%d weather_batch=%d n2d_same_skip=%d begin_census=%d n2d_cache=%d weather_native=%d noop_alpha_test=%d bulk_vertices=%d fast_vertices=%d native_particles=%d native_patches=%d native_state_lists=%d all_native=%d link_native=%d j2d_native_text=%d shadow_scissor=%d sky_alpha_skip=%d cloud_lowres=%d magma_batch=%d star_batch=%d j2d_flat=%d j2d_shared_tev=%d j2d_native=%d material_bp_filter=%d tex_swap_join=%d\n", aurora_vita_native_lighting, aurora_vita_native_stages, aurora_vita_native_range_fog, aurora_vita_native_fog, aurora_vita_native_notex, aurora_vita_native_blocks, aurora_vita_auto_immediate, aurora_vita_auto_lists_direct, aurora_vita_auto_lists, tww_vita_weather_batch, aurora_vita_n2d_same_skip, aurora_vita_begin_census, aurora_vita_n2d_cache, tww_vita_weather_native, aurora_vita_noop_alpha_test, aurora_vita_bulk_vertices, aurora_vita_fast_vertices, aurora_vita_native_particles, aurora_vita_native_patches, aurora_vita_native_state_lists, tww_vita_all_native, tww_vita_link_native, tww_vita_j2d_native_text, tww_vita_shadow_scissor, tww_vita_sky_alpha_skip, tww_vita_cloud_lowres, tww_vita_magma_batch, tww_vita_star_batch, tww_vita_j2d_flat, tww_vita_j2d_shared_tev, tww_vita_j2d_native, aurora_vita_material_bp_filter, g_texSwapJoin);
    // 03.06: the run-time address of one function, to find the load offset of caller addresses
    // (vita-gx-lists, wait-stack) in the ELF.
    pc::writef(2, "vita-code-addr tww_vita_study_tick=%p\n", reinterpret_cast<void*>(&tww_vita_study_tick));
    pc::writef(2, "vita-settings-0295 auto_mips=%d\n", g_autoMips);
    pc::writef(2, "vita-settings-0270 float_indirect=%d float_indirect_native=%d fog_per_vertex=%d\n", g_floatIndirect, g_floatIndirectNative, g_fogPerVertex);
    aurora_vita_set_fog(g_fog);
    aurora_vita_set_merge_runs(g_mergeRuns);
    aurora_vita_set_colour_merge(g_colourMerge);
    aurora_vita_set_tex_id_merge(g_texIdMerge);
    aurora_vita_set_tex_swap_join(g_texSwapJoin);
    aurora_vita_set_native_tex_memo(g_nativeTexMemo);
    aurora_vita_set_guest_tracking(g_guestWrites);
    aurora_vita_set_gx_queue(g_gxQueue);
    aurora_vita_set_publish_batch(g_gxBatch * 1024);
    aurora_vita_set_fast_arrays(g_fastArrays);
    aurora_vita_set_room_arrays(g_roomArrays);
    aurora_vita_set_material_bindings(g_materialBindings);
    aurora_vita_set_static_texture_reuse(g_staticTextureReuse);
    aurora_vita_set_async_depth_peek(g_asyncDepthPeek);
    aurora_vita_set_prepared_materials(g_preparedMaterials);
    aurora_vita_set_native_room(g_nativeRoom);
    aurora_vita_set_fixed_world_tev(g_fixedWorldTev);
    aurora_vita_set_shader_seed(g_shaderSeed);
    aurora_vita_set_shader_lab(g_shaderLab);
    aurora_vita_set_skip_unused_copies(g_skipUnusedCopies);
    pc::writef(2, "vita-shader-seed mode=%d\n", int(g_shaderSeed));
    aurora_vita_set_efb_copy_pairs(g_efbCopyPairs);
    aurora_vita_set_prepared_shapes(g_preparedShapes);
    aurora_vita_set_prepared_shape_cdram(g_preparedShapeCdram);
    aurora_vita_set_extra_staging(g_extraStaging);
    aurora_vita_set_early_staging(g_earlyStaging);
    g_appliedResolution = g_resolution ? g_resolution : g_autoPercent;
    aurora_vita_overlay_hook = draw_menu;
    pc::writef(2, "vita-settings resolution=%d audio=%d aspect=%s float_tev=%d gx_thread=%d async_shaders=%d skip_intro=%d cmpr_bc1=%d fog=%d fast_tex=%d shader_test=%d show_fps=%d fast_strips=%d gx_queue=%d gx_batch=%d fast_arrays=%d real_shadows=%d grass=%d core_layout=%d\n", g_resolution, g_audio, g_aspect ? "16:9" : "4:3", g_floatTev, g_gxThread, g_asyncShaders, g_skipIntro, g_cmprBc1, g_fog, g_fastTex, g_shaderTest, g_showFps, g_mergeRuns, g_gxQueue, g_gxBatch, g_fastArrays, tww_vita_real_shadows, tww_vita_grass_density, tww_vita_core_layout);
    pc::writef(2, "vita-settings-perf draw_distance=%d room_arrays=%d material_bindings=%d prepared_shapes=%d room_cdram=%d native_room=%d\n",
               tww_vita_draw_distance, g_roomArrays, g_materialBindings, g_preparedShapes,
               g_preparedShapeCdram, g_nativeRoom);
}

// Each frame's wait for a free GPU slot (game thread, after admission).
extern "C" void tww_vita_autores_note(uint64_t now_us, uint64_t wait_us)
{
    static uint64_t last;
    if (last && now_us > last) {
        g_auto.frameUs += now_us - last;
        g_auto.waitUs += wait_us;
    }
    last = now_us;
    if (!g_auto.windowStart)
        g_auto.windowStart = now_us;
    if (now_us - g_auto.windowStart < 1500000 || g_resolution != 0)
        return;
    const uint64_t wait = g_auto.waitUs, frame = g_auto.frameUs;
    g_auto.waitUs = g_auto.frameUs = 0;
    g_auto.windowStart = now_us;
    if (g_auto.settle) {  // the window after a change measures the old size too
        g_auto.settle = false;
        return;
    }
    int step = 0;
    while (step < 4 && kAutoSteps[step] > g_autoPercent)
        ++step;
    const bool busy = frame && wait * 100 > frame * 12;
    const bool veryBusy = frame && wait * 100 > frame * 30;
    if (busy && step < 4) {
        // Two busy windows in a row (or one very busy one): smaller.
        if (veryBusy || ++g_auto.busyWindows >= 2) {
            g_auto.blockedPercent = g_autoPercent;
            g_auto.blockedUntil = now_us + 20000000;
            g_autoPercent = kAutoSteps[step + 1];
            g_auto.busyWindows = 0;
            g_auto.settle = true;
        }
        g_auto.calmWindows = 0;
    } else if (frame && wait * 100 < frame * 2) {
        g_auto.busyWindows = 0;
        const bool blocked = step > 0 && kAutoSteps[step - 1] >= g_auto.blockedPercent && now_us < g_auto.blockedUntil;
        if (++g_auto.calmWindows >= 4 && step > 0 && !blocked) {  // ~6 s with the GPU idle: larger
            g_autoPercent = kAutoSteps[step - 1];
            g_auto.calmWindows = 0;
            g_auto.settle = true;
        }
    } else {
        g_auto.calmWindows = 0;
        g_auto.busyWindows = 0;
    }
}

// Between frames (game thread): a new resolution rebuilds the render targets.
// 16:9: SwitchWaker's widescreen code (COS_ASPECT, pc_aspect.h) draws an anamorphic
// picture into the 640x480 EFB; Aurora's 16:9 policy renders it into a 16:9 target
// and presents it across the whole screen.
// Read by the game's audio code (SwitchWaker patched so muting is a run-time choice).
extern "C" bool tww_vita_audio_muted() { return g_audio == 0; }
extern "C" bool tww_vita_title_sparkle() { return g_titleSparkle != 0; }
extern "C" bool tww_vita_skip_intro() { return g_skipIntro != 0; }


extern "C" void tww_vita_aspect_setup()
{
    setenv("COS_ASPECT", g_aspect ? "16:9" : "4:3", 1);
}

extern "C" void tww_vita_settings_frame()
{
    static bool policySet;
    if (!policySet) {
        policySet = true;
        if (g_aspect)
            AuroraSetViewportPolicy(static_cast<AuroraViewportPolicy>(3)); // mh3 Aurora: AURORA_VIEWPORT_16_9
    }
    const int resolution = g_resolution ? g_resolution : g_autoPercent;
    if (resolution == g_appliedResolution)
        return;
    g_appliedResolution = resolution;
    aurora_vita_apply_efb_scale(unsigned(resolution));
    pc::writef(2, "vita-resolution %d%% render=%ux%u\n", resolution, aurora_vita_efb_width(), aurora_vita_efb_height());
}

// Every pad read: true while the menu has the buttons (the game then sees none).
extern "C" bool tww_vita_menu_pad(uint32_t buttons)
{
    const uint32_t pressed = buttons & ~g_prev;
    g_prev = buttons;
    if (tww_vita_video_skip) // 04.17: vita_pad.cpp presses A for the texts
        return true;
    if (g_skipPrompt) {
        const uint32_t now = uint32_t(sceKernelGetProcessTimeWide() / 1000);
        const bool playing = tww_vita_video_playing() != 0;
        if (playing && (pressed & SCE_CTRL_CROSS)) {
            pc::writef(2, "vita-video-skip start\n");
            tww_vita_video_skip = 1;
        }
        if (!playing || (pressed & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START)) || now - g_skipPromptMs > 8000u) {
            g_skipPrompt = false;
            g_waitRelease = true;
        }
        return true;
    }
    if (!g_open) {
        // 04.10 SAVE STATE: the game sees none of the two buttons until they are let go.
        static bool stateHeld = false;
        constexpr uint32_t kSaveCombo = SCE_CTRL_UP | SCE_CTRL_RTRIGGER, kLoadCombo = SCE_CTRL_DOWN | SCE_CTRL_LTRIGGER;
        if (stateHeld) {
            if (buttons & (kSaveCombo | kLoadCombo))
                return true;
            stateHeld = false;
        }
        if (g_saveState)
            for (const uint32_t combo : {kSaveCombo, kLoadCombo})
                if ((buttons & combo) == combo && (pressed & combo)) {
                    tww_vita_state_request(combo == kSaveCombo ? 1 : 2);
                    stateHeld = true;
                    return true;
                }
        if (g_waitRelease) {
            if (buttons & (SCE_CTRL_CIRCLE | SCE_CTRL_SQUARE | SCE_CTRL_LEFT | SCE_CTRL_RIGHT | SCE_CTRL_CROSS | SCE_CTRL_START))
                return true;
            g_waitRelease = false;
        }
        if (g_skipVideos && (pressed & SCE_CTRL_START) && tww_vita_video_playing()) {
            g_skipPromptMs = uint32_t(sceKernelGetProcessTimeWide() / 1000);
            g_skipPrompt = true;
            return true;
        }
        if ((buttons & SCE_CTRL_RIGHT) && (buttons & SCE_CTRL_SQUARE) && (pressed & (SCE_CTRL_RIGHT | SCE_CTRL_SQUARE))) {
            g_menu = &kSettingsMenu;
            g_selected = g_settingsSelected;
            g_top = g_settingsTop;
            g_open = true;
            pc_milestone("vita-menu-open");
            return true;
        }
        if ((buttons & SCE_CTRL_LEFT) && (buttons & SCE_CTRL_CIRCLE) && (pressed & (SCE_CTRL_LEFT | SCE_CTRL_CIRCLE))) {
            g_menu = &kCheatMenu;
            g_selected = g_cheatSelected;
            g_top = g_cheatTop;
            g_open = true;
            g_prev = buttons | SCE_CTRL_CIRCLE;  // the Circle that opened it does not close it
            pc_milestone("vita-cheats-open");
            return true;
        }
        return false;
    }
    if ((pressed & SCE_CTRL_CIRCLE) && (g_menu == &kControlMenu || g_menu == &kExtraMenu)) { // 04.24
        g_top = 0;
        g_selected = kBasicCount + (g_menu == &kExtraMenu ? 1 : 0);
        g_menu = &kSettingsMenu;
        return true;
    }
    if ((pressed & SCE_CTRL_CIRCLE) && g_menu == &kAdvancedMenu) { // 04.10: back to the short list
        g_advancedSelected = g_selected;
        g_advancedTop = g_top;
        g_top = 0;
        g_selected = kBasicCount + 2;
        g_menu = &kSettingsMenu;
        return true;
    }
    if ((pressed & SCE_CTRL_CIRCLE) && g_menu == &kAdvancedCheatMenu) { // 04.17
        g_advancedCheatSelected = g_selected;
        g_top = 0;
        g_selected = kCheatBasic;
        g_menu = &kCheatMenu;
        return true;
    }
    if (pressed & SCE_CTRL_CIRCLE) {
        if (g_menu == &kCheatMenu) {
            g_cheatSelected = g_selected;
            g_cheatTop = g_top;
        } else {
            g_settingsSelected = g_selected;
            g_settingsTop = g_top;
        }
        g_open = false;
        g_waitRelease = true;
        tww_vita_pgo_dump("menu");  // PGO training build only
        return true;
    }
    const int listCount = g_menu->count;
    int selected = g_selected;
    if (pressed & SCE_CTRL_UP)
        selected = (selected + listCount - 1) % listCount;
    if (pressed & SCE_CTRL_DOWN)
        selected = (selected + 1) % listCount;
    if (pressed & SCE_CTRL_LTRIGGER)  // a page up or down
        selected = selected >= kRowsShown ? selected - kRowsShown : 0;
    if (pressed & SCE_CTRL_RTRIGGER)
        selected = selected + kRowsShown < listCount ? selected + kRowsShown : listCount - 1;
    // keep the selected row on the screen
    int top = g_top;
    if (selected < top)
        top = selected;
    if (selected >= top + kRowsShown)
        top = selected - kRowsShown + 1;
    g_top = top;
    g_selected = selected;
    const Item& row = g_menu->items[selected];
    if (row.value == &tww_vita_cheat_teleport) {
        // TELEPORT: left/right choose the place, Cross goes there (the menu closes).
        if (pressed & SCE_CTRL_RIGHT)
            step(row, 1);
        if (pressed & SCE_CTRL_LEFT)
            step(row, -1);
        if (pressed & ~(SCE_CTRL_LEFT | SCE_CTRL_RIGHT | SCE_CTRL_UP | SCE_CTRL_DOWN))
            pc::writef(2, "vita-cheat-teleport-buttons pressed=%08x held=%08x place=%d\n", unsigned(pressed), unsigned(buttons), tww_vita_cheat_teleport);
        // 02.99: Square and START go too (02.98 logs show no Cross press reaching this row).
        if ((pressed & (SCE_CTRL_CROSS | SCE_CTRL_SQUARE | SCE_CTRL_START)) && tww_vita_cheat_teleport > 0) {
            ++tww_vita_cheat_teleport_serial;
            pc::writef(2, "vita-cheat-teleport %s\n", kPlaceNames[tww_vita_cheat_teleport]);
            g_advancedCheatSelected = g_selected;
            g_cheatSelected = kCheatBasic;
            g_cheatTop = 0;
            g_open = false;
            g_waitRelease = true;
        }
        return true;
    }
    if (row.shown == SUBMENU) {
        if (pressed & (SCE_CTRL_CROSS | SCE_CTRL_RIGHT)) {
            // Selection and first row before the list: the overlay draws from another thread.
            g_selected = 0;
            g_top = 0;
            if (g_menu == &kCheatMenu) {
                g_menu = &kAdvancedCheatMenu;
                g_selected = g_advancedCheatSelected;
                return true;
            }
            if (row.key[0] == '@') {
                g_menu = row.key[1] == 'c' ? &kControlMenu : &kExtraMenu;
                return true;
            }
            g_menu = &kAdvancedMenu;
            g_top = g_advancedTop;
            g_selected = g_advancedSelected;
        }
        return true;
    }
    if (pressed & (SCE_CTRL_CROSS | SCE_CTRL_RIGHT))
        step(g_menu->items[selected], 1);
    if (pressed & SCE_CTRL_LEFT)
        step(g_menu->items[selected], -1);
    return true;
}

// 03.06 STUDY TOUR: a fixed walk through the game for a complete performance study. The tour
// moves at the 10-second log windows (vita_gxm_frames.cpp calls tww_vita_study_tick right after
// vita-frames): at each stop it teleports, lets one window load and one settle, then measures two
// BASE windows and one window each with CPU PROFILE OFF (03.10), REAL SHADOWS OFF and RESOLUTION
// 75 % (one change at a time, so each shows what that part costs there). Every window is
// labelled in the log (vita-study) for vita/tools/study_report.py.
extern "C" volatile int tww_vita_study_serial, tww_vita_study_point, tww_vita_study_room;
extern "C" const char* volatile tww_vita_study_stage;
namespace {
struct StudyStop { const char* name; const char* stage; int point; int room; };
const StudyStop kStudyStops[] = {
    {"outset", "sea", 0, 44},
    {"windfall", "sea", 5, 11},
    {"dragon_roost_isle", "sea", 0, 13},
    {"forest_haven_isle", "sea", 0, 41},
    // 03.11: no "tower_gods_sea" (sea 0 26): Link lands in the water there, and in the 03.10 tour
    // no teleport worked afterwards.
    {"forsaken_fort_sea", "sea", 0, 1},
    {"forest_haven", "Omori", 0, 0},
    {"dragon_roost_cave", "M_NewD2", 0, 0},
    {"forbidden_woods", "kindan", 0, 0},
    {"tower_gods", "Siren", 0, 0},
    {"forsaken_fortress", "MajyuE", 0, 0},
    {"hyrule_castle", "Hyrule", 0, 0},
    {"earth_temple", "M_Dai", 0, 0},
    {"wind_temple", "kaze", 0, 0},
    {"ganons_tower", "GanonA", 0, 0},
};
constexpr int kStudyStopCount = int(sizeof kStudyStops / sizeof kStudyStops[0]);
// 03.10: GX QUEUE 2 and EXTRA DRAW BUFFER (no gain anywhere in 03.06) replaced by NO PROFILE: the
// fps without CPU PROFILE, whose timers cost the GX worker ~15-20 ms a frame.
const char* const kStudyWindows[] = {"load", "settle", "base", "base", "no_profile", "no_shadows", "res75"};
constexpr int kStudyWindowCount = int(sizeof kStudyWindows / sizeof kStudyWindows[0]);
int s_studyStop = -1, s_studyWindow = 0;
int s_savedShadows, s_savedResolution, s_savedQueue, s_savedExtra, s_savedProfile;

void study_restore()
{
    tww_vita_real_shadows = s_savedShadows;
    g_resolution = s_savedResolution;
    g_gxQueue = s_savedQueue;
    aurora_vita_set_gx_queue(g_gxQueue);
    g_extraStaging = s_savedExtra;
    aurora_vita_set_extra_staging(g_extraStaging);
    tww_vita_cpu_profile = s_savedProfile;
}

void study_apply(const char* window)
{
    study_restore();
    if (!std::strcmp(window, "no_shadows"))
        tww_vita_real_shadows = 0;
    else if (!std::strcmp(window, "no_profile"))
        tww_vita_cpu_profile = 0;
    else if (!std::strcmp(window, "res75"))
        g_resolution = 75;
    else if (!std::strcmp(window, "queue2")) {
        g_gxQueue = 2;
        aurora_vita_set_gx_queue(2);
    } else if (!std::strcmp(window, "extra_buffer")) {
        g_extraStaging = 1;
        aurora_vita_set_extra_staging(1);
    }
}
} // namespace

extern "C" void tww_vita_study_tick()
{
    if (s_studyStop < 0) {
        if (!g_studyTour)
            return;
        s_savedShadows = tww_vita_real_shadows;
        s_savedResolution = g_resolution;
        s_savedQueue = g_gxQueue;
        s_savedExtra = g_extraStaging;
        s_savedProfile = tww_vita_cpu_profile;
        s_studyStop = 0;
        s_studyWindow = -1;
        pc::writef(2, "vita-study-start stops=%d windows_per_stop=%d shadows=%d resolution=%d queue=%d extra=%d\n", kStudyStopCount,
                   kStudyWindowCount, s_savedShadows, s_savedResolution, s_savedQueue, s_savedExtra);
    } else {
        // The window that just ended.
        const StudyStop& stop = kStudyStops[s_studyStop];
        pc::writef(2, "vita-study stop=%d name=%s window=%s\n", s_studyStop, stop.name, kStudyWindows[s_studyWindow]);
    }
    if (!g_studyTour) {
        study_restore();
        s_studyStop = -1;
        pc::writef(2, "vita-study-end stopped\n");
        return;
    }
    if (++s_studyWindow >= kStudyWindowCount) {
        s_studyWindow = 0;
        if (++s_studyStop >= kStudyStopCount) {
            study_restore();
            s_studyStop = -1;
            g_studyTour = 0;
            pc::writef(2, "vita-study-end complete\n");
            return;
        }
    }
    const StudyStop& stop = kStudyStops[s_studyStop];
    if (s_studyWindow == 0) {
        study_restore();
        tww_vita_study_stage = stop.stage;
        tww_vita_study_point = stop.point;
        tww_vita_study_room = stop.room;
        ++tww_vita_study_serial;
        pc::writef(2, "vita-study-teleport stop=%d name=%s stage=%s point=%d room=%d\n", s_studyStop, stop.name, stop.stage,
                   stop.point, stop.room);
    } else {
        study_apply(kStudyWindows[s_studyWindow]);
    }
}
