#include "pc/game_hooks.h"
#include "pc/pc_gpu_opts.h"
#include "pc/pc_harness.h"
#include "pc/pc_controls.h"
#include "pc_internal.h"

#include "d/d_com_inf_game.h"

#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/si.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <sys/time.h>
#include <cstdio>
#include <cstring>


extern "C" OSTime OSGetSystemTime()
{
    constexpr OSTime GameCubeEpoch = 946684800;
    timeval utc{};
    if (gettimeofday(&utc, nullptr) != 0)
        return OSGetTime();
    return (static_cast<OSTime>(utc.tv_sec) - GameCubeEpoch) * OS_TIMER_CLOCK
        + static_cast<OSTime>(utc.tv_usec) * OS_TIMER_CLOCK / 1000000;
}

extern "C" u32 SIProbe(s32 channel)
{
    return channel == 0 ? SI_GC_CONTROLLER : SI_ERROR_NO_RESPONSE;
}

static unsigned long long g_paceUs; // 03.86: slept in the frame limiter
extern "C" void pc_frame_pace(unsigned long long period_ns)
{
    static uint64_t previous_us;
    const uint64_t deadline_us = previous_us + period_ns / 1000;
    const uint64_t now_us = sceKernelGetProcessTimeWide();
    if (now_us < deadline_us)
        sceKernelDelayThread(static_cast<unsigned int>(deadline_us - now_us));
    previous_us = sceKernelGetProcessTimeWide();
    g_paceUs += previous_us - now_us;
}

extern "C" void pc_heaps_created() { pc_milestone("vita-game-heaps-ready"); }
extern "C" void pc_copydate_loaded(int status, const char *date)
{
    pc::writef(2, "COPYDATE status=%d date=%.64s\n", status, date ? date : "");
    pc_milestone("vita-copydate-read-complete");
}

void pc_logo_scene_created_hook() { pc_milestone("vita-logo-scene-created"); }
bool pc_logo_dvd_synced(dScnLogo_c *)
{
    static bool logged;
    if (!logged) {
        logged = true;
        pc_milestone("vita-logo-resources-synced");
    }
    return false;
}

extern "C" void pc_opening_scene_called()
{
    static bool logged;
    if (!logged) {
        logged = true;
        pc_milestone("vita-opening-scene-requested");
    }
}
extern "C" unsigned int aurora_vita_presented_frames();
extern "C" void tww_vita_gxm_wait_totals(uint64_t* staging, uint64_t* finish);
// Also follows room changes within a stage, such as sailing between islands.
extern "C" void pc_tev_survey_location()
{
    static char previous_stage[9]{};
    static int previous_room = -2;
    const char *stage = dComIfGp_getStartStageName();
    const int room = dComIfGp_roomControl_getStayNo();
    if (room == previous_room && std::strncmp(previous_stage, stage, 8) == 0)
        return;
    // 02.34: a summary of the zone being left (at least 5 s in it): average fps and the
    // time each frame waited for the GPU, so long play sessions read zone by zone.
    {
        static unsigned long long zone_start;
        static unsigned int zone_frames;
        static uint64_t zone_staging, zone_finish;
        const unsigned long long now = sceKernelGetSystemTimeWide();
        const unsigned int frames = aurora_vita_presented_frames();
        uint64_t staging = 0, finish = 0;
        tww_vita_gxm_wait_totals(&staging, &finish);
        if (zone_start && previous_room != -2 && now - zone_start >= 5000000ull) {
            const unsigned int n = frames - zone_frames;
            const double seconds = double(now - zone_start) / 1e6;
            pc::writef(2, "vita-zone stage=%.8s room=%d seconds=%.0f fps=%.1f gpu_wait_ms_per_frame=%.1f\n",
                       previous_stage, previous_room, seconds, n / seconds,
                       n ? double((staging - zone_staging) + (finish - zone_finish)) / 1000.0 / n : 0.0);
        }
        zone_start = now;
        zone_frames = frames;
        zone_staging = staging;
        zone_finish = finish;
    }
    std::snprintf(previous_stage, sizeof(previous_stage), "%.8s", stage);
    previous_room = room;
    pc::writef(2, "tev-location stage=%.8s room=%d t_ms=%llu\n", previous_stage, room,
               static_cast<unsigned long long>(sceKernelGetSystemTimeWide() / 1000));
}

extern "C" void aurora_vita_native_material_reset(); // 03.20 command_processor.cpp
extern "C" void aurora_vita_auto_lists_reset(); // 03.36 GXDispList.cpp AUTO NATIVE LISTS

extern "C" void pc_stage_created(const char *stage, int room, int files, int dzs)
{
    aurora_vita_native_material_reset();
    aurora_vita_auto_lists_reset();
    pc::writef(2, "stage %.8s room=%d files=%d dzs=%d t_ms=%llu\n", stage, room, files, dzs,
               static_cast<unsigned long long>(sceKernelGetSystemTimeWide() / 1000));
    pc_milestone("vita-stage-created");
}

extern "C" void aurora_vita_request_title_probe();

extern "C" void pc_title_drawn()
{
    static bool logged;
    if (!logged) {
        logged = true;
        pc_milestone("vita-title-draw-submitted");
        aurora_vita_request_title_probe();
    }
}

extern "C" void pc_name_scene_drawn(int main_proc, int card_proc, int draw_proc)
{
    static int last_main = -1, last_card = -1, last_draw = -1;
    if (main_proc != last_main || card_proc != last_card || draw_proc != last_draw) {
        last_main = main_proc;
        last_card = card_proc;
        last_draw = draw_proc;
        pc::writef(2, "file-select main=%d card=%d draw=%d\n", main_proc, card_proc, draw_proc);
        pc_milestone("vita-file-select-draw");
    }
}

extern "C" void pc_play_stage_started(const char *stage, int room, int point, int layer)
{
    pc::writef(2, "play stage %.8s room=%d point=%d layer=%d t_ms=%llu\n", stage, room, point, layer,
               static_cast<unsigned long long>(sceKernelGetSystemTimeWide() / 1000));
    pc_milestone("vita-play-stage-started");
}

extern "C" void pc_trace_scene(int process)
{
    pc::writef(2, "scene process=0x%x\n", process);
    pc_milestone("vita-scene-request");
}

extern "C" void pc_trace_resource(const char *path, int entry)
{
    pc::writef(2, "resource entry=%d path=%s\n", entry, path ? path : "");
}

extern "C" void tww_vita_heap_overlap(const void* heap, const void* block, u32 size,
                                       const void* next, u32 next_size, uintptr_t end, uintptr_t next_start)
{
    pc::writef(2, "heap overlap heap=%p block=%p size=0x%x next=%p next_size=0x%x end=0x%lx next_start=0x%lx\n",
               heap, block, unsigned(size), next, unsigned(next_size),
               static_cast<unsigned long>(end), static_cast<unsigned long>(next_start));
    pc_milestone("vita-heap-overlap");
}

extern "C" [[noreturn]] void pc_panic(const char *file, int line)
{
    pc::writef(2, "game panic %s:%d\n", file, line);
    pc::writef(2, "panic anchor=0x%08lx\n", static_cast<unsigned long>(reinterpret_cast<uintptr_t>(&pc_panic)));

    // The Vita toolchain does not expose a uniform unwind API for game objects.
    // Record candidate code addresses within the current thread's stack bounds.
    SceKernelThreadInfo info{};
    info.size = sizeof(info);
    if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) >= 0 && info.stackSize > 0) {
        uintptr_t sp;
        asm volatile("mov %0, sp" : "=r"(sp));
        const uintptr_t base = reinterpret_cast<uintptr_t>(info.stack);
        const uintptr_t top = base + static_cast<uintptr_t>(info.stackSize);
        if (sp >= base && sp < top) {
            for (unsigned i = 0; i < 256 && top - sp >= (i + 1) * sizeof(uintptr_t); ++i) {
                const uintptr_t word = reinterpret_cast<const volatile uintptr_t*>(sp)[i];
                if (word >= 0x81000000U && word < 0x82000000U)
                    pc::writef(2, "panic stack[%u]=0x%08lx\n", i, static_cast<unsigned long>(word));
            }
        }
    }
    pc_milestone("vita-panic-stack-complete");
    pc_exit(12);
}

// Hardware input is read by vita_pad.cpp. These hooks belong to desktop input injection.
extern "C" void pc_pad_feed() {}
extern "C" void pc_pad_read_done() {}
extern "C" int pc_camera_override(float *, float *) { return 0; }
extern "C" void pc_aim_gyro_reset() {}
extern "C" int pc_aim_gyro_turn(int, float *, float *) { return 0; }

// Render at the stock resolution and pace, with one paint per game step.
extern "C" int pc_frame_split() { return 0; }
extern "C" unsigned int pc_frame_wait_retraces(unsigned int count) { return count; }
extern "C" void pc_frame_draw_end() {}
extern "C" void pc_paint_extra_begin() {}
extern "C" void pc_paint_extra_end() {}
extern "C" int pc_paint_is_extra() { return 0; }
extern "C" void pc_dynres_3d_begin() {}
extern "C" void pc_dynres_3d_end() {}
extern "C" int pc_dof_enabled() { return 0; }
extern "C" {
int pc_gpu_groups_level = 0;
// CPU PROFILE (vita_menu.cpp): the painter's time between its PC_GPU_GROUP markers, and each
// game process's own execute and draw time (f_pc_manager.cpp), reported every 10 s.
int tww_vita_cpu_profile = 0;
// 02.65: CPU time of the game's other threads (audio, DVD, card...) and the DSP interrupt
// thread, by name, from their run clocks; reported every 10 s (vita_gxm_frames.cpp).
namespace {
struct RegisteredThread { int thid; char name[12]; unsigned long long last; };
RegisteredThread g_threads[24];
int g_threadCount;
}
void tww_vita_thread_register(const char *name)
{
    const int n = __atomic_fetch_add(&g_threadCount, 1, __ATOMIC_RELAXED);
    if (n >= 24)
        return;
    g_threads[n].thid = sceKernelGetThreadId();
    std::snprintf(g_threads[n].name, sizeof g_threads[n].name, "%s", name);
}
void tww_vita_threads_report(int fd, unsigned int frames, void (*log)(int, const char *, ...))
{
    if (!frames)
        return;
    char line[600];
    int n = std::snprintf(line, sizeof line, "vita-threads-cpu-0.1ms");
    const int count = g_threadCount < 24 ? g_threadCount : 24;
    for (int i = 0; i < count && n < 560; ++i) {
        SceKernelThreadInfo info{};
        info.size = sizeof info;
        if (sceKernelGetThreadInfo(g_threads[i].thid, &info) != 0)
            continue;
        const unsigned long long run = info.runClocks;
        if (g_threads[i].last)
            n += std::snprintf(line + n, sizeof line - n, " %s=%lu", g_threads[i].name,
                               static_cast<unsigned long>((run - g_threads[i].last) / frames / 100));
        g_threads[i].last = run;
    }
    log(fd, "%s\n", line);
}
unsigned long long tww_vita_prof_now(void) { return sceKernelGetProcessTimeWide(); }
namespace {
constexpr int kProfNames = 1024;
unsigned long long g_profProc[2][kProfNames];
unsigned int g_profCount[2][kProfNames];
unsigned long long g_profSection[3];  // execute pass, draw pass, after-draw callback
struct Bucket { const char *name; unsigned long long us; };
Bucket g_buckets[40];
int g_bucketCount;
const char *g_bucketName;
unsigned long long g_bucketStart;
void bucket_close(unsigned long long now)
{
    if (!g_bucketName)
        return;
    int i = 0;
    while (i < g_bucketCount && g_buckets[i].name != g_bucketName)
        ++i;
    if (i == g_bucketCount) {
        if (g_bucketCount == 40)
            return;
        g_buckets[g_bucketCount++] = {g_bucketName, 0};
    }
    g_buckets[i].us += now - g_bucketStart;
}
}
// Play scene marks (d_s_play.cpp): the time since the previous mark goes to the mark's name.
Bucket g_scn[40];
int g_scnCount;
unsigned long long g_scnLast;
void tww_vita_scn_begin(void)
{
    if (tww_vita_cpu_profile)
        g_scnLast = sceKernelGetProcessTimeWide();
}
void tww_vita_scn_mark(const char *name)
{
    if (!tww_vita_cpu_profile)
        return;
    const unsigned long long now = sceKernelGetProcessTimeWide();
    int i = 0;
    while (i < g_scnCount && g_scn[i].name != name && std::strcmp(g_scn[i].name, name) != 0)
        ++i;
    if (i == g_scnCount) {
        if (g_scnCount == 40)
            return;
        g_scn[g_scnCount++] = {name, 0};
    }
    if (g_scnLast)
        g_scn[i].us += now - g_scnLast;
    g_scnLast = now;
}
// J3DMatPacket::draw (J3DPacket.cpp): 0 material load, 1 shape matrix loads, 2 shape lists,
// 3 material packets, 4 shape packets.
unsigned long long g_slots[8];
extern "C" void aurora_vita_game_list_prof(unsigned long long* out14); // 03.72
extern "C" void aurora_vita_dirty_prof(unsigned long long* out2); // 03.72
extern "C" int tww_vita_grass_palette, tww_vita_plant_batch; // 03.80
extern "C" unsigned tww_vita_palette_stats[4];
extern "C" unsigned tww_vita_palette_bad[4]; // 03.81
extern "C" int aurora_vita_sky_late, aurora_vita_solid_first, aurora_vita_skip_empty_scenes;
extern "C" unsigned aurora_vita_order_stats[11];
extern "C" int tww_vita_static_plants;
extern "C" unsigned tww_vita_static_plant_stats[2];
extern "C" int tww_vita_gd_own_lock, aurora_vita_fast_list_tables;
extern "C" void tww_vita_os_lock_take(unsigned* out4);
extern "C" int tww_vita_model_recorder;
extern "C" unsigned tww_vita_model_recorder_stats[16], tww_vita_model_recorder_wrong[4];
extern "C" unsigned tww_vita_model_helper_us();
extern "C" int aurora_vita_fast_registers, aurora_vita_skip_matrix_arrays;
extern "C" unsigned aurora_vita_matrix_array_counts[2];
extern "C" int aurora_vita_fast_lists;
extern "C" unsigned aurora_vita_fast_list_counts[5];
extern "C" int aurora_vita_fast_pipeline;
extern "C" void aurora_vita_fast_pipeline_stats(unsigned* out7);
extern "C" unsigned long long tww_vita_grass_prof[4]; // 03.72 d_grass.cpp
extern "C" unsigned long long tww_vita_crrpos_prof[2]; // 03.74 d_bg_s_acch.cpp
void tww_vita_prof_slot(int slot, unsigned long long value)
{
    if (slot >= 0 && slot < 8)
        g_slots[slot] += value;
}
// Top-level draw-buffer packets by vtable (J3DDrawBuffer.cpp).
struct VtEntry { void *vt; unsigned long long us; unsigned count; };
VtEntry g_vt[64];
void tww_vita_prof_packet(void *vt, unsigned long long us)
{
    unsigned h = (reinterpret_cast<uintptr_t>(vt) >> 2) & 63;
    for (unsigned k = 0; k < 64; ++k, h = (h + 1) & 63) {
        if (g_vt[h].vt == vt || g_vt[h].vt == nullptr) {
            g_vt[h].vt = vt;
            g_vt[h].us += us;
            ++g_vt[h].count;
            return;
        }
    }
}
void aurora_vita_worker_prof(unsigned long long *out, unsigned count);
void aurora_vita_set_worker_prof(int enabled);
void tww_vita_prof_proc(int name, int draw, unsigned long long us)
{
    if (name < 0) {
        g_profSection[name == -2 ? 2 : draw] += us;
        return;
    }
    if (name >= kProfNames)
        name = kProfNames - 1;
    g_profProc[draw][name] += us;
    ++g_profCount[draw][name];
}
// 02.43 GPU PROFILE: the painter phase goes into the GX stream as "vp:<id>" so the renderer
// knows which group each draw belongs to (ids as in aurora lib/gxm/vita_profile.hpp).
extern "C" int tww_vita_gpu_profile;
int tww_vita_gpu_profile = 0;
// 02.49: skeleton (weighted envelope) models also take the native vertex path (d_a_bg.cpp).
extern "C" int tww_vita_native_skinned;
int tww_vita_native_skinned = 1;
static const char *const kVitaPhases[] = {"", "sky", "opa_bg", "shadow_image", "shadow", "alpha_model",
                                          "light_model", "opa_p", "opa", "xlu_bg", "xlu_p1", "xlu",
                                          "particle", "particle_wind", "particle_toon", "filter", "spot",
                                          "maskoff", "motion_blur", "dof", "particle_proj", "invisible", "2d"};
// 02.49 COVERAGE: J3D display lists per painter phase, counted on the game thread: shape
// lists drawn natively (prepared) or through GX, and material lists replayed or translated.
extern "C" void aurora_vita_dl_count_totals(unsigned long long *out);
static unsigned long long g_dlByPhase[24][4], g_dlMark[4];
static unsigned g_dlPhase;
static void vita_dl_phase(unsigned next)
{
    unsigned long long now[4];
    aurora_vita_dl_count_totals(now);
    for (int k = 0; k < 4; ++k) {
        g_dlByPhase[g_dlPhase < 24 ? g_dlPhase : 23][k] += now[k] - g_dlMark[k];
        g_dlMark[k] = now[k];
    }
    g_dlPhase = next;
}
extern "C" void tww_vita_coverage_report(int fd, unsigned frames, void (*log)(int, const char *, ...))
{
    if (!frames)
        return;
    vita_dl_phase(g_dlPhase);
    char line[900];
    int n = std::snprintf(line, sizeof line, "vita-dl-coverage(shape_native/shape_gx/mat_prepared/mat_gx)");
    for (unsigned i = 0; i < 24 && n < 860; ++i) {
        const unsigned long long *c = g_dlByPhase[i];
        if ((c[0] + c[1] + c[2] + c[3]) / frames == 0)
            continue;
        n += std::snprintf(line + n, sizeof line - n, " %s=%lu/%lu/%lu/%lu",
                           i < sizeof kVitaPhases / sizeof kVitaPhases[0] ? (i ? kVitaPhases[i] : "pre") : "other",
                           static_cast<unsigned long>(c[0] / frames), static_cast<unsigned long>(c[1] / frames),
                           static_cast<unsigned long>(c[2] / frames), static_cast<unsigned long>(c[3] / frames));
    }
    log(fd, "%s\n", line);
    std::memset(g_dlByPhase, 0, sizeof g_dlByPhase);
}
static void vita_gpu_phase(const char *name)
{
    for (unsigned i = 1; i < sizeof kVitaPhases / sizeof kVitaPhases[0]; ++i) {
        if (std::strcmp(name, kVitaPhases[i]) == 0) {
            vita_dl_phase(i);
            char marker[8];
            std::snprintf(marker, sizeof marker, "vp:%u", i);
            GXInsertDebugMarker(marker);
            return;
        }
    }
}
void pc_gpu_group(const char *name)
{
    // 02.48: the phase markers also feed the GX worker census (CPU time per painter phase).
    if (name)
        vita_gpu_phase(name);
    if (!tww_vita_cpu_profile || !g_bucketName)
        return;
    const unsigned long long now = sceKernelGetProcessTimeWide();
    bucket_close(now);
    g_bucketName = name;
    g_bucketStart = now;
}
// Called by the 10 s report in vita_gxm_frames.cpp: per-frame 0.1 ms figures, then reset.
void tww_vita_prof_report(int fd, unsigned int frames,
                          void (*log)(int, const char *, ...))
{
    if (!tww_vita_cpu_profile || frames == 0)
        return;
    const auto per = [&](unsigned long long us) { return static_cast<unsigned long>(us / frames / 100); };
    log(fd, "vita-cpu-0.1ms execute=%lu draw_pass=%lu after_draw_cb=%lu\n", per(g_profSection[0]),
        per(g_profSection[1]), per(g_profSection[2]));
    char line[512];
    int n = std::snprintf(line, sizeof line, "vita-cpu-painter-0.1ms");
    for (int i = 0; i < g_bucketCount && n < 480; ++i)
        n += std::snprintf(line + n, sizeof line - n, " %s=%lu", g_buckets[i].name, per(g_buckets[i].us));
    log(fd, "%s\n", line);
    for (int draw = 0; draw < 2; ++draw) {
        // The 14 costliest process names (hex, d_procname.h), time per frame and calls per frame.
        bool used[kProfNames]{};
        n = std::snprintf(line, sizeof line, "vita-cpu-%s-0.01ms", draw ? "draw" : "exec");
        for (int k = 0; k < 14; ++k) {
            int best = -1;
            for (int i = 0; i < kProfNames; ++i)
                if (!used[i] && g_profProc[draw][i] && (best < 0 || g_profProc[draw][i] > g_profProc[draw][best]))
                    best = i;
            if (best < 0)
                break;
            used[best] = true;
            n += std::snprintf(line + n, sizeof line - n, " %x=%lu/%u", best,
                               static_cast<unsigned long>(g_profProc[draw][best] / frames / 10),
                               (g_profCount[draw][best] + frames / 2) / frames);
        }
        log(fd, "%s\n", line);
    }
    // The GX worker (Aurora command_processor.cpp lists the slots): one command in eight is
    // timed, so those times are scaled by 8; counts are per frame.
    unsigned long long w[32];
    aurora_vita_worker_prof(w, 32);
    const auto s8 = [&](unsigned i) { return per(w[i] * 8); };
    const auto cnt = [&](unsigned i) { return static_cast<unsigned long>(w[i] / frames); };
    log(fd, "vita-worker-0.1ms merged=%lu unmerged=%lu bp=%lu cp=%lu xf=%lu xf_indexed=%lu other=%lu render=%lu present=%lu\n",
        s8(0), s8(1), s8(2), s8(3), s8(4), s8(5), s8(6), per(w[19]), per(w[20]));
    log(fd, "vita-worker-count merged=%lu unmerged=%lu bp=%lu cp=%lu xf=%lu xf_indexed=%lu\n",
        cnt(7), cnt(8), cnt(9), cnt(10), cnt(11), cnt(12));
    log(fd, "vita-worker-unmerged-0.1ms arrays=%lu pipeline=%lu textures=%lu bind_groups=%lu uniforms=%lu record=%lu\n",
        s8(13), s8(14), s8(15), s8(16), s8(17), s8(18));
    {
        // 02.28: the timer itself. Every sampled command pays about one timer read in its
        // own time, and a sampled unmerged draw about 13 (its parts are timed too), so the
        // cheap, frequent commands (BP above all) look far costlier than they are. This
        // line takes that cost out: real worker time by kind.
        static unsigned long long timerNs = 0;
        if (timerNs == 0) {
            const unsigned long long a = sceKernelGetProcessTimeWide();
            unsigned long long sink = 0;
            for (int i = 0; i < 4000; ++i)
                sink += sceKernelGetProcessTimeWide();
            const unsigned long long b = sceKernelGetProcessTimeWide();
            timerNs = (b - a) * 1000ull / 4000ull + (sink & 0); // ns per read
            if (timerNs == 0)
                timerNs = 1;
        }
        const auto adj = [&](unsigned slot, unsigned countSlot, unsigned reads) -> unsigned long {
            const unsigned long long t = w[slot] * 8ull * 1000ull; // ns
            const unsigned long long o = w[countSlot] * reads * timerNs;
            return static_cast<unsigned long>((t > o ? t - o : 0) / 1000ull / frames / 100);
        };
        log(fd, "vita-worker-real-0.1ms timer_ns=%lu merged=%lu unmerged=%lu bp=%lu cp=%lu xf=%lu aurora=%lu\n",
            static_cast<unsigned long>(timerNs), adj(0, 7, 1), adj(1, 8, 13), adj(2, 9, 1), adj(3, 10, 1),
            adj(4, 11, 1), adj(21, 23, 1));
    }
    log(fd, "vita-worker-aurora-0.1ms aurora=%lu aurora_count=%lu texobj=%lu tlut=%lu task=%lu rest=%lu "
            "texobj_count=%lu task_count=%lu rest_count=%lu\n",
        s8(21), cnt(23), s8(24), s8(25), s8(26), s8(27), cnt(28), cnt(29), cnt(30));
    n = std::snprintf(line, sizeof line, "vita-cpu-scene-0.1ms");
    for (int i = 0; i < g_scnCount && n < 480; ++i)
        n += std::snprintf(line + n, sizeof line - n, " %s=%lu", g_scn[i].name, per(g_scn[i].us));
    log(fd, "%s\n", line);
    for (int i = 0; i < g_scnCount; ++i)
        g_scn[i].us = 0;
    log(fd, "vita-cpu-j3d-0.1ms mat_load=%lu predraw=%lu packet_dl=%lu shape_mtx=%lu shape_dl=%lu mat_packets=%lu shape_packets=%lu\n",
        per(g_slots[0]), per(g_slots[5]), per(g_slots[6]), per(g_slots[1]), per(g_slots[2]),
        static_cast<unsigned long>(g_slots[3] / frames), static_cast<unsigned long>(g_slots[4] / frames));
    std::memset(g_slots, 0, sizeof g_slots);
    {
        // 03.72 GAME LIST PROFILE: game-thread GXCallDisplayList by step (0.1 ms per frame):
        // dirty state, token attempts, census, FIFO copy, total; calls and KB per frame;
        // material lists then shape lists. And __GXSetDirtyState from every caller.
        unsigned long long lp[14], dp[2];
        aurora_vita_game_list_prof(lp);
        aurora_vita_dirty_prof(dp);
        log(fd, "vita-game-lists-0.1ms material=%lu/%lu/%lu/%lu/%lu;%lu;%lukb shape=%lu/%lu/%lu/%lu/%lu;%lu;%lukb dirty_all=%lu;%lu (dirty/tokens/census/copy/total;calls;kb)\n",
            per(lp[0]), per(lp[1]), per(lp[2]), per(lp[3]), per(lp[4]),
            static_cast<unsigned long>(lp[5] / frames), static_cast<unsigned long>(lp[6] / frames / 1024),
            per(lp[7]), per(lp[8]), per(lp[9]), per(lp[10]), per(lp[11]),
            static_cast<unsigned long>(lp[12] / frames), static_cast<unsigned long>(lp[13] / frames / 1024),
            per(dp[0]), static_cast<unsigned long>(dp[1] / frames));
    }
    {
        // 03.72 GRASS CPU: fast grass list building and GXCallDisplayList (0.1 ms per frame),
        // vertices and lists per frame.
        log(fd, "vita-grass-cpu-0.1ms build=%lu call=%lu vertices=%lu lists=%lu\n", per(tww_vita_grass_prof[0]),
            per(tww_vita_grass_prof[1]), static_cast<unsigned long>(tww_vita_grass_prof[2] / frames),
            static_cast<unsigned long>(tww_vita_grass_prof[3] / frames));
        std::memset(tww_vita_grass_prof, 0, sizeof tww_vita_grass_prof);
        // 03.80 PALETTE BATCHES: grass, trees, bushes and flowers joined ten matrices at a time.
        log(fd, "vita-palette-batch grass=%d plants=%d lists_per_frame=%lu draws_per_frame=%lu kb_per_frame=%lu not_understood=%u last=%08x:%u:%08x%08x\n",
            tww_vita_grass_palette, tww_vita_plant_batch, static_cast<unsigned long>(tww_vita_palette_stats[0] / frames),
            static_cast<unsigned long>(tww_vita_palette_stats[1] / frames),
            static_cast<unsigned long>(tww_vita_palette_stats[2] / frames / 1024), tww_vita_palette_stats[3],
            tww_vita_palette_bad[0], tww_vita_palette_bad[1], tww_vita_palette_bad[2], tww_vita_palette_bad[3]);
        // 03.82 FAST LIST CALLS: KB per frame searched for array pointers and KB spared, native lists
        // answered from their decoded copy, lists that did not fit in the cache (all per frame) and
        // resets of the full cache in this report.
        {
            unsigned* fl = aurora_vita_fast_list_counts;
            log(fd, "vita-fast-lists enabled=%d searched_kb=%lu spared_kb=%lu reused=%lu no_room=%lu full_resets=%u\n",
                aurora_vita_fast_lists, static_cast<unsigned long>(fl[0] / frames / 1024),
                static_cast<unsigned long>(fl[1] / frames / 1024), static_cast<unsigned long>(fl[2] / frames),
                static_cast<unsigned long>(fl[3] / frames), fl[4]);
            for (int k = 0; k < 5; ++k) fl[k] = 0;
        }
        // 03.85 MODELS ON TWO CORES, per frame: packets recorded by the helper and appended, packets it
        // left, packets the game thread drew first, draw buffers; waits for the packet in progress
        // (x10) and their us; the helper's own time (0.1 ms). Since the start: packets drawn both ways
        // and different ones. left_by: material list, shape list, draw list, matrix, bump, room.
        {
            unsigned* m = tww_vita_model_recorder_stats;
            const unsigned f = unsigned(frames);
            log(fd, "vita-model-recorder enabled=%d appended=%u left=%u taken=%u buffers=%u waits_x10=%u wait_us=%u helper=%u checked=%u wrong=%u left_by=%u/%u/%u/%u/%u/%u\n",
                tww_vita_model_recorder, m[0] / f, m[1] / f, m[2] / f, m[3] / f, m[4] * 10 / f, m[5] / f,
                tww_vita_model_helper_us() / f / 100, m[6], m[7], m[8] / f, m[9] / f, m[10] / f, m[11] / f, m[12] / f, m[13] / f);
            if (m[7])
                log(fd, "vita-model-recorder-wrong packet=%u drawn=%u recorded=%u same=%u\n", tww_vita_model_recorder_wrong[0],
                    tww_vita_model_recorder_wrong[1], tww_vita_model_recorder_wrong[2], tww_vita_model_recorder_wrong[3]);
            for (int k = 0; k < 14; ++k)
                if (k != 6 && k != 7)
                    m[k] = 0;
        }
        // 03.86: waits for the OS lock (interrupts disabled) held by another thread, per frame: how many
        // (x10) and us, of the game thread and of the others; and the frame limiter's sleep.
        {
            unsigned w[4];
            tww_vita_os_lock_take(w);
            const unsigned f = unsigned(frames);
            log(fd, "vita-os-lock own_gd_lock=%d list_tables=%d game_waits_x10=%u game_us=%u others_waits_x10=%u others_us=%u pace_us=%u\n",
                tww_vita_gd_own_lock, aurora_vita_fast_list_tables, w[0] * 10 / f, w[1] / f, w[2] * 10 / f, w[3] / f, unsigned(g_paceUs / f));
            g_paceUs = 0;
        }
        // 03.89: draw order of the main scene, and the scenes saved (totals of this window).
        {
            unsigned o[11];
            for (int k = 0; k < 11; ++k)
                o[k] = __atomic_exchange_n(&aurora_vita_order_stats[k], 0u, __ATOMIC_RELAXED);
            log(fd, "vita-draw-order sky_late=%d passes=%u moved=%u sky_draws=%u ahead=%u kept=%u stop_alpha=%u stop_other=%u solid_first=%d runs=%u solids=%u empty_scenes=%d depth_clears=%u dropped=%u frames=%u\n",
                aurora_vita_sky_late, o[0], o[1], o[2], o[3], o[4], o[5], o[6], aurora_vita_solid_first, o[7], o[8],
                aurora_vita_skip_empty_scenes, o[9], o[10], unsigned(frames));
        }
        // 03.87: plant batches drawn from the GPU's own copy, per frame, and batches registered so far.
        log(fd, "vita-static-plants enabled=%d draws=%u registered=%u\n", tww_vita_static_plants,
            tww_vita_static_plant_stats[0] / unsigned(frames), tww_vita_static_plant_stats[1]);
        tww_vita_static_plant_stats[0] = 0;
        // 03.84: FAST REGISTERS, and the matrix arrays kept back and sent per frame.
        log(fd, "vita-fast-registers enabled=%d skip_matrix_arrays=%d kept_back=%u sent=%u\n", aurora_vita_fast_registers,
            aurora_vita_skip_matrix_arrays, aurora_vita_matrix_array_counts[0] / unsigned(frames),
            aurora_vita_matrix_array_counts[1] / unsigned(frames));
        aurora_vita_matrix_array_counts[0] = aurora_vita_matrix_array_counts[1] = 0;
        // 03.81 FAST PIPELINE LOOKUP: resolves per frame that kept the pipeline, that were found and
        // that took the long path; answers checked and wrong since the start; us per resolve that
        // was not kept (with CPU PROFILE).
        unsigned fp[7];
        aurora_vita_fast_pipeline_stats(fp);
        log(fd, "vita-fast-pipeline enabled=%d kept=%lu found=%lu long=%lu checked=%u wrong=%u timed=%lu us_x10=%u\n",
            aurora_vita_fast_pipeline, static_cast<unsigned long>(fp[0] / frames), static_cast<unsigned long>(fp[1] / frames),
            static_cast<unsigned long>(fp[2] / frames), fp[3], fp[4], static_cast<unsigned long>(fp[5] / frames),
            fp[5] ? static_cast<unsigned>(static_cast<unsigned long long>(fp[6]) * 10 / fp[5]) : 0u);
        tww_vita_palette_stats[0] = tww_vita_palette_stats[1] = tww_vita_palette_stats[2] = 0;
    }
    {
        // 03.74 COLLISION CPU: dBgS_Acch::CrrPos (0.1 ms per frame) and calls per frame; and
        // NATIVE MATRICES tokens written / processed per frame.
        log(fd, "vita-collision-cpu-0.1ms crrpos=%lu calls=%lu\n", per(tww_vita_crrpos_prof[0]),
            static_cast<unsigned long>(tww_vita_crrpos_prof[1] / frames));
        tww_vita_crrpos_prof[0] = tww_vita_crrpos_prof[1] = 0;
    }
    {
        // The 12 costliest top-level packet kinds (vtable addresses; the ELF names them).
        bool used[64]{};
        n = std::snprintf(line, sizeof line, "vita-cpu-packets-0.01ms");
        for (int k = 0; k < 12; ++k) {
            int best = -1;
            for (int i = 0; i < 64; ++i)
                if (!used[i] && g_vt[i].vt && (best < 0 || g_vt[i].us > g_vt[best].us))
                    best = i;
            if (best < 0)
                break;
            used[best] = true;
            n += std::snprintf(line + n, sizeof line - n, " %08lx=%lu/%u",
                               static_cast<unsigned long>(reinterpret_cast<uintptr_t>(g_vt[best].vt)),
                               static_cast<unsigned long>(g_vt[best].us / frames / 10), (g_vt[best].count + frames / 2) / frames);
        }
        log(fd, "%s\n", line);
        std::memset(g_vt, 0, sizeof g_vt);
    }
    std::memset(g_profProc, 0, sizeof g_profProc);
    std::memset(g_profCount, 0, sizeof g_profCount);
    std::memset(g_profSection, 0, sizeof g_profSection);
    for (int i = 0; i < g_bucketCount; ++i)
        g_buckets[i].us = 0;
}
void pc_gpu_group_packet(const void *) {}
// Per-phase times for the periodic report in vita_gxm_frames.cpp.
static uint64_t perf_start_us[PC_PERF_PHASES];
static uint64_t perf_total_us[PC_PERF_PHASES];

void tww_vita_perf_totals(unsigned long long *out, unsigned int count)
{
    for (unsigned int i = 0; i < count && i < PC_PERF_PHASES; ++i)
        out[i] = perf_total_us[i];
}

// 03.85, with CPU PROFILE: the game thread's own CPU time in each phase; the phase's time minus
// this is time it was asleep (vita-phase-run).
static unsigned long long perf_run_start[PC_PERF_PHASES], perf_run_us[PC_PERF_PHASES];
static unsigned long long own_run_clock()
{
    SceKernelThreadInfo info{};
    info.size = sizeof info;
    return sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) == 0 ? info.runClocks : 0;
}
void tww_vita_perf_run_take(unsigned long long *out)
{
    for (int i = 0; i < PC_PERF_PHASES; ++i) {
        out[i] = perf_run_us[i];
        perf_run_us[i] = 0;
    }
}

void pc_perf_begin(int phase)
{
    if (tww_vita_cpu_profile && phase >= 0 && phase < PC_PERF_PHASES)
        perf_run_start[phase] = own_run_clock();
    if (phase >= 0 && phase < PC_PERF_PHASES)
        perf_start_us[phase] = sceKernelGetProcessTimeWide();
    if (phase == PC_PERF_PAINTER)
        aurora_vita_set_worker_prof(tww_vita_cpu_profile);
    if (phase == PC_PERF_PAINTER && tww_vita_cpu_profile) {
        g_bucketName = "pre";
        g_bucketStart = perf_start_us[phase];
    }
    static bool game_logged;
    static bool painter_logged;
    if (phase == PC_PERF_GAME && !game_logged) {
        game_logged = true;
        pc_milestone("vita-first-game-update-begin");
    } else if (phase == PC_PERF_PAINTER && !painter_logged) {
        painter_logged = true;
        pc_milestone("vita-first-painter-begin");
    }
}

void pc_perf_end(int phase)
{
    if (phase >= 0 && phase < PC_PERF_PHASES && perf_run_start[phase]) {
        perf_run_us[phase] += own_run_clock() - perf_run_start[phase];
        perf_run_start[phase] = 0;
    }
    if (phase >= 0 && phase < PC_PERF_PHASES && perf_start_us[phase] != 0)
        perf_total_us[phase] += sceKernelGetProcessTimeWide() - perf_start_us[phase];
    if (phase == PC_PERF_PAINTER && g_bucketName) {
        bucket_close(sceKernelGetProcessTimeWide());
        g_bucketName = nullptr;
    }
    static bool game_logged;
    static bool painter_logged;
    if (phase == PC_PERF_GAME && !game_logged) {
        game_logged = true;
        pc_milestone("vita-first-game-update-complete");
    } else if (phase == PC_PERF_PAINTER && !painter_logged) {
        painter_logged = true;
        pc_milestone("vita-first-painter-complete");
    }
}
void pc_play_draw()
{
    static bool logged;
    if (!logged) {
        logged = true;
        pc_milestone("vita-first-play-draw");
    }
}
}

// 02.46: pc_kyr_draw_mist is SwitchWaker's own (native/src/pc/game_hooks/pc_gpu_hooks.cpp):
// the mist ("moya", up to 100 camera-facing sprites, blended, no depth test) drawn into a
// target a quarter of the EFB's width and height and composited. In Dragon Roost Cavern
// the mist alone cost ~75 ms of GPU per frame at full resolution.
extern "C" int tww_vita_mist_lowres;
int tww_vita_mist_lowres = 4; // vita_menu.cpp LOW-RES MIST (4 or 0)
extern "C" unsigned aurora_vita_efb_width();
extern "C" unsigned aurora_vita_efb_height();
extern "C" int pc_mist_lowres(void) { return tww_vita_mist_lowres; }
extern "C" void* pc_mist_lowres_target(unsigned int* w, unsigned int* h)
{
    const int div = tww_vita_mist_lowres;
    if (div < 2)
        return nullptr;
    // The 640x480 logical viewport in EFB pixels: the EFB is 640x528 logical units.
    const unsigned efbW = aurora_vita_efb_width(), efbH = aurora_vita_efb_height() * 480u / 528u;
    const unsigned tw = (efbW + div - 1) / div, th = (efbH + div - 1) / div;
    if (tw < 16 || th < 16 || tw > 512 || th > 512)
        return nullptr;
    // GXCopyTex names the copy texture by its destination address: RGBA8 4x4 tiles.
    alignas(64) static unsigned char buffer[512 * 512 * 4];
    static unsigned lastW, lastH;
    if (tw != lastW || th != lastH) {
        lastW = tw;
        lastH = th;
        std::fprintf(stderr, "vita-mist-lowres target=%ux%u efb=%ux%u\n", tw, th, efbW, efbH);
    }
    *w = tw;
    *h = th;
    return buffer;
}

// 02.74 LOW-RES FIRE (JPAEmitterManager.cpp): additive distortion particles drawn at half the
// EFB's width and height. Its own buffer: the mist may run in the same frame.
extern "C" int tww_vita_fire_lowres;
int tww_vita_fire_lowres = 0; // vita_menu.cpp LOW-RES FIRE (2 or 0; off by default since 02.75)
extern "C" void* pc_fire_lowres_target(unsigned int* w, unsigned int* h)
{
    const int div = tww_vita_fire_lowres;
    if (div < 2)
        return nullptr;
    const unsigned efbW = aurora_vita_efb_width(), efbH = aurora_vita_efb_height() * 480u / 528u;
    const unsigned tw = ((efbW + div - 1) / div + 3u) & ~3u, th = ((efbH + div - 1) / div + 3u) & ~3u;
    if (tw < 16 || th < 16 || tw > 512 || th > 512)
        return nullptr;
    alignas(64) static unsigned char buffer[512 * 512 * 4];
    *w = tw;
    *h = th;
    return buffer;
}

// 03.04 LOW-RES CLOUDS (d_kankyo_rain.cpp drawVrkumo): the sky's cloud sprites drawn at half
// the EFB's width and height and blended back over the sky. Its own buffer.
extern "C" int tww_vita_cloud_lowres;
extern "C" void* tww_vita_cloud_lowres_target(unsigned int* w, unsigned int* h)
{
    if (!tww_vita_cloud_lowres)
        return nullptr;
    const unsigned efbW = aurora_vita_efb_width(), efbH = aurora_vita_efb_height() * 480u / 528u;
    const unsigned tw = ((efbW + 1) / 2 + 3u) & ~3u, th = ((efbH + 1) / 2 + 3u) & ~3u;
    if (tw < 16 || th < 16 || tw > 512 || th > 512)
        return nullptr;
    alignas(64) static unsigned char buffer[512 * 512 * 4];
    *w = tw;
    *h = th;
    return buffer;
}

// 02.86 LOW-RES SKY (m_Do_graphic.cpp, switchwaker-vita-lowres-sky.patch): the sky lists drawn
// at half the EFB's width and height. Its own buffer.
extern "C" int tww_vita_sky_lowres;
int tww_vita_sky_lowres = 0; // vita_menu.cpp LOW-RES SKY (2 or 0); off by default since 02.89
extern "C" void* tww_vita_sky_lowres_target(unsigned int* w, unsigned int* h)
{
    const int div = tww_vita_sky_lowres;
    if (div < 2)
        return nullptr;
    const unsigned efbW = aurora_vita_efb_width(), efbH = aurora_vita_efb_height() * 480u / 528u;
    const unsigned tw = ((efbW + div - 1) / div + 3u) & ~3u, th = ((efbH + div - 1) / div + 3u) & ~3u;
    if (tw < 16 || th < 16 || tw > 512 || th > 512)
        return nullptr;
    alignas(64) static unsigned char buffer[512 * 512 * 4];
    static unsigned lastW, lastH;
    if (tw != lastW || th != lastH) {
        lastW = tw;
        lastH = th;
        std::fprintf(stderr, "vita-sky-lowres target=%ux%u efb=%ux%u\n", tw, th, efbW, efbH);
    }
    *w = tw;
    *h = th;
    return buffer;
}

// GXM keeps EFB copies on the GPU. The photo identification pass sees an empty shutter region.
void pc_efb_peek_request(u16, u16, u16, u16, void (*done)()) { if (done) done(); }
u32 pc_efb_peek_argb(u16, u16) { return 0xffffffff; }
// 02.64: the picto box waited here for a readback that GXM never did, so the game froze after
// every photo. The photo's buffer is filled with mid grey (in range for encode_s3tc, which
// asserts 16..235 on I8) and the capture goes on: the photo is grey, but the game continues.
bool pc_gph_capture_ready(void *dest, u32 width, u32 height, int format)
{
    if (dest == nullptr)
        return true;
    const u32 w = (width + 7u) & ~7u, h = (height + 3u) & ~3u;
    if (format == 1 /* GX_TF_I8 */) {
        std::memset(dest, 128, (size_t)w * h);
    } else if (format == 4 /* GX_TF_RGB565 */) {
        const unsigned short grey = (unsigned short)((128 & 0xF8) << 8 | (128 & 0xFC) << 3 | 128 >> 3);
        unsigned short *texels = static_cast<unsigned short *>(dest);
        for (size_t i = 0, n = (size_t)((width + 3u) & ~3u) * h; i < n; ++i)
            texels[i] = grey;
    }
    static unsigned s_photos;
    std::fprintf(stderr, "vita-picto-capture n=%u %ux%u format=%d (grey: no GXM readback yet)\n", ++s_photos, width, height, format);
    return true;
}
void pc_snap_judged(int, const dSnap_RegistObjElm *, int) {}
void pc_mail_sort_merged(J3DMatPacket *, J3DMatPacket *) {}
bool pc_mail_sort_start() { return false; }
bool pc_mail_sort_throw() { return false; }

void pc_fps60_camera_drawn(view_class *) {}
void pc_fps60_camera_reset() {}
const float *pc_fps60_line_positions(const void *, int, const float *current, const float *, unsigned int)
{
    return current;
}
void pc_fps60_model_init(J3DModel *) {}
void pc_fps60_model_viewcalc(J3DModel *) {}
void pc_fps60_models_draw_begin() {}
void pc_fps60_models_draw_end() {}
int pc_fps60_models_skin_delta(J3DModel *, float (*)[4]) { return 0; }
void pc_fps60_packet_mtx(const void *, const float current[3][4], float out[3][4])
{
    MTXCopy(current, out);
}
const float *pc_fps60_paint_floats(const void *, const float *current, unsigned int) { return current; }
void pc_fps60_paint_prepare(view_class *) {}
void pc_fps60_painting(int) {}
int pc_fps60_particles_emitter_begin(JPABaseEmitter *) { return 0; }
void pc_fps60_particles_emitter_end(JPABaseEmitter *) {}
void pc_fps60_particles_emitter_turn(JPABaseEmitter *, float *) {}
void pc_fps60_particles_register(JPAEmitterManager *, JPABaseParticle *, unsigned int, JPABaseEmitter *, unsigned int) {}
float pc_fps60_particles_strip_shift(JPABaseEmitter *) { return 0; }
float pc_fps60_sea_t() { return 0; }
void pc_fps60_sky_begin() {}
void pc_fps60_sky_end() {}
void pc_fps60_view_begin(view_class *) {}
void pc_fps60_view_end() {}
unsigned char pc_fps60_blur_rate(unsigned char rate, const float current[3][4], float out[3][4])
{
    MTXCopy(current, out);
    return rate;
}

// Button icons in message text (the 01.44 test showed gaps where they belong):
// the textures each icon picture ends up with, once per icon number.
#include "global.h"
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/JUtility/JUTTexture.h"

extern "C" void tww_vita_icon_log(int icon, const char *name, J2DPicture *pic)
{
    static uint64_t logged[2];
    if (icon < 0 || icon >= 128 || (logged[icon / 64] & (1ull << (icon % 64))))
        return;
    logged[icon / 64] |= 1ull << (icon % 64);
    pc::writef(2, "vita-icon %d name=%s shown=%d white=%08x\n", icon, name ? name : "(null)",
               pic && pic->isVisible() ? 1 : 0, pic ? static_cast<unsigned>(u32(pic->getWhite())) : 0u);
    for (u8 i = 0; pic && i < 4; ++i) {
        const JUTTexture *texture = pic->getTexture(i);
        if (!texture)
            break;
        const ResTIMG *info = texture->getTexInfo();
        if (!info) {
            pc::writef(2, "vita-icon %d tex%u no info\n", icon, i);
            continue;
        }
        pc::writef(2, "vita-icon %d tex%u fmt=%u %ux%u alpha=%u ci=%u tlut=%u colors=%u mips=%u\n", icon, i,
                   info->format, unsigned(u16(info->width)), unsigned(u16(info->height)), info->alphaEnabled,
                   info->indexTexture, info->colorFormat, unsigned(u16(info->numColors)), info->mipmapCount);
    }
}

// What a message icon picture holds when it is drawn, once per icon number;
// it also arms the renderer's trace of the draws that follow.
extern "C" void aurora_vita_arm_icon_trace();
extern "C" void tww_vita_icon_draw_log(int icon, J2DPicture *pic, int x, int y, int size)
{
    static uint64_t logged[2];
    if (!pic || icon < 0 || icon >= 128 || (logged[icon / 64] & (1ull << (icon % 64))))
        return;
    logged[icon / 64] |= 1ull << (icon % 64);
    pc::writef(2, "vita-icon-draw %d textures=%u konst=%08x konstA=%08x alpha=%u visible=%d at %d,%d size %d white=%08x black=%08x\n",
               icon, unsigned(pic->vitaNumTexture()), unsigned(pic->vitaBlendKonst()), unsigned(pic->vitaBlendKonstAlpha()),
               unsigned(pic->vitaAlpha()), pic->isVisible() ? 1 : 0, x, y, size, unsigned(u32(pic->getWhite())),
               unsigned(u32(pic->getBlack())));
    aurora_vita_arm_icon_trace();
}
