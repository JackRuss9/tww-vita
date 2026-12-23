#include <psp2/kernel/sysmem.h>
extern "C" void tww_vita_perf_run_take(unsigned long long *out);
extern "C" void aurora_vita_worker_helper_stats(unsigned* out5);
extern "C" int aurora_vita_worker_helper, tww_vita_sleeping_threads;
extern "C" void tww_vita_log_flush(); // 03.48 vita_game_entry.cpp
#include <malloc.h>
#include <pthread.h>
#include <atomic>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/threadmgr.h>
#include "gpu.h"
#include "pc/pc_harness.h"

#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <exception>

#include <aurora/aurora.h>
#include <aurora/gfx.h>
#include <aurora/fatal.hpp>
#include <aurora/legacy_gx.h>
#include <aurora/vita_host_alloc.hpp>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/threadmgr.h>
extern "C" { volatile int tww_vita_auto_diag = 0; } // 02.82: menu AUTO SLOW-SCENE DIAG

extern "C" unsigned int aurora_vita_presented_frames();
extern "C" void tww_vita_gxm_wait_totals(uint64_t* staging, uint64_t* finish);
extern "C" void aurora_vita_extra_staging_stats(uint32_t* mode, uint32_t* allocated, uint32_t* acquired);
extern "C" void aurora_vita_early_staging_stats(uint32_t* mode, uint32_t* retired);
extern "C" void aurora_vita_room_arrays_stats(uint32_t* mode, uint32_t* draws, uint32_t* stagedBytes, uint32_t* residentBytes);
extern "C" void aurora_vita_material_binding_stats(uint32_t* mode, uint32_t* reused, uint32_t* built);
extern "C" void aurora_vita_static_texture_reuse_stats(uint32_t* mode, uint32_t* reused);
extern "C" void aurora_vita_depth_peek_stats(uint32_t* mode, uint32_t* sync, uint32_t* submitted, uint32_t* completed, uint32_t* sync_us);
extern "C" void aurora_vita_depth_peek_sparse_stats(uint32_t* full, uint32_t* sparse, uint32_t* patches); // 03.48
extern "C" int aurora_vita_sparse_depth_peek;
extern "C" void aurora_vita_material_coverage_stats(uint32_t* stats);
extern "C" void aurora_vita_prepared_material_stats(uint32_t* mode, uint32_t* packets, uint32_t* fallback,
                                                    uint32_t* registers, uint32_t* savedBytes, uint32_t* entries);
extern "C" void aurora_vita_native_room_stats(uint32_t* stats);
extern "C" void aurora_vita_prepared_shape_stats(uint32_t* mode, uint32_t* draws, uint32_t* fallback, uint32_t* bytes,
                                                 uint32_t* cdram_mode, uint32_t* cdram_draws, uint32_t* cdram_bytes);
extern "C" void tww_vita_census_report(int fd, unsigned frames, void (*log)(int, const char *, ...)); // 03.95
extern "C" void tww_vita_census_frame();
extern "C" unsigned tww_vita_audio_late, tww_vita_audio_gap_us, tww_vita_audio_dry; // 03.97 AI.cpp
extern "C" unsigned tww_vita_audio_cuts, tww_vita_audio_cut_frames, tww_vita_audio_stale, tww_vita_audio_waits,
    tww_vita_audio_wait_us, tww_vita_audio_forced, tww_vita_audio_low, tww_vita_audio_dsp_late; // 03.98 AI.cpp, JASDSPBuf.cpp
extern "C" int tww_vita_sound_buffer;
extern "C" int aurora_vita_light_quads;
extern "C" void tww_vita_hidden_log(unsigned frames); // 04.07 vita_hidden.cpp
extern "C" void tww_vita_photo_frame_end(); // 04.06 vita_photo.cpp
extern "C" int aurora_vita_native_smoke, aurora_vita_native_depth_filter; // 04.05
extern "C" void GXVitaNativeSmokeStats(unsigned* out6);
extern "C" void aurora_vita_smoke_draw_stats(uint32_t* out2);
extern "C" int aurora_vita_skip_offscreen;
extern "C" int aurora_vita_fast_state, tww_vita_audio_away; // 04.01
extern "C" unsigned tww_vita_audio_moves, tww_vita_model_recorder_stats[16];
extern "C" int aurora_vita_list_memo, aurora_vita_pipe_memo; // 04.02
extern "C" void aurora_vita_memo_stats(uint32_t* out8);
extern "C" void tww_vita_samples_report(int fd, unsigned frames, void (*log)(int, const char *, ...)); // 04.00 vita_samples.cpp
extern "C" void aurora_vita_offscreen_stats(uint32_t* out3); // 03.99 aurora command_processor.cpp
extern "C" void aurora_vita_light_quad_stats(uint32_t* out3); // 03.98 aurora renderer.cpp
extern "C" void tww_vita_overlap_report(int fd, void (*log)(int, const char *, ...)); // 03.93 vita_overlap.cpp
extern "C" void tww_vita_perf_totals(unsigned long long *out, unsigned int count);
extern "C" unsigned long long aurora_vita_fifo_drain_us();
extern "C" int aurora_vita_gx_thread();
extern "C" void aurora_vita_gx_thread_totals(unsigned long long* workerUs, unsigned long long* waitUs,
                                             unsigned long long* publishes);
extern "C" void tww_vita_settings_frame();
extern "C" void aurora_vita_wall_totals(unsigned long long* out, unsigned count);
extern "C" int aurora_vita_gx_worker_thid();
extern "C" void aurora_vita_census_cmd_take(unsigned long long* out);
extern "C" void aurora_vita_dirty_report(unsigned frames, const char* const* names, void (*sink)(const char*));
extern "C" unsigned aurora_vita_bp_skipped();
extern "C" void aurora_vita_render_thread_stats(unsigned long long* waitUs, unsigned long long* busyUs, unsigned long long* waits);
extern "C" void tww_vita_coverage_report(int fd, unsigned frames, void (*log)(int, const char *, ...));
extern "C" void tww_vita_study_tick();
extern "C" void aurora_vita_census_take(unsigned long long* us, unsigned long long* native, unsigned long long* fallback,
                                        unsigned long long* draws);
extern "C" void tww_vita_cores_frame();
extern "C" void tww_vita_pgo_frame();
extern "C" void tww_vita_autores_note(uint64_t now_us, uint64_t wait_us);

namespace {
SceUID boot_log = -1;
bool first_present_logged;
bool first_frame_admitted;
bool first_frame_submitted;
uint64_t frame_begin_us, total_admission_us, total_game_us, total_submit_us;
uint64_t total_events_us;

void aurora_fatal(const char *message)
{
    probe_log(boot_log, "aurora fatal: %s\n", message);
    pc_exit(1);
}

void aurora_gx_panic(const char *entry)
{
    probe_log(boot_log, "aurora GX panic: %s\n", entry);
    if (boot_log >= 0)
        { tww_vita_log_flush(); sceIoSyncByFd(boot_log, 0); }
    // Aurora still aborts so the Vita records a crash dump.
}

[[noreturn]] void report_terminate() noexcept
{
    const auto exception = std::current_exception();
    if (exception) {
        try {
            std::rethrow_exception(exception);
        } catch (const std::exception &error) {
            probe_log(boot_log, "vita-unhandled-exception: %s\n", error.what());
        } catch (...) {
            probe_log(boot_log, "vita-unhandled-exception: unknown type\n");
        }
    }
    pc_milestone("vita-terminate");
    std::abort();
}

void check_presentation()
{
    if (!first_present_logged && aurora_vita_presented_frames() != 0) {
        first_present_logged = true;
        pc_milestone("vita-first-frame-presented");
    }
}

void aurora_log(AuroraLogLevel level, const char *module, const char *message, unsigned int size)
{
    probe_log(boot_log, "aurora: %s: %.*s\n", module, static_cast<int>(size), message);
    if (level >= LOG_ERROR && boot_log >= 0)
        { tww_vita_log_flush(); sceIoSyncByFd(boot_log, 0); }
}
}

extern "C" int tww_vita_gxm_init(SceUID log, int argc, char **argv)
{
    boot_log = log;
    first_present_logged = false;
    first_frame_admitted = false;
    first_frame_submitted = false;
    std::set_terminate(report_terminate);
    aurora::fatal_handler = aurora_fatal;
    aurora_set_legacy_gx_panic_handler(aurora_gx_panic);
    AuroraConfig config{};
    config.appName = "SwitchWaker";
    config.userPath = "ux0:/data/tww/";
    config.cachePath = config.userPath;
    config.resourcesPath = "app0:/";
    config.desiredBackend = BACKEND_GXM;
    config.windowWidth = SCREEN_WIDTH;
    config.windowHeight = SCREEN_HEIGHT;
    config.mem1Size = 128 * 1024 * 1024;
    config.mem2Size = 16 * 1024 * 1024;
    config.logLevel = LOG_INFO;
    config.logCallback = aurora_log;
    pc_milestone("vita-gxm-init-begin");
    const AuroraInfo info = aurora_initialize(argc, argv, &config);
    if (info.initializationStatus != AURORA_INITIALIZATION_SUCCESS || info.backend != BACKEND_GXM) {
        probe_log(boot_log, "aurora: GXM startup failed: %s\n",
                  info.initializationError ? info.initializationError : "backend unavailable");
        if (boot_log >= 0)
            { tww_vita_log_flush(); sceIoSyncByFd(boot_log, 0); }
        return -1;
    }
    pc_milestone("vita-gxm-ready");
    return 0;
}

extern "C" void pc_frame_begin()
{
    tww_vita_cores_frame();
    tww_vita_pgo_frame();
    aurora::VitaHostAllocScope host_alloc;
    const uint64_t admission_start_us = sceKernelGetSystemTimeWide();
    // The game must only submit GX work once GXM admits the frame.
    for (unsigned int attempt = 0; attempt < 2000; ++attempt) {
        const uint64_t events_start_us = sceKernelGetSystemTimeWide();
        aurora_update();
        total_events_us += sceKernelGetSystemTimeWide() - events_start_us;
        tww_vita_settings_frame();
        if (aurora_begin_frame()) {
            if (!first_frame_admitted) {
                first_frame_admitted = true;
                pc_milestone("vita-first-game-frame-begin");
            }
            check_presentation();
            frame_begin_us = sceKernelGetSystemTimeWide();
            total_admission_us += frame_begin_us - admission_start_us;
            // AUTO follows the GPU: time spent waiting for a free staging set (on
            // whichever thread begins frames), not waits for the GX worker.
            static uint64_t previous_staging_us;
            uint64_t staging_us, finish_us;
            tww_vita_gxm_wait_totals(&staging_us, &finish_us);
            tww_vita_autores_note(frame_begin_us, staging_us - previous_staging_us);
            previous_staging_us = staging_us;
            return;
        }
        sceKernelDelayThread(1000);
    }
    pc_milestone("vita-gxm-frame-admission-timeout");
    pc_exit(1);
}

// Watchdog: a frame that does not end within 15 s is logged, so a black screen
// in a log tells a hang (no lines) from slow work (shader compiles, loads).
static std::atomic<unsigned> g_framesEnded{0};
static std::atomic<const char*> g_lastMilestone{"start"};

extern "C" void tww_vita_watchdog_note(const char* milestone) { g_lastMilestone.store(milestone); }

static void* watchdog_main(void*)
{
    unsigned last = g_framesEnded.load();
    unsigned stalled = 0;
    for (;;) {
        sceKernelDelayThread(5 * 1000 * 1000);
        const unsigned now = g_framesEnded.load();
        if (now != last) {
            last = now;
            stalled = 0;
            continue;
        }
        stalled += 5;
        if (stalled >= 15 && stalled % 15 == 0) {
            probe_log(boot_log, "vita-watchdog no frame ended for %u s (frames=%u, last milestone %s)\n", stalled, now,
                      g_lastMilestone.load());
            if (boot_log >= 0)
                { tww_vita_log_flush(); sceIoSyncByFd(boot_log, 0); }
        }
    }
    return nullptr;
}

static void start_watchdog()
{
    static bool started;
    if (started)
        return;
    started = true;
    pthread_t thread;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 16 * 1024);
    pthread_create(&thread, &attr, watchdog_main, nullptr);
    pthread_attr_destroy(&attr);
}

extern "C" void aurora_vita_scene_totals(unsigned long long *scenes, unsigned long long *pixels,
                                         unsigned long long *depthPasses);
extern "C" unsigned long long aurora_vita_tex_copies();
extern "C" void aurora_vita_efb_copy_pair_stats(uint32_t* mode, uint32_t* pairs);
extern "C" void aurora_vita_world_geometry_stats(uint32_t* stats);
extern "C" void aurora_vita_fixed_world_tev_stats(uint32_t* stats);
extern "C" void aurora_vita_log_waits(unsigned frames);
extern "C" void aurora_vita_log_gpu_scenes();
extern "C" void aurora_vita_program_profile_step(void (*sink)(const char*), unsigned frames); // 03.53
extern "C" void aurora_vita_shader_dictionary_step(void (*sink)(const char*), unsigned frames); // 03.60
extern "C" unsigned aurora_vita_float_indirect_native_built(); // 03.63
extern "C" void aurora_vita_razor_report(void (*sink)(const char* line));
static void razor_sink(const char* line) { probe_log(boot_log, "%s", line); }
extern "C" void aurora_vita_set_gpu_profile_skip(int skip);
extern "C" void aurora_vita_set_gpu_timing(int enabled);
extern "C" const char* aurora_vita_gpu_profile_skip_name(int skip);
extern "C" int aurora_vita_gpu_profile_skip();
extern "C" int aurora_vita_gpu_profile_skip_count();
extern "C" int tww_vita_gpu_profile;
extern "C" int aurora_vita_sky_late, aurora_vita_solid_first, aurora_vita_skip_empty_scenes, aurora_vita_skip_display_copy, aurora_vita_skip_final_depth;
extern "C" unsigned aurora_vita_order_stats[15];
extern "C" int tww_vita_shadow_scissor, tww_vita_sky_alpha_skip;
extern "C" unsigned tww_vita_shadow_scissor_draws, tww_vita_shadow_scissor_full, tww_vita_shadow_scissor_skipped;
extern "C" unsigned long long tww_vita_shadow_scissor_area_ppm;
extern "C" int tww_vita_shadow_clear_rect; // 03.56
extern "C" unsigned tww_vita_shadow_near_clipped; // 03.57
extern "C" int tww_vita_shadow_merge_front, tww_vita_shadow_merge_state; // 03.58
extern "C" unsigned tww_vita_shadow_front_merged;
extern "C" const unsigned char* tww_vita_shadow_mat(int i, unsigned* size, const char** name);
extern "C" unsigned tww_vita_shadow_full_overflow, tww_vita_shadow_full_behind, tww_vita_shadow_volume_fallback,
    tww_vita_shadow_clear_scissored, tww_vita_shadow_max_points;
extern "C" unsigned tww_vita_vrkumo_frames, tww_vita_vrkumo_sprites[2], tww_vita_vrkumo_skipped;
extern "C" unsigned long long tww_vita_vrkumo_area_milli[2];
extern "C" int tww_vita_cloud_lowres;
extern "C" unsigned tww_vita_cloud_lowres_frames, tww_vita_cloud_lowres_skipped;
extern "C" int tww_vita_cloud_fit; // 03.67
extern "C" unsigned long long tww_vita_sky_cpu_us[4]; // 03.68 d_kankyo_wether.cpp
extern "C" unsigned tww_vita_cloud_fit_frames, tww_vita_cloud_fit_full, tww_vita_cloud_fit_empty;
extern "C" unsigned long long tww_vita_cloud_fit_area_milli;
extern "C" int tww_vita_magma_batch;
extern "C" unsigned tww_vita_magma_frames, tww_vita_magma_batched, tww_vita_magma_single;
extern "C" int tww_vita_star_batch;
extern "C" unsigned tww_vita_star_frames, tww_vita_star_count, tww_vita_star_draws;
extern "C" int tww_vita_j2d_flat;
extern "C" unsigned tww_vita_j2d_flat_quads;
extern "C" int tww_vita_j2d_shared_tev;
extern "C" unsigned tww_vita_j2d_shared_quads;
extern "C" int tww_vita_j2d_native;
extern "C" unsigned tww_vita_j2d_native_quads;
extern "C" int tww_vita_j2d_native_text;
extern "C" int tww_vita_link_native;
extern "C" unsigned tww_vita_link_native_calls, tww_vita_link_native_model_count, tww_vita_all_native_calls;
extern "C" int tww_vita_all_native;
extern "C" void aurora_vita_native_material_stats(uint32_t* out);
extern "C" void GXVitaNativeParticleStats(uint32_t* out14);
extern "C" void aurora_vita_patcher_usage(unsigned* out4); // 03.23
extern "C" unsigned aurora_vita_fast_vertex_writes, aurora_vita_bulk_draws, aurora_vita_bulk_bytes; // 03.31
extern "C" int aurora_vita_fast_vertices, aurora_vita_bulk_vertices;
extern "C" unsigned tww_vita_weather_quads, tww_vita_weather_gx_quads; // 03.32
extern "C" int tww_vita_weather_native, aurora_vita_noop_alpha_test;
extern "C" int aurora_vita_n2d_cache; // 03.33
extern "C" int tww_vita_weather_batch, aurora_vita_auto_lists, aurora_vita_n2d_same_skip, aurora_vita_begin_census; // 03.36
extern "C" unsigned tww_vita_weather_batches, tww_vita_weather_batch_fallbacks;
extern "C" void GXVitaWeatherBatchStats(uint32_t* out2);
extern "C" unsigned aurora_vita_auto_list_stats[8];
extern "C" uint32_t GXVitaBeginCensus(uintptr_t* callers, uint32_t* calls, uint32_t* verts, uint32_t max);
extern "C" int aurora_vita_auto_immediate; // 03.38
extern "C" unsigned aurora_vita_auto_immediate_stats[8];
extern "C" void GXVitaAutoImmediateStats(uint32_t* out25);
extern "C" uint32_t GXVitaLitQuads();
extern "C" void aurora_vita_native_array_stats(uint32_t* out9); // 03.78
extern "C" int aurora_vita_native_arrays;
extern "C" uint32_t GXVitaShapeCensus(uintptr_t* addrs, uint32_t* counts, uint32_t* bytes, uint32_t* first, uint32_t max); // 03.46
extern "C" const char* tww_vita_list_name(const void* list, int* kind);
extern "C" uint32_t GXVitaLateTextureDraws();      // 03.47
// 03.48 hitch log and async log (vita_game_entry.cpp)
extern "C" void aurora_vita_shader_totals(uint32_t* local, uint32_t* compiled);
extern "C" void tww_vita_log_stats(uint32_t* bytes, uint32_t* drops, uint32_t* writes, uint32_t* max_us, uint32_t* backlog, uint32_t* sync_drains);
extern "C" void tww_vita_log_stats_peek(uint32_t* backlog);
extern "C" int tww_vita_log_thread_result();         // 03.50
extern "C" unsigned aurora_vita_bank_installed_state(); // 03.51
extern "C" uint32_t aurora_vita_carried_depth_scenes(); // 03.50
extern "C" uint32_t aurora_vita_masked_no_fog_draws();  // 03.55
extern "C" int aurora_vita_masked_no_fog;
extern "C" int aurora_vita_carry_cleared_depth;
extern "C" int tww_vita_async_log;
namespace {
struct Hitch {
    uint32_t t_ms, gap_ms, local, compiled;
    bool report;
    uint32_t backlog;
};
Hitch hitches[64];
uint32_t hitch_count = 0;
bool hitch_dummy = false;
bool* hitch_reported_flag = &hitch_dummy;
}
extern "C" void GXVitaWhy2Shape(uint32_t* out);   // 03.47
extern unsigned tww_vita_shape_stats[3];          // d_a_bg.cpp: data address for symbolizing
extern "C" uint32_t GXVitaBeginCensus2(uintptr_t* callers, uint32_t* calls, uint32_t* verts, uint32_t* layout, uint32_t max);
extern "C" uint32_t GXVitaAutoImmediateGxCallers(uint32_t* callers, uint32_t* counts, uint32_t* whys, uint32_t max);
extern "C" void GXVitaNativeQuadTiming(uint32_t* out6);
extern "C" int aurora_vita_native_blocks; // 03.40
extern "C" unsigned aurora_vita_native_block_stats[4];
extern "C" void GXVitaPreparedRegStats(uint32_t* out6);
extern "C" void GXVitaNativeQuadCacheStats(uint32_t* out4);
extern "C" unsigned tww_vita_particle_quads;
extern "C" int aurora_vita_native_particles;
extern "C" unsigned tww_vita_j2d_native_text_quads, tww_vita_j2d_native_window_quads;
extern "C" void GXVitaNative2DStats(unsigned* out5);
extern "C" void aurora_vita_worker_phase_kinds(unsigned long long* out);
extern "C" void GXVitaImmLitStats(unsigned long long* out5); // 03.69
extern "C" void aurora_vita_prepared_cache_stats(uint32_t* out4); // 03.73
extern "C" void aurora_vita_native_xf_stats(uint32_t* out2); // 03.74
extern "C" int aurora_vita_native_xf; // 03.74
extern "C" int aurora_vita_prepared_cache; // 03.73
extern "C" unsigned long long GXVitaImmLitReused(); // 03.71
extern "C" void GXVitaWeatherFitStats(uint32_t* out2); // 03.71
extern "C" int aurora_vita_weather_fit_reuse; // 03.71
extern "C" int aurora_vita_fast_imm_light; // 03.69
extern "C" void aurora_vita_worker_phase_tokens(unsigned long long* us, unsigned long long* n, unsigned long long* slow); // 03.68
extern "C" void aurora_vita_worker_prepared_top(unsigned long long* out); // 03.68
extern "C" int aurora_vita_material_bp_filter;
extern "C" void aurora_vita_material_bp_filter_stats(unsigned* out);
extern "C" void aurora_vita_worker_phase_draw_parts(unsigned long long* out);
extern "C" void aurora_vita_render_target_stats(unsigned* targets, unsigned* evictions, unsigned* failures, unsigned* own_blocks);
extern "C" void aurora_vita_texture_residency(unsigned* arena_used_kb, unsigned* arena_kb, unsigned* main_spill_kb, unsigned* phycont_spill_kb, unsigned* textures, unsigned* retired_kb);
extern "C" void aurora_vita_log_copies(void (*sink)(const char*));
static void copies_sink(const char* line);
extern "C" unsigned aurora_vita_fifo_capacity();
extern "C" unsigned aurora_vita_fifo_forced();
extern "C" unsigned int _newlib_heap_size_user;
extern "C" void tww_vita_prof_report(int fd, unsigned int frames, void (*log)(int, const char *, ...));
extern "C" void aurora_vita_list_frame_end();
extern "C" void aurora_vita_native_material_frame_end(); // 03.22
extern "C" void aurora_vita_guest_writes_frame();
extern "C" void aurora_vita_gx_list_report(unsigned frames, void (*sink)(const char*));
extern "C" void tww_vita_threads_report(int fd, unsigned int frames, void (*log)(int, const char *, ...));

extern "C" void pc_tev_survey_location();
extern "C" void aurora_vita_shader_seed_stats(uint32_t* stats);

extern "C" void pc_frame_end()
{
    aurora_vita_guest_writes_frame(); // 02.82 write-log epoch (safety net)
    aurora_vita_list_frame_end(); // 02.76 list repetition census: a new frame
    aurora_vita_native_material_frame_end(); // 03.22 native lists: start over when full
    g_framesEnded.fetch_add(1);
    tww_vita_census_frame(); // 03.95
    start_watchdog();
    pc_tev_survey_location();
    aurora::VitaHostAllocScope host_alloc;
    if (!first_frame_submitted)
        pc_milestone("vita-first-frame-submit-begin");
    const uint64_t submit_start_us = sceKernelGetSystemTimeWide();
    total_game_us += submit_start_us - frame_begin_us;
    aurora_end_frame();
    tww_vita_photo_frame_end(); // 04.06
    total_submit_us += sceKernelGetSystemTimeWide() - submit_start_us;
    if (!first_frame_submitted) {
        first_frame_submitted = true;
        pc_milestone("vita-first-frame-submit-complete");
    }
    check_presentation();

    static uint64_t last_report = sceKernelGetSystemTimeWide();
    static unsigned int submitted, last_presented;
    static uint64_t previous_end, largest_gap;
    static unsigned long stalls;
    ++submitted;
    const uint64_t now = sceKernelGetSystemTimeWide();
    if (previous_end != 0) {
        const uint64_t gap = now - previous_end;
        if (gap > largest_gap)
            largest_gap = gap;
        if (gap >= 250000)
            ++stalls;
    }
    // 03.48 HITCH LOG: every frame that took 150 ms or more, with what happened since the last
    // one: shaders loaded from the cache or compiled, the 10 s report, log lines waiting.
    {
        static uint32_t last_local, last_compiled;
        static bool reported_last;
        uint32_t local_total, compiled_total;
        aurora_vita_shader_totals(&local_total, &compiled_total);
        if (previous_end != 0 && now - previous_end >= 150000 && hitch_count < 64) {
            uint32_t b, d, w, mx, backlog, sd;
            tww_vita_log_stats_peek(&backlog);
            (void)b; (void)d; (void)w; (void)mx; (void)sd;
            hitches[hitch_count++] = Hitch{static_cast<uint32_t>(now / 1000), static_cast<uint32_t>((now - previous_end) / 1000),
                                           local_total - last_local, compiled_total - last_compiled, reported_last, backlog};
        }
        last_local = local_total;
        last_compiled = compiled_total;
        reported_last = false;
        hitch_reported_flag = &reported_last;
    }
    previous_end = now;
    if (now - last_report >= 10000000) {
        *hitch_reported_flag = true;
        {
            char line[900];
            int len = snprintf(line, sizeof line, "vita-hitches(t_ms:gap_ms:shaders_cache:shaders_compiled:report:log_backlog_kb) n=%u", hitch_count);
            for (uint32_t k = 0; k < hitch_count && len < (int)sizeof line - 48; ++k)
                len += snprintf(line + len, sizeof line - len, " %u:%u:%u:%u:%d:%u", unsigned(hitches[k].t_ms), unsigned(hitches[k].gap_ms),
                                unsigned(hitches[k].local), unsigned(hitches[k].compiled), hitches[k].report ? 1 : 0, unsigned(hitches[k].backlog >> 10));
            probe_log(boot_log, "%s\n", line);
            hitch_count = 0;
            uint32_t bytes, drops, writes, max_us, backlog, sync_drains;
            tww_vita_log_stats(&bytes, &drops, &writes, &max_us, &backlog, &sync_drains);
            probe_log(boot_log, "vita-async-log enabled=%d thread=%08x kb=%u writes=%u max_write_ms=%.1f dropped=%u sync_drains=%u backlog_kb=%u\n",
                      tww_vita_async_log, unsigned(tww_vita_log_thread_result()), unsigned(bytes >> 10), unsigned(writes), max_us / 1000.0,
                      unsigned(drops), unsigned(sync_drains), unsigned(backlog >> 10));
            probe_log(boot_log, "vita-carry-cleared-depth enabled=%d scenes_per_frame=%.2f\n", aurora_vita_carry_cleared_depth,
                      aurora_vita_carried_depth_scenes() / double(submitted ? submitted : 1));
            {
                // 03.89/03.90, always in the log: totals of this window (aurora common.cpp).
                unsigned o[15];
                for (int k = 0; k < 15; ++k)
                    o[k] = __atomic_exchange_n(&aurora_vita_order_stats[k], 0u, __ATOMIC_RELAXED);
                probe_log(boot_log, "vita-draw-order sky_late=%d passes=%u moved=%u sky_draws=%u ahead=%u kept=%u no_clear=%u stop_alpha=%u stop_other=%u solid_first=%d runs=%u solids=%u frames=%u\n",
                          aurora_vita_sky_late, o[0], o[1], o[2], o[3], o[4], o[14], o[5], o[6], aurora_vita_solid_first, o[7], o[8], unsigned(submitted));
                probe_log(boot_log, "vita-scenes-saved empty=%d depth_clears=%u dropped=%u display_copy=%d spared=%u made=%u final_depth=%d unstored=%u frames=%u\n",
                          aurora_vita_skip_empty_scenes, o[9], o[10], aurora_vita_skip_display_copy, o[11], o[12], aurora_vita_skip_final_depth, o[13], unsigned(submitted));
            }
            tww_vita_overlap_report(boot_log, probe_log); // 03.93
            tww_vita_census_report(boot_log, submitted, probe_log); // 03.95
            // 03.97: passes of the audio clock over 5 ms apart, the longest gap, and blocks that came
            // when the output had already run out.
            probe_log(boot_log, "vita-audio late_5ms=%u max_gap_us=%u dry=%u\n", tww_vita_audio_late, tww_vita_audio_gap_us, tww_vita_audio_dry);
            tww_vita_audio_late = tww_vita_audio_gap_us = tww_vita_audio_dry = 0;
            // 03.98: cuts = device blocks with silence in them, stale = blocks played twice, dsp_late =
            // blocks JAudio filled without a DSP frame; the three are heard. waits/forced = block
            // ends held back, low = least sound ready (frames of 1/32 ms).
            probe_log(boot_log, "vita-audio-cuts buffer_ms=%d cuts=%u cut_frames=%u stale=%u dsp_late=%u waits=%u max_wait_us=%u forced=%u low_frames=%d\n",
                      tww_vita_sound_buffer, tww_vita_audio_cuts, tww_vita_audio_cut_frames, tww_vita_audio_stale, tww_vita_audio_dsp_late,
                      tww_vita_audio_waits, tww_vita_audio_wait_us, tww_vita_audio_forced, int(tww_vita_audio_low));
            tww_vita_audio_cuts = tww_vita_audio_cut_frames = tww_vita_audio_stale = tww_vita_audio_dsp_late = 0;
            tww_vita_audio_waits = tww_vita_audio_wait_us = tww_vita_audio_forced = 0;
            tww_vita_audio_low = ~0u;
            tww_vita_samples_report(boot_log, submitted, probe_log); // 04.00
            {
                uint32_t memo[8]; // 04.02: REMEMBER MATERIAL LISTS and REMEMBER PIPELINES
                aurora_vita_memo_stats(memo);
                static unsigned helperUs = 0, helperWaits = 0;
                const unsigned us = tww_vita_model_recorder_stats[5], waits = tww_vita_model_recorder_stats[4];
                const double frames04 = submitted ? double(submitted) : 1.0;
                probe_log(boot_log, "vita-0401 fast_state=%d audio_away=%d moves=%.1f painter_helper_waits=%.1f us=%.0f\n",
                          aurora_vita_fast_state, tww_vita_audio_away, tww_vita_audio_moves / frames04,
                          (waits >= helperWaits ? waits - helperWaits : waits) / frames04, (us >= helperUs ? us - helperUs : us) / frames04);
                helperUs = us;
                helperWaits = waits;
                tww_vita_audio_moves = 0;
                probe_log(boot_log, "vita-memos lists=%d short=%.1f made=%.1f writes_left_out=%.0f pipelines=%d found=%.1f new=%.1f checked=%u wrong=%u\n",
                          aurora_vita_list_memo, memo[0] / frames04, memo[1] / frames04, memo[2] / frames04, aurora_vita_pipe_memo,
                          memo[3] / frames04, memo[4] / frames04, unsigned(memo[5]), unsigned(memo[6]));
            }
            uint32_t offscreen[3];
            aurora_vita_offscreen_stats(offscreen);
            probe_log(boot_log, "vita-offscreen-shapes enabled=%d per_frame tested=%.1f skipped=%.1f vertices=%.0f\n", aurora_vita_skip_offscreen,
                      offscreen[0] / double(submitted ? submitted : 1), offscreen[1] / double(submitted ? submitted : 1),
                      offscreen[2] / double(submitted ? submitted : 1));
            uint32_t quads[3];
            aurora_vita_light_quad_stats(quads);
            const double quadFrames = submitted ? double(submitted) : 1.0;
            probe_log(boot_log, "vita-light-quads enabled=%d draws_per_frame whole=%.1f light=%.1f light_test=%.1f\n",
                      aurora_vita_light_quads, quads[0] / quadFrames, quads[1] / quadFrames, quads[2] / quadFrames);
            unsigned smoke[6];
            uint32_t smokeDraws[2];
            GXVitaNativeSmokeStats(smoke);
            aurora_vita_smoke_draw_stats(smokeDraws);
            probe_log(boot_log, "vita-native-smoke enabled=%d per_frame particles=%.1f draws=%.1f gx=%.1f why=%u depth_filter=%d native=%.2f draws=%.2f gx=%.2f why=%u\n",
                      aurora_vita_native_smoke, smoke[0] / quadFrames, smokeDraws[0] / quadFrames, smoke[1] / quadFrames, smoke[2],
                      aurora_vita_native_depth_filter, smoke[3] / quadFrames, smokeDraws[1] / quadFrames, smoke[4] / quadFrames, smoke[5]);
            tww_vita_hidden_log(unsigned(quadFrames));
            probe_log(boot_log, "vita-masked-no-fog enabled=%d draws_per_frame=%.1f\n", aurora_vita_masked_no_fog,
                      aurora_vita_masked_no_fog_draws() / double(submitted ? submitted : 1));
        }
        uint32_t shaders[4];
        aurora_vita_shader_seed_stats(shaders);
        probe_log(boot_log, "vita-shader-window local=%u bank=%u compiled=%u queue=%u bank_install=%u stalls_250ms=%lu max_gap_ms=%lu t_ms=%llu\n",
                  unsigned(shaders[0]), unsigned(shaders[1]), unsigned(shaders[2]), unsigned(shaders[3]), aurora_vita_bank_installed_state(),
                  stalls, static_cast<unsigned long>(largest_gap / 1000), static_cast<unsigned long long>(now / 1000));
        stalls = 0;
        largest_gap = 0;
        const unsigned int presented = aurora_vita_presented_frames();
        probe_log(boot_log, "vita-frames elapsed_ms=%lu submitted=%u presented=%u\n",
                  static_cast<unsigned long>((now - last_report) / 1000), submitted, presented - last_presented);
        tww_vita_study_tick(); // 03.06 STUDY TOUR: labels the window that ended, moves on
        probe_log(boot_log, "vita-frame-average-ms admission=%lu game=%lu submit=%lu\n",
                  static_cast<unsigned long>(total_admission_us / submitted / 1000),
                  static_cast<unsigned long>(total_game_us / submitted / 1000),
                  static_cast<unsigned long>(total_submit_us / submitted / 1000));
        static uint64_t previous_staging_us, previous_finish_us;
        uint64_t staging_us, finish_us;
        tww_vita_gxm_wait_totals(&staging_us, &finish_us);
        probe_log(boot_log, "vita-gxm-wait-ms events=%lu staging=%lu finish=%lu\n",
                  static_cast<unsigned long>(total_events_us / submitted / 1000),
                  static_cast<unsigned long>((staging_us - previous_staging_us) / submitted / 1000),
                  static_cast<unsigned long>((finish_us - previous_finish_us) / submitted / 1000));
        previous_staging_us = staging_us;
        previous_finish_us = finish_us;
        uint32_t slot_mode, slot_allocated, slot_acquired;
        aurora_vita_extra_staging_stats(&slot_mode, &slot_allocated, &slot_acquired);
        probe_log(boot_log, "vita-extra-staging mode=%u allocated=%u acquired=%u\n",
                  static_cast<unsigned>(slot_mode), static_cast<unsigned>(slot_allocated), static_cast<unsigned>(slot_acquired));
        uint32_t early_mode, early_retired;
        aurora_vita_early_staging_stats(&early_mode, &early_retired);
        probe_log(boot_log, "vita-early-staging mode=%u retired=%u\n",
                  static_cast<unsigned>(early_mode), static_cast<unsigned>(early_retired));
        uint32_t room_mode, room_draws, staged_bytes, resident_bytes;
        aurora_vita_room_arrays_stats(&room_mode, &room_draws, &staged_bytes, &resident_bytes);
        probe_log(boot_log, "vita-room-arrays mode=%u draws=%u staged_bytes=%u resident_bytes=%u\n",
                  static_cast<unsigned>(room_mode), static_cast<unsigned>(room_draws),
                  static_cast<unsigned>(staged_bytes), static_cast<unsigned>(resident_bytes));
        uint32_t bindings_mode, bindings_reused, bindings_built;
        aurora_vita_material_binding_stats(&bindings_mode, &bindings_reused, &bindings_built);
        probe_log(boot_log, "vita-material-bindings mode=%u reused=%u built=%u\n",
                  static_cast<unsigned>(bindings_mode), static_cast<unsigned>(bindings_reused),
                  static_cast<unsigned>(bindings_built));
        uint32_t static_tex_mode, static_tex_reuses;
        aurora_vita_static_texture_reuse_stats(&static_tex_mode, &static_tex_reuses);
        probe_log(boot_log, "vita-static-textures mode=%u reused=%u\n",
                  static_cast<unsigned>(static_tex_mode), static_cast<unsigned>(static_tex_reuses));
        uint32_t depth_mode, depth_sync, depth_submitted, depth_completed, depth_sync_us;
        aurora_vita_depth_peek_stats(&depth_mode, &depth_sync, &depth_submitted, &depth_completed, &depth_sync_us);
        probe_log(boot_log, "vita-depth-peek mode=%u sync=%u submitted=%u completed=%u sync_us=%u\n",
                  static_cast<unsigned>(depth_mode), static_cast<unsigned>(depth_sync),
                  static_cast<unsigned>(depth_submitted), static_cast<unsigned>(depth_completed), static_cast<unsigned>(depth_sync_us));
        {
            uint32_t full, sparse, patches;
            aurora_vita_depth_peek_sparse_stats(&full, &sparse, &patches);
            probe_log(boot_log, "vita-depth-peek-sparse enabled=%d full=%u sparse=%u points_per_sparse=%.1f\n", aurora_vita_sparse_depth_peek,
                      unsigned(full), unsigned(sparse), sparse ? double(patches) / sparse : 0.0);
        }
        uint32_t material_mode, material_packets, material_fallback, material_regs, material_bytes, material_entries;
        aurora_vita_prepared_material_stats(&material_mode, &material_packets, &material_fallback,
                                           &material_regs, &material_bytes, &material_entries);
        probe_log(boot_log, "vita-prepared-materials mode=%u reused=%u resolved=%u reg_ops=%u saved_fifo_bytes=%u cached=%u\n",
                  static_cast<unsigned>(material_mode), static_cast<unsigned>(material_packets),
                  static_cast<unsigned>(material_fallback), static_cast<unsigned>(material_regs),
                  static_cast<unsigned>(material_bytes), static_cast<unsigned>(material_entries));
        uint32_t material_coverage[7];
        aurora_vita_material_coverage_stats(material_coverage);
        probe_log(boot_log, "vita-material-coverage normal=%u patched=%u locked=%u shared=%u bypass=%u rejected_size=%u first_opcode=%#x\n",
                  unsigned(material_coverage[0]), unsigned(material_coverage[1]), unsigned(material_coverage[2]),
                  unsigned(material_coverage[3]), unsigned(material_coverage[4]), unsigned(material_coverage[5]),
                  unsigned(material_coverage[6]));
        uint32_t copy_pair_mode, copy_pairs;
        aurora_vita_efb_copy_pair_stats(&copy_pair_mode, &copy_pairs);
        probe_log(boot_log, "vita-efb-copy-pairs mode=%u recorded=%u\n", unsigned(copy_pair_mode), unsigned(copy_pairs));
        uint32_t world[7];
        aurora_vita_world_geometry_stats(world);
        probe_log(boot_log, "vita-world-geometry models=%u ready=%u rejected=%u native=%u arrays_bytes=%u index_pack_bytes=%u vertex_bytes=%u\n",
                  unsigned(world[0]), unsigned(world[1]), unsigned(world[2]), unsigned(world[3]),
                  unsigned(world[4]), unsigned(world[5]), unsigned(world[6]));
        uint32_t fixed_tev[4];
        aurora_vita_fixed_world_tev_stats(fixed_tev);
        probe_log(boot_log, "vita-fixed-world-tev mode=%u eligible=%u fixed=%u pending_or_failed=%u\n",
                  unsigned(fixed_tev[0]), unsigned(fixed_tev[1]), unsigned(fixed_tev[2]), unsigned(fixed_tev[3]));
        uint32_t native_room[13];
        aurora_vita_native_room_stats(native_room);
        const auto state_gx = native_room[8] + native_room[9] + native_room[10] + native_room[11] + native_room[12];
        probe_log(boot_log, "vita-native-room mode=%u native=%u shader_gx=%u state_gx=%u material_gx=%u geometry_gx=%u native_bytes=%u\n",
                  unsigned(native_room[0]), unsigned(native_room[1]), unsigned(native_room[2]), unsigned(state_gx),
                  unsigned(native_room[3]), unsigned(native_room[4]), unsigned(native_room[5]));
        probe_log(boot_log, "vita-native-room-coverage objects=%u material_reuses=%u stride_gx=%u blend_gx=%u depth_gx=%u arrays_gx=%u capture_gx=%u\n",
                  unsigned(native_room[6]), unsigned(native_room[7]), unsigned(native_room[8]), unsigned(native_room[9]),
                  unsigned(native_room[10]), unsigned(native_room[11]), unsigned(native_room[12]));
        uint32_t shape_mode, shape_draws, shape_fallback, shape_bytes;
        uint32_t cdram_mode, cdram_draws, cdram_bytes;
        aurora_vita_prepared_shape_stats(&shape_mode, &shape_draws, &shape_fallback, &shape_bytes,
                                        &cdram_mode, &cdram_draws, &cdram_bytes);
        probe_log(boot_log, "vita-prepared-shapes mode=%u draws=%u fallback=%u bytes=%u cdram_mode=%u cdram_draws=%u cdram_bytes=%u\n",
                  static_cast<unsigned>(shape_mode), static_cast<unsigned>(shape_draws),
                  static_cast<unsigned>(shape_fallback), static_cast<unsigned>(shape_bytes),
                  static_cast<unsigned>(cdram_mode), static_cast<unsigned>(cdram_draws), static_cast<unsigned>(cdram_bytes));

        // Where the game thread's frame goes: logic and draw-list encode (game, painter
        // included), the GX encode alone (painter), the end-of-draw wait, GX->GXM translation.
        static unsigned long long previous_phase[7], previous_drain_us;
        unsigned long long phase[7]{};
        tww_vita_perf_totals(phase, 7);
        const unsigned long long drain_us = aurora_vita_fifo_drain_us();
        const auto per_frame = [&](unsigned i) {
            return static_cast<unsigned long>((phase[i] - previous_phase[i]) / submitted / 100);
        };
        const AuroraStats *stats = aurora_get_stats();
        probe_log(boot_log, "vita-phase-0.1ms game=%lu painter=%lu after_draw=%lu audio=%lu pad=%lu drains=%lu draws=%u\n",
                  per_frame(2), per_frame(3), per_frame(6), per_frame(1), per_frame(0),
                  static_cast<unsigned long>((drain_us - previous_drain_us) / submitted),
                  stats ? static_cast<unsigned int>(stats->drawCallCount) : 0u);
        {
            unsigned long long run[7]{};
            tww_vita_perf_run_take(run);
            if (run[2])
                probe_log(boot_log, "vita-phase-run-0.1ms game=%lu painter=%lu after_draw=%lu audio=%lu pad=%lu\n",
                          static_cast<unsigned long>(run[2] / submitted / 100), static_cast<unsigned long>(run[3] / submitted / 100),
                          static_cast<unsigned long>(run[6] / submitted / 100), static_cast<unsigned long>(run[1] / submitted / 100),
                          static_cast<unsigned long>(run[0] / submitted / 100));
        }
        if (aurora_vita_gx_thread()) {
            // Worker busy time, the game thread's waits for it, and hand-offs per frame.
            static unsigned long long previous_worker, previous_wait, previous_publishes;
            static unsigned previous_forced;
            unsigned long long worker, wait, publishes;
            aurora_vita_gx_thread_totals(&worker, &wait, &publishes);
            {
                // 03.83 WORKER HELPER: copies sent to the helper cores, those the helper itself did,
                // their KB, and the worker's waits for one in progress (per frame; us per frame).
                unsigned h[5];
                aurora_vita_worker_helper_stats(h);
                probe_log(boot_log, "vita-worker-helper enabled=%d jobs=%u by_helper=%u kb=%u waits_x10=%u wait_us=%u sleeping_threads=%d\n",
                          aurora_vita_worker_helper, h[0] / unsigned(submitted), h[1] / unsigned(submitted),
                          h[2] / unsigned(submitted) / 1024u, h[3] * 10u / unsigned(submitted), h[4] / unsigned(submitted),
                          tww_vita_sleeping_threads);
            }
            probe_log(boot_log, "vita-gx-thread-0.1ms worker=%lu game_wait=%lu publishes=%lu fifo_kb=%u forced_waits=%u\n",
                      static_cast<unsigned long>((worker - previous_worker) / submitted / 100),
                      static_cast<unsigned long>((wait - previous_wait) / submitted / 100),
                      static_cast<unsigned long>((publishes - previous_publishes) / submitted),
                      aurora_vita_fifo_capacity() / 1024u,
                      aurora_vita_fifo_forced() - previous_forced);
            previous_worker = worker;
            previous_wait = wait;
            previous_publishes = publishes;
            previous_forced = aurora_vita_fifo_forced();
            {
                // 02.47: where the worker's wall time goes (unsampled), and how much of each
                // thread's wall time was real CPU (runClocks) versus waiting; per-core idle.
                static unsigned long long previous_wall[16];
                unsigned long long wall[16];
                aurora_vita_wall_totals(wall, 16);
                const auto w = [&](unsigned i) {
                    return static_cast<unsigned long>((wall[i] - previous_wall[i]) / submitted / 100);
                };
                const auto wn = [&](unsigned i) {
                    return static_cast<unsigned long>((wall[i] - previous_wall[i]) / submitted);
                };
                probe_log(boot_log, "vita-worker-wall-0.1ms tasks=%lu task_n=%lu copy_tex=%lu copy_disp=%lu begin_frame=%lu "
                          "end_frame=%lu render=%lu present=%lu begin_scene=%lu end_scene=%lu flip=%lu scenes=%lu\n",
                          w(0), wn(1), w(2), w(3), w(4), w(5), w(6), w(7), w(8), w(9), w(10), wn(11));
                std::memcpy(previous_wall, wall, sizeof wall);
                static unsigned long long previous_game_run, previous_worker_run, previous_idle[4];
                const auto run_of = [](int thid) -> unsigned long long {
                    if (thid < 0)
                        return 0;
                    SceKernelThreadInfo info{};
                    info.size = sizeof info;
                    return sceKernelGetThreadInfo(thid, &info) == 0 ? static_cast<unsigned long long>(info.runClocks) : 0;
                };
                const unsigned long long game_run = run_of(sceKernelGetThreadId());
                const unsigned long long worker_run = run_of(aurora_vita_gx_worker_thid());
                SceKernelSystemInfo sys{};
                sys.size = sizeof sys;
                unsigned long long idle[4]{};
                if (sceKernelGetSystemInfo(&sys) == 0)
                    for (int c = 0; c < 4; ++c)
                        idle[c] = sys.cpuInfo[c].idleClock;
                const unsigned long long span = now - last_report;
                const auto pct = [&](int c) {
                    return static_cast<unsigned long>(previous_idle[c] && span ? (idle[c] - previous_idle[c]) * 100 / span : 0);
                };
                probe_log(boot_log, "vita-thread-cpu-0.1ms game_run=%lu worker_run=%lu idle_pct c0=%lu c1=%lu c2=%lu c3=%lu\n",
                          static_cast<unsigned long>(previous_game_run ? (game_run - previous_game_run) / submitted / 100 : 0),
                          static_cast<unsigned long>(previous_worker_run ? (worker_run - previous_worker_run) / submitted / 100 : 0),
                          pct(0), pct(1), pct(2), pct(3));
                {
                    // 02.48: GX worker CPU per painter phase (0.1 ms per frame), with GX draws,
                    // native (prepared) draws and native fallbacks per frame.
                    static const char *const names[24] = {"pre", "sky", "opa_bg", "shadow_image", "shadow", "alpha_model",
                        "light_model", "opa_p", "opa", "xlu_bg", "xlu_p1", "xlu", "particle", "particle_wind",
                        "particle_toon", "filter", "spot", "maskoff", "motion_blur", "dof", "particle_proj",
                        "invisible", "2d", "other"};
                    unsigned long long us[24], native[24], fallback[24], draws[24];
                    aurora_vita_census_take(us, native, fallback, draws);
                    char line[900];
                    int n = std::snprintf(line, sizeof line, "vita-worker-phase-0.1ms(us/draws/native/fallback)");
                    for (int i = 0; i < 24 && n < 860; ++i) {
                        if (us[i] / submitted < 50)
                            continue;
                        n += std::snprintf(line + n, sizeof line - n, " %s=%lu/%lu/%lu/%lu", names[i],
                                           static_cast<unsigned long>(us[i] / submitted / 100),
                                           static_cast<unsigned long>(draws[i] / submitted),
                                           static_cast<unsigned long>(native[i] / submitted),
                                           static_cast<unsigned long>(fallback[i] / submitted));
                    }
                    probe_log(boot_log, "%s\n", line);
                    {
                        // 03.16: sampled worker time by command kind within each phase (1 command in
                        // 8 is timed, so x8), to find what Link's phase (opa_p) spends on.
                        static unsigned long long kinds[24 * 7];
                        aurora_vita_worker_phase_kinds(kinds);
                        int k = std::snprintf(line, sizeof line, "vita-worker-phase-kinds-0.1ms(merged/unmerged/bp/cp/xf/idx/other)");
                        for (int i = 0; i < 24 && k < 860; ++i) {
                            const unsigned long long *c = kinds + i * 7;
                            unsigned long long total = 0;
                            for (int j = 0; j < 7; ++j) total += c[j];
                            if (total * 8 / submitted < 50)
                                continue;
                            k += std::snprintf(line + k, sizeof line - k, " %s=", names[i]);
                            for (int j = 0; j < 7; ++j)
                                k += std::snprintf(line + k, sizeof line - k, j ? "/%lu" : "%lu",
                                                   static_cast<unsigned long>(c[j] * 8 / submitted / 100));
                        }
                        probe_log(boot_log, "%s\n", line);
                        static unsigned long long parts[24 * 6];
                        aurora_vita_worker_phase_draw_parts(parts);
                        k = std::snprintf(line, sizeof line, "vita-worker-phase-draw-0.1ms(arrays/pipeline/textures/bind_groups/uniforms/record)");
                        for (int i = 0; i < 24 && k < 860; ++i) {
                            const unsigned long long *c = parts + i * 6;
                            unsigned long long total = 0;
                            for (int j = 0; j < 6; ++j) total += c[j];
                            if (total * 8 / submitted < 30)
                                continue;
                            k += std::snprintf(line + k, sizeof line - k, " %s=", names[i]);
                            for (int j = 0; j < 6; ++j)
                                k += std::snprintf(line + k, sizeof line - k, j ? "/%lu" : "%lu",
                                                   static_cast<unsigned long>(c[j] * 8 / submitted / 100));
                        }
                        probe_log(boot_log, "%s\n", line);
                        // 03.68 WORKER TOKENS: native tokens timed one by one (0.1 ms per frame and
                        // count per frame), prepared shapes over 1 ms per frame, and the slowest
                        // prepared shapes of the window (us:vertices:indices:mode:phase:fallback).
                        static unsigned long long tokUs[24 * 4], tokN[24 * 4], tokSlow[24];
                        aurora_vita_worker_phase_tokens(tokUs, tokN, tokSlow);
                        k = std::snprintf(line, sizeof line, "vita-worker-tokens-0.1ms(particle/immediate/weather/prepared us;n;slow)");
                        for (int i = 0; i < 24 && k < 820; ++i) {
                            const unsigned long long *c = tokUs + i * 4, *m = tokN + i * 4;
                            if ((c[0] + c[1] + c[2] + c[3]) / submitted < 30)
                                continue;
                            k += std::snprintf(line + k, sizeof line - k, " %s=%lu/%lu/%lu/%lu;%lu/%lu/%lu/%lu;%lu", names[i],
                                               static_cast<unsigned long>(c[0] / submitted / 100), static_cast<unsigned long>(c[1] / submitted / 100),
                                               static_cast<unsigned long>(c[2] / submitted / 100), static_cast<unsigned long>(c[3] / submitted / 100),
                                               static_cast<unsigned long>(m[0] / submitted), static_cast<unsigned long>(m[1] / submitted),
                                               static_cast<unsigned long>(m[2] / submitted), static_cast<unsigned long>(m[3] / submitted),
                                               static_cast<unsigned long>(tokSlow[i] / submitted));
                        }
                        probe_log(boot_log, "%s\n", line);
                        static unsigned long long top[8 * 6];
                        aurora_vita_worker_prepared_top(top);
                        k = std::snprintf(line, sizeof line, "vita-worker-prepared-top(us:verts:indices:mode:phase:fallback)");
                        for (int i = 0; i < 8 && k < 820; ++i) {
                            const unsigned long long *t = top + i * 6;
                            if (!t[0])
                                continue;
                            k += std::snprintf(line + k, sizeof line - k, " %lu:%lu:%lu:%lu:%s:%lu", static_cast<unsigned long>(t[0]),
                                               static_cast<unsigned long>(t[1]), static_cast<unsigned long>(t[2]),
                                               static_cast<unsigned long>(t[3]), names[t[4] < 24 ? t[4] : 23],
                                               static_cast<unsigned long>(t[5]));
                        }
                        probe_log(boot_log, "%s\n", line);
                    }
                    // 02.51: register commands per phase and frame (bp/bp_same/cp/cp_same/xf/aurora).
                    static unsigned long long cmds[24 * 6];
                    aurora_vita_census_cmd_take(cmds);
                    n = std::snprintf(line, sizeof line, "vita-worker-cmds(bp/bp_same/cp/cp_same/xf/aurora)");
                    for (int i = 0; i < 24 && n < 820; ++i) {
                        const unsigned long long *c = cmds + i * 6;
                        if ((c[0] + c[2] + c[4] + c[5]) / submitted < 20)
                            continue;
                        n += std::snprintf(line + n, sizeof line - n, " %s=%lu/%lu/%lu/%lu/%lu/%lu", names[i],
                                           static_cast<unsigned long>(c[0] / submitted), static_cast<unsigned long>(c[1] / submitted),
                                           static_cast<unsigned long>(c[2] / submitted), static_cast<unsigned long>(c[3] / submitted),
                                           static_cast<unsigned long>(c[4] / submitted), static_cast<unsigned long>(c[5] / submitted));
                    }
                    probe_log(boot_log, "%s\n", line);
                    // 02.57: what keeps draws from merging, per phase (vita-dirty lines).
                    aurora_vita_dirty_report(submitted, names, copies_sink);
                    aurora_vita_gx_list_report(submitted, copies_sink);
                }
                tww_vita_coverage_report(boot_log, submitted, probe_log);
                {
                    static unsigned previous_skipped;
                    const unsigned skipped = aurora_vita_bp_skipped();
                    probe_log(boot_log, "vita-bp-filter skipped_per_frame=%u\n", (skipped - previous_skipped) / submitted);
                    previous_skipped = skipped;
                    // 02.54: render thread busy time and how long the worker waited for it.
                    static unsigned long long previous_wait, previous_busy, previous_waits;
                    unsigned long long wait_us, busy_us, waits;
                    aurora_vita_render_thread_stats(&wait_us, &busy_us, &waits);
                    probe_log(boot_log, "vita-render-thread-0.1ms busy=%lu worker_wait=%lu waits=%lu\n",
                              static_cast<unsigned long>((busy_us - previous_busy) / submitted / 100),
                              static_cast<unsigned long>((wait_us - previous_wait) / submitted / 100),
                              static_cast<unsigned long>((waits - previous_waits) / submitted));
                    previous_wait = wait_us;
                    previous_busy = busy_us;
                    previous_waits = waits;
                }
                previous_game_run = game_run;
                previous_worker_run = worker_run;
                std::memcpy(previous_idle, idle, sizeof idle);
            }
            {  // 01.99: newlib heap use (a long session ran out of it in 01.98)
                const struct mallinfo mi = mallinfo();
                probe_log(boot_log, "vita-heap used_kb=%u arena_kb=%u free_kb=%u limit_kb=%u\n",
                          unsigned(mi.uordblks / 1024), unsigned(mi.arena / 1024),
                          unsigned(mi.fordblks / 1024), unsigned(_newlib_heap_size_user / 1024));
                // 02.96: kernel memory and GXM render targets (02.95 stopped on a
                // render target the driver could not create, after a burst of evictions).
                SceKernelFreeMemorySizeInfo free_memory{};
                free_memory.size = sizeof free_memory;
                sceKernelGetFreeMemorySize(&free_memory);
                unsigned targets = 0, evictions = 0, failures = 0, own_blocks = 0;
                aurora_vita_render_target_stats(&targets, &evictions, &failures, &own_blocks);
                probe_log(boot_log, "vita-memory free_user_kb=%u free_cdram_kb=%u free_phycont_kb=%u targets=%u target_evictions=%u target_failures=%u target_own_blocks=%u\n",
                          unsigned(free_memory.size_user / 1024), unsigned(free_memory.size_cdram / 1024),
                          unsigned(free_memory.size_phycont / 1024), targets, evictions, failures, own_blocks);
                // 03.02: real shadow receivers limited to their volume's rectangle, and the sky
                // cloud sprites (count and summed screen area per frame, x1000 = screens).
                {
                    const unsigned n = tww_vita_shadow_scissor_draws;
                    probe_log(boot_log, "vita-shadow-scissor on=%d scissored=%u full=%u offscreen=%u avg_rect_pct=%.1f\n", tww_vita_shadow_scissor, n,
                              tww_vita_shadow_scissor_full, tww_vita_shadow_scissor_skipped,
                              n ? double(tww_vita_shadow_scissor_area_ppm) / n / 10000.0 : 0.0);
                    probe_log(boot_log, "vita-shadow-why overflow=%u behind=%u volume_fallback=%u max_points=%u clear_rect=%d clear_scissored=%u near_clipped=%u\n",
                              tww_vita_shadow_full_overflow, tww_vita_shadow_full_behind, tww_vita_shadow_volume_fallback,
                              tww_vita_shadow_max_points, tww_vita_shadow_clear_rect, tww_vita_shadow_clear_scissored,
                              tww_vita_shadow_near_clipped);
                    tww_vita_shadow_near_clipped = 0;
                    probe_log(boot_log, "vita-shadow-merge-front enabled=%d state=%d merged=%u\n", tww_vita_shadow_merge_front,
                              tww_vita_shadow_merge_state, tww_vita_shadow_front_merged);
                    tww_vita_shadow_front_merged = 0;
                    static bool s_shadowMatsLogged = false;
                    if (!s_shadowMatsLogged && n) {
                        s_shadowMatsLogged = true;
                        for (int m = 0; m < 5; m++) {
                            unsigned size = 0;
                            const char* name = "";
                            const unsigned char* dl = tww_vita_shadow_mat(m, &size, &name);
                            if (!dl)
                                continue;
                            char hex[0x40 * 2 + 1];
                            for (unsigned b = 0; b < size && b < 0x40; b++) {
                                static const char kHex[] = "0123456789abcdef";
                                hex[b * 2] = kHex[dl[b] >> 4];
                                hex[b * 2 + 1] = kHex[dl[b] & 15];
                                hex[b * 2 + 2] = 0;
                            }
                            probe_log(boot_log, "vita-shadow-mat %s size=%u %s\n", name, size, hex);
                        }
                    }
                    tww_vita_shadow_full_overflow = tww_vita_shadow_full_behind = tww_vita_shadow_volume_fallback = 0;
                    tww_vita_shadow_clear_scissored = tww_vita_shadow_max_points = 0;
                    tww_vita_shadow_scissor_draws = tww_vita_shadow_scissor_full = tww_vita_shadow_scissor_skipped = 0;
                    tww_vita_shadow_scissor_area_ppm = 0;
                    const unsigned f = tww_vita_vrkumo_frames ? tww_vita_vrkumo_frames : 1;
                    probe_log(boot_log, "vita-sky-clouds alpha_skip=%d frames=%u colour_sprites=%.1f colour_screens=%.2f depth_sprites=%.1f depth_screens=%.2f skipped=%.1f\n",
                              tww_vita_sky_alpha_skip, tww_vita_vrkumo_frames, double(tww_vita_vrkumo_sprites[1]) / f,
                              double(tww_vita_vrkumo_area_milli[1]) / f / 1000.0, double(tww_vita_vrkumo_sprites[0]) / f,
                              double(tww_vita_vrkumo_area_milli[0]) / f / 1000.0, double(tww_vita_vrkumo_skipped) / f);
                    probe_log(boot_log, "vita-cloud-lowres enabled=%d lowres_frames=%u fullres_frames=%u\n", tww_vita_cloud_lowres,
                              tww_vita_cloud_lowres_frames, tww_vita_cloud_lowres_skipped);
                    tww_vita_cloud_lowres_frames = tww_vita_cloud_lowres_skipped = 0;
                    // 03.67 CLOUD COMPOSITE FIT: composites, of them full-screen fallbacks and empty
                    // (skipped), and the average share of the screen the composite quad covered.
                    {
                        const unsigned fitted = tww_vita_cloud_fit_frames - tww_vita_cloud_fit_empty;
                        probe_log(boot_log, "vita-cloud-fit enabled=%d composites=%u full=%u empty=%u avg_rect_pct=%.1f\n",
                                  tww_vita_cloud_fit, tww_vita_cloud_fit_frames, tww_vita_cloud_fit_full, tww_vita_cloud_fit_empty,
                                  fitted ? double(tww_vita_cloud_fit_area_milli) / 10.0 / fitted : 0.0);
                        tww_vita_cloud_fit_frames = tww_vita_cloud_fit_full = tww_vita_cloud_fit_empty = 0;
                        tww_vita_cloud_fit_area_milli = 0;
                    }
                    // 03.68 SKY CPU: game-thread time of the sky packets, 0.01 ms per frame.
                    probe_log(boot_log, "vita-sky-cpu-0.01ms sun=%lu lensflare=%lu stars=%lu clouds=%lu\n",
                              static_cast<unsigned long>(tww_vita_sky_cpu_us[0] / (submitted ? submitted : 1) / 10),
                              static_cast<unsigned long>(tww_vita_sky_cpu_us[1] / (submitted ? submitted : 1) / 10),
                              static_cast<unsigned long>(tww_vita_sky_cpu_us[2] / (submitted ? submitted : 1) / 10),
                              static_cast<unsigned long>(tww_vita_sky_cpu_us[3] / (submitted ? submitted : 1) / 10));
                    for (int i = 0; i < 4; ++i)
                        tww_vita_sky_cpu_us[i] = 0;
                    probe_log(boot_log, "vita-j2d-flat enabled=%d quads_per_frame=%.1f shared_tev=%d shared_per_frame=%.1f\n", tww_vita_j2d_flat,
                              double(tww_vita_j2d_flat_quads) / (submitted ? submitted : 1), tww_vita_j2d_shared_tev,
                              double(tww_vita_j2d_shared_quads) / (submitted ? submitted : 1));
                    tww_vita_j2d_flat_quads = tww_vita_j2d_shared_quads = 0;
                    {
                        unsigned n2d[5];
                        GXVitaNative2DStats(n2d);
                        const double fr = submitted ? double(submitted) : 1.0;
                        probe_log(boot_log, "vita-j2d-native enabled=%d game_quads_per_frame=%.1f worker_quads=%.1f draws=%.1f joined=%.1f alpha_test=%.1f no_tex=%.1f\n",
                                  tww_vita_j2d_native, tww_vita_j2d_native_quads / fr, n2d[0] / fr, n2d[1] / fr, n2d[2] / fr, n2d[3] / fr, n2d[4] / fr);
                        tww_vita_j2d_native_quads = 0;
                        probe_log(boot_log, "vita-j2d-native-text enabled=%d glyphs_per_frame=%.1f window_quads=%.1f\n",
                                  tww_vita_j2d_native_text, tww_vita_j2d_native_text_quads / fr, tww_vita_j2d_native_window_quads / fr);
                        tww_vita_j2d_native_text_quads = tww_vita_j2d_native_window_quads = 0;
                        {
                            uint32_t nm[13];
                            aurora_vita_native_material_stats(nm);
                            probe_log(boot_log, "vita-link-native enabled=%d models=%u link_calls_per_frame=%.1f tokens_all=%.1f fallbacks=%.1f blocked=%.1f bp_per_frame=%.1f cached=%u cache_kb=%u rejected_op=%x\n",
                                      tww_vita_link_native, tww_vita_link_native_model_count, tww_vita_link_native_calls / fr,
                                      nm[0] / fr, nm[1] / fr, nm[2] / fr, nm[3] / fr, unsigned(nm[4]), unsigned(nm[5] / 1024), unsigned(nm[6]));
                            probe_log(boot_log, "vita-all-native enabled=%d other_calls_per_frame=%.1f stage_resets=%u state_lists=%.1f state_rejected=%.1f patched=%.1f patch_bytes=%.0f full_resets=%u\n",
                                      tww_vita_all_native, tww_vita_all_native_calls / fr, unsigned(nm[7]), nm[8] / fr, nm[9] / fr, nm[10] / fr, nm[11] / fr, unsigned(nm[12]));
                            {
                                uint32_t na[9];
                                aurora_vita_native_array_stats(na);
                                probe_log(boot_log, "vita-native-arrays enabled=%d new_rejected(size/truncated/draw/aurora/opcode/empty)=%u/%u/%u/%u/%u/%u last_draw=%x last_aurora=%x last_opcode=%x\n",
                                          aurora_vita_native_arrays, unsigned(na[0]), unsigned(na[1]), unsigned(na[2]), unsigned(na[3]), unsigned(na[4]), unsigned(na[5]), unsigned(na[6]), unsigned(na[7]), unsigned(na[8]));
                            }
                            tww_vita_link_native_calls = tww_vita_all_native_calls = 0;
                            uint32_t np[14] = {};
                            GXVitaNativeParticleStats(np);
                            probe_log(boot_log, "vita-native-particles enabled=%d game_quads_per_frame=%.1f native=%.1f gx=%.1f last_gx_reason=%u gx_by_reason(1stages/2order/3texgen/4fog/5alpha/6op/7colour/8alpha_args/9range)=%.1f/%.1f/%.1f/%.1f/%.1f/%.1f/%.1f/%.1f/%.1f\n",
                                      aurora_vita_native_particles, tww_vita_particle_quads / fr, np[0] / fr, np[1] / fr, unsigned(np[2]),
                                      np[5] / fr, np[6] / fr, np[7] / fr, np[8] / fr, np[9] / fr, np[10] / fr, np[11] / fr, np[12] / fr, np[13] / fr);
                            tww_vita_particle_quads = 0;
                            probe_log(boot_log, "vita-weather native=%d quads_per_frame=%.1f gx_quads_per_frame=%.1f noop_alpha_test=%d alpha_tests_skipped_per_frame=%.1f\n",
                                      tww_vita_weather_native, tww_vita_weather_quads / fr, tww_vita_weather_gx_quads / fr,
                                      aurora_vita_noop_alpha_test, np[3] / fr);
                            tww_vita_weather_quads = tww_vita_weather_gx_quads = 0;
                            uint32_t qc[4];
                            GXVitaNativeQuadCacheStats(qc);
                            {
                                uint32_t wb[2];
                                GXVitaWeatherBatchStats(wb);
                                probe_log(boot_log, "vita-weather-batch enabled=%d batches_per_frame=%.1f fallbacks=%u worker_batches_per_frame=%.1f lost_quads=%u same_skip=%d\n",
                                          tww_vita_weather_batch, tww_vita_weather_batches / fr, tww_vita_weather_batch_fallbacks,
                                          wb[0] / fr, unsigned(wb[1]), aurora_vita_n2d_same_skip);
                                tww_vita_weather_batches = tww_vita_weather_batch_fallbacks = 0;
                                probe_log(boot_log, "vita-auto-lists enabled=%d tokens_per_frame=%.1f registered=%u rejected=%u changed=%u rejected_direct=%u rejected_not_geometry=%u rejected_full=%u\n",
                                          aurora_vita_auto_lists, aurora_vita_auto_list_stats[0] / fr, aurora_vita_auto_list_stats[1],
                                          aurora_vita_auto_list_stats[2], aurora_vita_auto_list_stats[3], aurora_vita_auto_list_stats[4],
                                          aurora_vita_auto_list_stats[5], aurora_vita_auto_list_stats[6]);
                                aurora_vita_auto_list_stats[0] = 0;
                                if (aurora_vita_begin_census) {
                                    uintptr_t bc[12];
                                    uint32_t bn[12], bv[12], bl[12];
                                    const uint32_t m = GXVitaBeginCensus2(bc, bn, bv, bl, 12);
                                    char line[768];
                                    int len = snprintf(line, sizeof line, "vita-gx-begin(caller:calls/frame:native_tokens/frame:layout_attr*10+type)");
                                    for (uint32_t k = 0; k < m && len < (int)sizeof line - 48; ++k)
                                        len += snprintf(line + len, sizeof line - len, " %#x:%.1f:%.1f:%u", unsigned(bc[k]), bn[k] / fr, bv[k] / fr, unsigned(bl[k]));
                                    probe_log(boot_log, "%s\n", line);
                                }
                            }
                            {
                                // 03.38 AUTO NATIVE IMMEDIATE, native quad timing, prepared shapes.
                                unsigned* ai = aurora_vita_auto_immediate_stats;
                                uint32_t wi[25];
                                GXVitaAutoImmediateStats(wi);
                                probe_log(boot_log, "vita-auto-immediate enabled=%d converted_per_frame=%.1f quads_per_frame=%.1f rejected(prim/layout/list/size/published)=%u/%u/%u/%u/%u worker_native_per_frame=%.1f worker_gx_per_frame=%.1f worker_quads_per_frame=%.1f fog_quads_per_frame=%.1f notex_quads_per_frame=%.1f lit_quads_per_frame=%.1f\n",
                                          aurora_vita_auto_immediate, ai[0] / fr, ai[1] / fr, ai[2], ai[3], ai[4], ai[5], ai[6],
                                          wi[0] / fr, wi[1] / fr, wi[2] / fr, wi[19] / fr, wi[20] / fr, GXVitaLitQuads() / fr);
                                {
                                    uint32_t gc[8], gn[8], gw[8];
                                    const uint32_t m = GXVitaAutoImmediateGxCallers(gc, gn, gw, 8);
                                    char line[512];
                                    int len = snprintf(line, sizeof line, "vita-auto-immediate-gx-callers(caller:draws/frame:why)");
                                    for (uint32_t k = 0; k < m && len < (int)sizeof line - 40; ++k)
                                        len += snprintf(line + len, sizeof line - len, " %#x:%.1f:%u", unsigned(gc[k]), gn[k] / fr, unsigned(gw[k]));
                                    probe_log(boot_log, "%s\n", line);
                                }
                                probe_log(boot_log, "vita-auto-immediate-gx-why 2order=%u 3texgen=%u 4fog=%u 5alpha=%u 6op=%u 7colour=%u 8alpha_args=%u 9range=%u 10off=%u 11stages=%u 12indirect=%u 13texgens=%u 14ras_twice=%u 15chan_id=%u 16lighting=%u 17mat_src=%u 18no_vtx_colour=%u\n",
                                          wi[5], wi[6], wi[7], wi[8], wi[9], wi[10], wi[11], wi[12], wi[13], wi[14], wi[15], wi[16], wi[17], wi[18], wi[21], wi[22], wi[23]);
                                for (int k = 0; k < 8; ++k)
                                    ai[k] = 0;
                                uint32_t qt[6];
                                GXVitaNativeQuadTiming(qt);
                                const double n = qt[0] ? double(qt[0]) : 1.0;
                                probe_log(boot_log, "vita-native-quad-timing quads_sampled=%u setup_us=%.2f vertices_us=%.2f record_us=%.2f total_us=%.2f worker_blocks_per_frame=%.1f quads_per_block=%.1f\n",
                                          unsigned(qt[0]), qt[1] / n, qt[2] / n, qt[3] / n, (qt[1] + qt[2] + qt[3]) / n,
                                          qt[4] / fr, qt[4] ? double(qt[5]) / qt[4] : 0.0);
                                {
                                    // 03.69 FAST VERTEX LIGHTING: lit immediate tokens and vertices per frame, the
                                    // worker time on their per-vertex colours and TEV fit, and fits per frame.
                                    unsigned long long il[5];
                                    GXVitaImmLitStats(il);
                                    const unsigned long long reused = GXVitaImmLitReused();
                                    probe_log(boot_log, "vita-imm-lit fast=%d tokens_per_frame=%.1f verts_per_frame=%.0f light_ms=%.2f tev_ms=%.2f tev_fits_per_frame=%.0f lit_reused_per_frame=%.0f\n",
                                              aurora_vita_fast_imm_light, il[0] / fr, il[1] / fr, il[2] / fr / 1000.0, il[3] / fr / 1000.0, il[4] / fr, reused / fr);
                                    // 03.73 PREPARED LOOKUP CACHE: lookups answered from each side's copy, per frame.
                                    uint32_t pc[4];
                                    aurora_vita_prepared_cache_stats(pc);
                                    probe_log(boot_log, "vita-prepared-cache enabled=%d game_hits=%.0f game_misses=%.1f worker_hits=%.0f worker_misses=%.1f\n",
                                              aurora_vita_prepared_cache, pc[0] / fr, pc[1] / fr, pc[2] / fr, pc[3] / fr);
                                    // 03.74 NATIVE MATRICES: matrix tokens written by the game and processed by the worker.
                                    uint32_t nx[2];
                                    aurora_vita_native_xf_stats(nx);
                                    probe_log(boot_log, "vita-native-xf enabled=%d written_per_frame=%.0f processed_per_frame=%.0f\n",
                                              aurora_vita_native_xf, nx[0] / fr, nx[1] / fr);
                                    // 03.71 FAST WEATHER QUADS: particle-block quads that reused the previous fit, and fits made.
                                    uint32_t wf[2];
                                    GXVitaWeatherFitStats(wf);
                                    probe_log(boot_log, "vita-weather-fit reuse=%d reused_per_frame=%.0f fits_per_frame=%.0f\n",
                                              aurora_vita_weather_fit_reuse, wf[0] / fr, wf[1] / fr);
                                }
                                unsigned* nb = aurora_vita_native_block_stats;
                                probe_log(boot_log, "vita-native-blocks enabled=%d blocks_per_frame=%.1f quads_per_frame=%.1f joined_per_frame=%.1f moved_bp_per_frame=%.1f\n",
                                          aurora_vita_native_blocks, nb[0] / fr, nb[1] / fr, nb[2] / fr, nb[3] / fr);
                                for (int k = 0; k < 4; ++k)
                                    nb[k] = 0;
                                uint32_t pr[6];
                                GXVitaPreparedRegStats(pr);
                                probe_log(boot_log, "vita-prepared-register ok=%u failed_parse=%u already=%u over_budget=%u no_mapping=%u mode0_kb=%u/4096\n",
                                          unsigned(pr[4]), unsigned(pr[0]), unsigned(pr[1]), unsigned(pr[2]), unsigned(pr[3]), unsigned(pr[5] / 1024));
                            }
                            {
                                // 03.46 POINT 2 CENSUS: shape lists still drawn by GX.
                                uintptr_t sa[12];
                                uint32_t sn[12], sb[12], sf[12];
                                const uint32_t m = GXVitaShapeCensus(sa, sn, sb, sf, 12);
                                char line[900];
                                int len = snprintf(line, sizeof line, "vita-gx-shapes(archive|addr:kind:first_cmd:bytes:calls/frame) data_base=%p",
                                                   static_cast<void*>(tww_vita_shape_stats));
                                for (uint32_t k = 0; k < m && len < (int)sizeof line - 60; ++k) {
                                    int kind = -1;
                                    const char* name = tww_vita_list_name(reinterpret_cast<const void*>(sa[k]), &kind);
                                    // 03.47: lists outside the archives (in the game's own data) by address.
                                    if (name)
                                        len += snprintf(line + len, sizeof line - len, " %s:%d:%02x:%u:%.1f", name, kind,
                                                        unsigned(sf[k]), unsigned(sb[k]), sn[k] / fr);
                                    else
                                        len += snprintf(line + len, sizeof line - len, " %08x:-:%02x:%u:%.1f", unsigned(sa[k]),
                                                        unsigned(sf[k]), unsigned(sb[k]), sn[k] / fr);
                                }
                                probe_log(boot_log, "%s\n", line);
                                uint32_t w2[4];
                                GXVitaWhy2Shape(w2);
                                probe_log(boot_log, "vita-native-late-texture draws_per_frame=%.1f why2_stages(coord<<4|map)=%08x stages|texgens<<8|tg_type<<16|tg_src<<24=%08x stage0_colour_abcd=%08x stage1_colour_abcd=%08x\n",
                                          GXVitaLateTextureDraws() / fr, unsigned(w2[0]), unsigned(w2[1]), unsigned(w2[2]), unsigned(w2[3]));
                            }
                            probe_log(boot_log, "vita-native-quad-cache enabled=%d hits_per_frame=%.1f misses_per_frame=%.1f stale=%u batch_full=%u\n",
                                      aurora_vita_n2d_cache, qc[0] / fr, qc[1] / fr, unsigned(qc[2]), unsigned(qc[3]));
                            probe_log(boot_log, "vita-vertices fast=%d fast_writes_per_frame=%.0f bulk=%d bulk_blocks_per_frame=%.1f bulk_kb_per_frame=%.1f\n",
                                      aurora_vita_fast_vertices, aurora_vita_fast_vertex_writes / fr, aurora_vita_bulk_vertices,
                                      aurora_vita_bulk_draws / fr, aurora_vita_bulk_bytes / fr / 1024.0);
                            aurora_vita_fast_vertex_writes = aurora_vita_bulk_draws = aurora_vita_bulk_bytes = 0;
                            unsigned pu[4];
                            aurora_vita_patcher_usage(pu);
                            probe_log(boot_log, "vita-shader-patcher host_kb=%u buffer_kb=%u/1024 vertex_usse_kb=%u/4096 fragment_usse_kb=%u/2048\n",
                                      pu[0], pu[1], pu[2], pu[3]);
                        }
                        unsigned mbf[5];
                        aurora_vita_material_bp_filter_stats(mbf);
                        probe_log(boot_log, "vita-material-bp-filter enabled=%d lists_per_frame=%.1f shape_lists=%.1f fallbacks=%.1f bp_in=%.1f bp_sent=%.1f\n",
                                  aurora_vita_material_bp_filter, mbf[0] / fr, mbf[4] / fr, mbf[1] / fr, mbf[2] / fr, mbf[3] / fr);
                    }
                    if (tww_vita_star_frames) {
                        probe_log(boot_log, "vita-stars enabled=%d frames=%u batched_stars_per_frame=%.1f draws_per_frame=%.2f\n", tww_vita_star_batch,
                                  tww_vita_star_frames, double(tww_vita_star_count) / tww_vita_star_frames,
                                  double(tww_vita_star_draws) / tww_vita_star_frames);
                        tww_vita_star_frames = tww_vita_star_count = tww_vita_star_draws = 0;
                    }
                    if (tww_vita_magma_frames) {
                        probe_log(boot_log, "vita-magma enabled=%d frames=%u batched_per_frame=%.1f single_per_frame=%.1f\n", tww_vita_magma_batch,
                                  tww_vita_magma_frames, double(tww_vita_magma_batched) / tww_vita_magma_frames,
                                  double(tww_vita_magma_single) / tww_vita_magma_frames);
                        tww_vita_magma_frames = tww_vita_magma_batched = tww_vita_magma_single = 0;
                    }
                    tww_vita_vrkumo_frames = tww_vita_vrkumo_sprites[0] = tww_vita_vrkumo_sprites[1] = tww_vita_vrkumo_skipped = 0;
                    tww_vita_vrkumo_area_milli[0] = tww_vita_vrkumo_area_milli[1] = 0;
                }
                // 02.99: where textures live (CDRAM arena or the slower spill arenas).
                unsigned arena_used = 0, arena = 0, main_spill = 0, phycont_spill = 0, textures = 0, retired = 0;
                aurora_vita_texture_residency(&arena_used, &arena, &main_spill, &phycont_spill, &textures, &retired);
                probe_log(boot_log, "vita-textures cdram_used_kb=%u cdram_kb=%u main_spill_kb=%u phycont_spill_kb=%u textures=%u retired_kb=%u\n",
                          arena_used, arena, main_spill, phycont_spill, textures, retired);
            }
        }
        tww_vita_prof_report(boot_log, submitted, probe_log);
        tww_vita_threads_report(boot_log, submitted, probe_log);
        {
            // GPU passes per frame: scenes (each a full tile-memory load/store of
            // its target), their size in thousands of pixels, depth loads and
            // stores, and EFB-to-texture copies.
            static unsigned long long previous_scenes, previous_pixels, previous_depth, previous_copies;
            unsigned long long scenes, pixels, depth;
            aurora_vita_scene_totals(&scenes, &pixels, &depth);
            const unsigned long long copies = aurora_vita_tex_copies();
            probe_log(boot_log, "vita-gpu-per-frame-x10 scenes=%lu kpixels=%lu depth_passes=%lu copies=%lu\n",
                      static_cast<unsigned long>((scenes - previous_scenes) * 10 / submitted),
                      static_cast<unsigned long>((pixels - previous_pixels) / submitted / 100),
                      static_cast<unsigned long>((depth - previous_depth) * 10 / submitted),
                      static_cast<unsigned long>((copies - previous_copies) * 10 / submitted));
            previous_scenes = scenes;
            previous_pixels = pixels;
            previous_depth = depth;
            previous_copies = copies;
        }
        aurora_vita_log_waits(submitted);
        // 02.67/02.68 SLOW-SCENE DIAGNOSIS: a 10 s window under 8 fps (the Ganondorf fire story ran at
        // ~2.5 fps for 3 minutes) starts GPU PROFILE AUTO by itself, with the suspects first. 02.68:
        // it runs its whole list (cut-aways inside the scene run fast; 02.67 stopped on them) and
        // stops early only after three fast windows in a row.
        static const int kDiagOrder[] = {0, 5, 7, 9, 0, 6, 1, 2, 3, 4, 8, 10, 11};
        static int diag_step = -1, diag_fast = 0;
        static unsigned diag_previous = 0, diag_sudden_done = 0;
        // 02.73: also a sudden drop (under 15 fps and to under two thirds of the previous window,
        // as sailing from ~23 to ~13 fps with nothing new on screen); at most three such runs.
        // 02.75: against the best of the last six windows, so a drop in two steps (23 -> 17 -> 12 fps
        // sailing) counts too.
        static unsigned diag_recent[6];
        unsigned best_recent = 0;
        for (unsigned v : diag_recent)
            best_recent = v > best_recent ? v : best_recent;
        const bool sudden = best_recent >= 150 && submitted < 150 && submitted * 3 < best_recent * 2 &&
                            diag_sudden_done < 3;
        for (int i = 5; i > 0; --i)
            diag_recent[i] = diag_recent[i - 1];
        diag_recent[0] = submitted;
        diag_previous = submitted;
        // 02.82: off by default (AUTO SLOW-SCENE DIAG): its windows hide whole groups (the room, the
        // lava, blended draws) while they measure, which looked like bugs during the Gohma fight.
        if (tww_vita_auto_diag && diag_step < 0 && !tww_vita_gpu_profile && (submitted < 80 || sudden)) {
            if (sudden && submitted >= 80)
                ++diag_sudden_done;
            diag_step = 0;
            diag_fast = 0;
            probe_log(boot_log, "vita-slow-scene-diag start fps_x10=%u\n", submitted);
            tww_vita_gpu_profile = 1;
            aurora_vita_set_gpu_profile_skip(kDiagOrder[0]);
            aurora_vita_set_gpu_timing(1);
        }
        // 02.43 GPU PROFILE: name the skip of the window just measured, then move to the next.
        const int profile_skip = aurora_vita_gpu_profile_skip();
        if (tww_vita_gpu_profile)
            probe_log(boot_log, "vita-gpu-profile window=%s fps_x10=%u\n", aurora_vita_gpu_profile_skip_name(profile_skip), submitted);
        aurora_vita_log_gpu_scenes();
        aurora_vita_program_profile_step(copies_sink, submitted); // 03.53 GPU PROFILE PROGRAMS
        aurora_vita_shader_dictionary_step(copies_sink, submitted); // 03.60 SHADER DICTIONARY
        {
            char line[96];
            std::snprintf(line, sizeof line, "vita-float-indirect-native built=%u", aurora_vita_float_indirect_native_built());
            copies_sink(line);
        }
        aurora_vita_razor_report(razor_sink); // 02.98 RAZOR METRICS
        if (diag_step >= 0) {
            diag_fast = submitted >= 120 ? diag_fast + 1 : 0;
            if (++diag_step >= int(sizeof kDiagOrder / sizeof kDiagOrder[0]) || diag_fast >= 3) {
                probe_log(boot_log, "vita-slow-scene-diag end steps=%d fps_x10=%u\n", diag_step, submitted);
                diag_step = -1;
                tww_vita_gpu_profile = 0;
                aurora_vita_set_gpu_profile_skip(0);
                aurora_vita_set_gpu_timing(0);
            } else {
                aurora_vita_set_gpu_profile_skip(kDiagOrder[diag_step]);
            }
        } else if (tww_vita_gpu_profile == 2) {
            // 02.97 CLOUDS: none, sky_clouds, cloud_noblend, cloud_nodepth, cloud_small, cloud_first, sky.
            static const int kCloudOrder[] = {0, 13, 15, 16, 17, 18, 8};
            static int cloud_step = 0;
            cloud_step = (cloud_step + 1) % int(sizeof kCloudOrder / sizeof kCloudOrder[0]);
            aurora_vita_set_gpu_profile_skip(kCloudOrder[cloud_step]);
        } else if (tww_vita_gpu_profile)
            aurora_vita_set_gpu_profile_skip((profile_skip + 1) % aurora_vita_gpu_profile_skip_count());
        aurora_vita_log_copies(copies_sink);
        for (unsigned i = 0; i < 7; ++i)
            previous_phase[i] = phase[i];
        previous_drain_us = drain_us;
        total_admission_us = total_game_us = total_submit_us = total_events_us = 0;
        last_report = now;
        last_presented = presented;
        submitted = 0;
    }
}

static void copies_sink(const char* line) { probe_log(boot_log, "%s\n", line); }
