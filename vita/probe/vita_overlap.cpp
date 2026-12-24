// 03.93 DRAW OVERLAP: the painter (which draws the last draw pass's lists) on a thread of its own on
// the helper cores while the game thread runs the actors of the next frame. The game side is in
// vita_overlap.h and fpcM_Management; Aurora's side (which thread is the GX producer) in fifo.cpp.
//
// The game thread, in this order: hands the producer role over, launches the painter, waits until it
// has left the sky (the shadow images, the sea and the weather are drawn by then: they read what the
// environment and the actors are about to change), runs the actors, waits for the painter to finish
// before the camera, the HUD and the menus, and before anything that takes memory away.

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "vita_overlap.h"
#include "JSystem/J3DGraphAnimator/J3DModel.h"
#include "JSystem/J3DGraphAnimator/J3DModelData.h"
#include "JSystem/J3DGraphAnimator/J3DSkinDeform.h"
#include "pc/game_hooks.h"

namespace pc {
void writef(int, const char* format, ...);
}
extern "C" void tww_vita_thread_register(const char* name);
extern "C" unsigned tww_vita_helper_cpu_mask();
extern "C" void tww_vita_model_helper_relax(unsigned spins);
extern "C" void tww_vita_model_helper_pin(bool pinned);
extern "C" unsigned tww_vita_model_helper_withdrawn();
extern "C" bool aurora_vita_producer_release();
extern "C" void aurora_vita_producer_role(uintptr_t low, uintptr_t high, void (*join)());
extern "C" int aurora_vita_gx_thread();
extern "C" void tww_vita_pose_release();
extern "C" int tww_vita_core3;                  // vita_cores.cpp
extern "C" int tww_vita_model_recorder;         // vita_model_recorder.cpp
extern "C" unsigned tww_vita_model_recorder_stats[16], tww_vita_model_recorder_wrong[4];

extern "C" int tww_vita_draw_overlap = 2; // vita_menu.cpp DRAW OVERLAP: 0 OFF, 1 SERIAL, 2 ON
extern "C" int tww_vita_overlap_active = 0;

namespace {
int g_state; // 0 not started, 1 running, 2 could not start
SceUID g_wake = -1, g_gameThread = -1;
void (*g_job)();
unsigned g_low, g_size;                  // the painter's stack
unsigned g_asked, g_done, g_stage;       // jobs; g_stage: this job has left the sky
bool g_stagePassed;                      // game thread: seen for this job
J3DSys* g_j3dOriginal;
TwwVitaMtxStack* g_mtxOriginal;
SceKernelLwMutexWork g_particles;

// Totals of the report window; the game thread's, but for g_painterUs and g_particleWaitUs.
unsigned g_poses, g_poseMatrices, g_poseUs, g_poseFull;
unsigned g_frames, g_serial, g_alone[8], g_painterUs, g_stageUs, g_joins[TWW_JOIN_COUNT], g_joinUs[TWW_JOIN_COUNT],
    g_particleWaitUs, g_failed;
int g_particleDepth; // taken by the game thread
int g_process = -1; // the process whose execute is running
struct ProcessWait { int name; unsigned us, count, cause; } g_waits[24];

extern "C" void tww_vita_audio_keep_away(int away); // 04.01 vita_cores.cpp
unsigned now_us() { return sceKernelGetProcessTimeLow(); }

// 03.95: where the painter's time goes.
struct Phase { const char* name; unsigned wall, run; } g_phases[40];
int g_phaseCount;
unsigned g_clocked, g_jobs, g_phaseStart, g_phaseRun;
const char* g_phaseName; // null: this frame is not clocked
unsigned run_clock()
{
    SceKernelThreadInfo info{};
    info.size = sizeof info;
    return sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) >= 0 ? unsigned(info.runClocks) : 0;
}
void next_phase(const char* name)
{
    const unsigned wall = now_us(), run = run_clock();
    if (g_phaseName) {
        int i = 0;
        while (i < g_phaseCount && std::strcmp(g_phases[i].name, g_phaseName) != 0)
            ++i;
        if (i == g_phaseCount && g_phaseCount < 40)
            g_phases[g_phaseCount++] = Phase{g_phaseName, 0, 0};
        if (i < g_phaseCount) {
            g_phases[i].wall += wall - g_phaseStart;
            g_phases[i].run += run - g_phaseRun;
        }
    }
    g_phaseName = name;
    g_phaseStart = wall;
    g_phaseRun = run;
}

int painter_main(SceSize, void*)
{
    tww_vita_thread_register("painter");
    SceKernelThreadInfo info{};
    info.size = sizeof info;
    const char probe = 0;
    if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) >= 0) {
        g_low = unsigned(reinterpret_cast<uintptr_t>(info.stack));
        g_size = unsigned(info.stackSize);
    }
    if (unsigned(reinterpret_cast<uintptr_t>(&probe)) - g_low >= g_size)
        g_size = 0;
    __atomic_store_n(&g_state, g_size ? 1 : 2, __ATOMIC_RELEASE);
    if (!g_size)
        return 0;
    unsigned done = 0;
    for (;;) {
        sceKernelWaitSema(g_wake, 1, nullptr);
        const unsigned start = now_us();
        if ((++g_jobs & 3) == 0)
            next_phase("pre");
        g_job();
        if (g_phaseName) {
            next_phase(nullptr);
            ++g_clocked;
        }
        aurora_vita_producer_release(); // this thread took the renderer, this thread gives it back
        g_painterUs += now_us() - start;
        __atomic_store_n(&g_done, ++done, __ATOMIC_RELEASE);
    }
    return 0;
}

bool start_painter()
{
    if (g_state == 0) {
        g_gameThread = sceKernelGetThreadId();
        g_wake = sceKernelCreateSema("tww_painter_wake", 0, 0, 0x7fffffff, nullptr);
        const bool lock = sceKernelCreateLwMutex(&g_particles, "tww_particles", SCE_KERNEL_MUTEX_ATTR_RECURSIVE, 0, nullptr) >= 0;
        SceUID thread = -1;
        for (const SceSize stack : {1024u * 1024u, 512u * 1024u})
            if (thread < 0)
                // 03.94: on core 3 alone. 03.96: ahead of the audio and render threads, which run at 159
                // (the pthread library's 319 - 160): with 159 too (game thread - 1) it was their equal.
                thread = sceKernelCreateThread("tww_painter", painter_main, sceKernelGetThreadCurrentPriority() - 3, stack, 0,
                                               tww_vita_core3 ? int(SCE_KERNEL_CPU_MASK_USER_0 << 3)
                                                              : int(tww_vita_helper_cpu_mask()), nullptr);
        if (g_wake < 0 || !lock || thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0)
            g_state = 2;
        else
            while (__atomic_load_n(&g_state, __ATOMIC_ACQUIRE) == 0)
                sceKernelDelayThread(100);
    }
    return g_state == 1;
}

bool finished() { return __atomic_load_n(&g_done, __ATOMIC_ACQUIRE) == g_asked; }

// Waits for the painter (stage: only until it has left the sky). A wait of 3 s is a deadlock: say
// so in the log, with what the game thread was doing.
void wait_painter(bool stage, int cause)
{
    unsigned start = now_us();
    for (unsigned spins = 0; !finished() && !(stage && __atomic_load_n(&g_stage, __ATOMIC_ACQUIRE)); ++spins) {
        tww_vita_model_helper_relax(spins);
        if ((spins & 4095) == 4095 && now_us() - start > 3000000) {
            pc::writef(2, "vita-overlap-stall cause=%d process=%x sky_left=%u\n", stage ? -1 : cause, g_process, g_stage);
            start = now_us();
        }
    }
}

void take_back()
{
    tww_vita_audio_keep_away(0);
    aurora_vita_producer_role(0, 0, nullptr);
    tww_vita_painter.low = tww_vita_painter.size = 0;
    tww_vita_painter.j3d[0] = g_j3dOriginal;
    tww_vita_painter.mtx[0] = g_mtxOriginal;
}

void note_process(unsigned us, unsigned cause)
{
    for (auto& w : g_waits) {
        if (w.count == 0) {
            w.name = g_process;
            w.cause = cause;
        }
        if (w.name == g_process && w.cause == cause) {
            w.us += us;
            ++w.count;
            return;
        }
    }
}

void join_for_gx() { tww_vita_overlap_join(TWW_JOIN_GX); }
} // namespace

// 03.94: the poses the painter draws. Every model that has its view calculated in the draw pass is
// listed (J3DModel::viewCalc's hook) and at the end of the pass its joint and envelope matrices are
// copied; the painter's shapes read the copies until it has finished. In 03.93 they read the live
// ones while the actors calculated the next pose: envelope matrices are sums built in place, so half
// of one stretched the model across the screen.
namespace {
constexpr unsigned kMaxPoses = 1024, kPoseMatrices = 8192; // 384 KB
J3DModel* g_poseModels[kMaxPoses];
alignas(16) Mtx g_poseMatrix[kPoseMatrices];
unsigned char g_poseScale[kPoseMatrices];
const unsigned char* g_poseLiveScale[kMaxPoses];
unsigned g_poseCount;
bool g_poseCollect, g_poseOverflow, g_poseReady;
}

void pc_fps60_models_draw_begin(void)
{
    g_poseCount = 0;
    g_poseOverflow = g_poseReady = false;
    g_poseCollect = tww_vita_draw_overlap != 0;
}

void pc_fps60_model_viewcalc(J3DModel* model)
{
    if (!g_poseCollect || tww_vita_on_painter())
        return;
    if (g_poseCount && g_poseModels[g_poseCount - 1] == model)
        return;
    if (g_poseCount < kMaxPoses)
        g_poseModels[g_poseCount++] = model;
    else
        g_poseOverflow = true;
}

void pc_fps60_models_draw_end(void)
{
    if (!g_poseCollect)
        return;
    g_poseCollect = false;
    const unsigned start = now_us();
    unsigned used = 0;
    for (unsigned i = 0; i < g_poseCount && !g_poseOverflow; ++i) {
        J3DModel* model = g_poseModels[i];
        J3DModelData* data = model->getModelData();
        const unsigned joints = data->getJointNum(), envelopes = data->getWEvlpMtxNum();
        if (model->vitaHasSkinDeform())
            model->getVertexBuffer()->vitaPaint(true); // 04.17
        if (joints == 0 || model->getPaintAnmMtx(0) != model->getAnmMtx(0))
            continue; // already copied
        if (used + joints + envelopes > kPoseMatrices) {
            g_poseOverflow = true;
            break;
        }
        Mtx* node = g_poseMatrix + used;
        Mtx* weight = node + joints;
        std::memcpy(node, model->getAnmMtx(0), joints * sizeof(Mtx));
        if (envelopes)
            std::memcpy(weight, model->getWeightAnmMtx(0), envelopes * sizeof(Mtx));
        model->setPaintMtx(node, envelopes ? weight : nullptr);
        // 03.95: and the joints' scale flags, which choose how normals are transformed.
        const unsigned shapes = data->getShapeNum();
        if (shapes) {
            g_poseLiveScale[i] = model->getShapePacket(0)->mpScaleFlagArray;
            std::memcpy(g_poseScale + used, g_poseLiveScale[i], joints);
            for (unsigned k = 0; k < shapes; ++k)
                model->getShapePacket(k)->setScaleFlagArray(g_poseScale + used);
        }
        used += joints + envelopes;
    }
    g_poseReady = !g_poseOverflow;
    g_poseFull += g_poseOverflow;
    g_poses += g_poseCount;
    g_poseMatrices += used;
    g_poseUs += now_us() - start;
}

// The last draw pass's poses are all copied: the actors may calculate new ones beside the painter.
extern "C" int tww_vita_pose_ready() { return g_poseReady; }

// The painter has finished: back to the live matrices, before any of these models can go away.
extern "C" void tww_vita_pose_release()
{
    for (unsigned i = 0; i < g_poseCount; ++i) {
        J3DModel* model = g_poseModels[i];
        model->setPaintMtx(reinterpret_cast<Mtx*>(model->getAnmMtx(0)), reinterpret_cast<Mtx*>(model->getWeightAnmMtx(0)));
        if (model->vitaHasSkinDeform())
            model->getVertexBuffer()->vitaPaint(false);
        if (g_poseLiveScale[i]) {
            for (unsigned k = 0; k < model->getModelData()->getShapeNum(); ++k)
                model->getShapePacket(k)->setScaleFlagArray(const_cast<unsigned char*>(g_poseLiveScale[i]));
            g_poseLiveScale[i] = nullptr;
        }
    }
    g_poseCount = 0;
    g_poseReady = false;
}

// The painter passes its PC_GPU_GROUP markers (vita_runtime_hooks.cpp).
extern "C" void tww_vita_overlap_stage(const char* name)
{
    if (tww_vita_painter.size == 0)
        return;
    if (g_phaseName)
        next_phase(name);
    if (std::strcmp(name, "opa_bg") == 0)
        __atomic_store_n(&g_stage, 1u, __ATOMIC_RELEASE);
}

// 04.20 SKY WITHOUT WAITING (m_Do_graphic.cpp): the painter has its own copy of what the sky reads.
extern "C" void tww_vita_overlap_release()
{
    __atomic_store_n(&g_stage, 1u, __ATOMIC_RELEASE);
}

// False: nothing was launched, draw as before.
extern "C" bool tww_vita_overlap_launch(void (*job)(), J3DSys* j3d, TwwVitaMtxStack* mtx, int serial)
{
    if (aurora_vita_gx_thread() == 0 || !start_painter() || !aurora_vita_producer_release()) {
        ++g_failed;
        return false;
    }
    tww_vita_model_helper_pin(tww_vita_core3 != 0);
    g_j3dOriginal = tww_vita_painter.j3d[1];
    g_mtxOriginal = tww_vita_painter.mtx[1];
    g_job = job;
    g_stagePassed = false;
    g_process = -1;
    __atomic_store_n(&g_stage, 0u, __ATOMIC_RELAXED);
    tww_vita_painter.low = g_low;
    tww_vita_painter.size = g_size;
    if (!serial) {
        tww_vita_painter.j3d[0] = j3d;
        tww_vita_painter.mtx[0] = mtx;
    }
    aurora_vita_producer_role(g_low, g_low + g_size, join_for_gx);
    ++g_asked;
    if (!serial)
        tww_vita_overlap_active = 1;
    tww_vita_audio_keep_away(1); // 04.01
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    sceKernelSignalSema(g_wake, 1);
    if (serial) {
        wait_painter(false, -2);
        take_back();
        tww_vita_pose_release();
        ++g_serial;
    } else {
        ++g_frames;
    }
    return true;
}

extern "C" void tww_vita_overlap_alone(int why)
{
    tww_vita_audio_keep_away(0);
    tww_vita_model_helper_pin(false);
    ++g_alone[why & 7];
}

// 04.08 DEFER SKINNED VERTICES (J3DModel::calc). Only the plain J3DSkinDeform: dBgWDeform's vertices
// are also collision, read right after. 0: the model waits for the painter, as before.
extern "C" {
int tww_vita_defer_skinned = 1; // vita_menu.cpp
}
namespace {
J3DModel* g_deferred[16];
int g_deferredCount;
unsigned g_deferredModels, g_deferredUs;
void deform_deferred()
{
    if (g_deferredCount == 0)
        return;
    const unsigned start = now_us();
    for (int i = 0; i < g_deferredCount; ++i)
        g_deferred[i]->vitaDeform();
    g_deferredModels += g_deferredCount;
    g_deferredCount = 0;
    g_deferredUs += now_us() - start;
}
}
extern "C" int tww_vita_defer_skin(J3DModel* model, J3DSkinDeform* deform)
{
    static J3DSkinDeform plain;
    if (!tww_vita_defer_skinned || sceKernelGetThreadId() != g_gameThread ||
        *reinterpret_cast<void**>(deform) != *reinterpret_cast<void**>(&plain))
        return 0;
    for (int i = 0; i < g_deferredCount; ++i)
        if (g_deferred[i] == model)
            return 1;
    if (g_deferredCount == 16)
        return 0;
    g_deferred[g_deferredCount++] = model;
    return 1;
}

extern "C" void tww_vita_overlap_join(int cause)
{
    if (!tww_vita_overlap_active || sceKernelGetThreadId() != g_gameThread)
        return;
    const unsigned start = now_us();
    // Never wait for the painter with the particle lock taken: it may be waiting for that lock.
    const int locked = g_particleDepth;
    for (int k = 0; k < locked; ++k)
        sceKernelUnlockLwMutex(&g_particles, 1);
    wait_painter(false, cause);
    for (int k = 0; k < locked; ++k)
        sceKernelLockLwMutex(&g_particles, 1, nullptr);
    take_back();
    tww_vita_pose_release();
    tww_vita_overlap_active = 0;
    deform_deferred();
    const unsigned us = now_us() - start;
    ++g_joins[cause];
    g_joinUs[cause] += us;
    if (cause != TWW_JOIN_DRAW_PASS)
        note_process(us, unsigned(cause));
}

// Before each process's execute while the painter runs.
extern "C" void tww_vita_overlap_gate(int name, int list)
{
    if (!g_stagePassed) {
        const unsigned start = now_us();
        wait_painter(true, 0);
        g_stagePassed = true;
        g_stageUs += now_us() - start;
    }
    g_process = name;
    if (list >= 0xB) // camera (0xB), HUD, messages, menus (0xC on): the painter reads them to the end
        tww_vita_overlap_join(TWW_JOIN_LATE);
}

extern "C" void tww_vita_particle_lock()
{
    const bool game = !tww_vita_on_painter();
    if (sceKernelTryLockLwMutex(&g_particles, 1) < 0) {
        const unsigned start = now_us();
        sceKernelLockLwMutex(&g_particles, 1, nullptr);
        if (game)
            g_particleWaitUs += now_us() - start;
    }
    if (game)
        ++g_particleDepth;
}
extern "C" void tww_vita_particle_unlock()
{
    // The game thread may have joined with the lock taken; the painter unlocks before it ends.
    if (!tww_vita_on_painter())
        --g_particleDepth;
    sceKernelUnlockLwMutex(&g_particles, 1);
}

// Every 10 s. frames: overlapped / SERIAL / drawn on the game thread, and why (no scene, processes
// coming or going, event, menu, scene change, photo, poses not copied; failed: no thread or no GX worker). Then per
// overlapped frame, in us: the painter, the wait for it to leave the sky, the joins by cause
// (count/us) and for particle emitters; and the processes that joined early (name:cause=count/us).
extern "C" void tww_vita_overlap_report(int fd, void (*log)(int, const char*, ...))
{
    const unsigned n = g_frames + g_serial ? g_frames + g_serial : 1;
    log(fd, "vita-overlap mode=%d state=%d frames=%u serial=%u alone=%u/%u/%u/%u/%u/%u/%u failed=%u painter_us=%u sky_wait_us=%u particle_wait_us=%u\n",
        tww_vita_draw_overlap, g_state, g_frames, g_serial, g_alone[1], g_alone[2], g_alone[3], g_alone[4], g_alone[5],
        g_alone[6], g_alone[7], g_failed, g_painterUs / n, g_stageUs / n, g_particleWaitUs / n);
    // Models listed, matrices copied and us per frame; draw passes that did not fit. And MODELS ON TWO
    // CORES' own check, which turns it off by itself: packets compared and different.
    log(fd, "vita-overlap-poses models=%u matrices=%u us=%u full=%u recorder=%d checked=%u wrong=%u where=%u/%u/%u/%u withdrawn=%u\n", g_poses / n,
        g_poseMatrices / n, g_poseUs / n, g_poseFull, tww_vita_model_recorder, tww_vita_model_recorder_stats[6],
        tww_vita_model_recorder_stats[7], tww_vita_model_recorder_wrong[0], tww_vita_model_recorder_wrong[1],
        tww_vita_model_recorder_wrong[2], tww_vita_model_recorder_wrong[3], tww_vita_model_helper_withdrawn() / n);
    if (g_clocked) {
        // Per painter phase, one frame in four: us on the clock / us running. The difference is time
        // asleep, waiting, or without its core.
        char line[700];
        int len = std::snprintf(line, sizeof line, "vita-overlap-painter-us(wall/run)");
        for (int i = 0; i < g_phaseCount && len < 660; ++i)
            len += std::snprintf(line + len, sizeof line - len, " %s=%u/%u", g_phases[i].name, g_phases[i].wall / g_clocked,
                                 g_phases[i].run / g_clocked);
        log(fd, "%s\n", line);
    }
    g_phaseCount = 0;
    g_clocked = 0;
    g_poses = g_poseMatrices = g_poseUs = g_poseFull = 0;
    log(fd, "vita-overlap-deferred enabled=%d models=%.2f us=%u\n", tww_vita_defer_skinned, double(g_deferredModels) / n, g_deferredUs / n);
    g_deferredModels = g_deferredUs = 0;
    if (g_frames) {
        log(fd, "vita-overlap-joins(n/us) draw_pass=%u/%u late=%u/%u free=%u/%u heap=%u/%u shadow=%u/%u model=%u/%u gx=%u/%u\n",
            g_joins[0], g_joinUs[0] / n, g_joins[1], g_joinUs[1] / n, g_joins[2], g_joinUs[2] / n, g_joins[3], g_joinUs[3] / n,
            g_joins[4], g_joinUs[4] / n, g_joins[5], g_joinUs[5] / n, g_joins[6], g_joinUs[6] / n);
        char line[400];
        int len = std::snprintf(line, sizeof line, "vita-overlap-processes");
        for (int k = 0; k < 10; ++k) {
            ProcessWait* best = nullptr;
            for (auto& w : g_waits)
                if (w.count && (!best || w.us > best->us))
                    best = &w;
            if (!best)
                break;
            len += std::snprintf(line + len, sizeof line - len, " %x:%u=%u/%u", best->name, best->cause, best->count, best->us / n);
            best->count = 0;
        }
        log(fd, "%s\n", line);
    }
    std::memset(g_waits, 0, sizeof g_waits);
    std::memset(g_joins, 0, sizeof g_joins);
    std::memset(g_joinUs, 0, sizeof g_joinUs);
    std::memset(g_alone, 0, sizeof g_alone);
    g_frames = g_serial = g_failed = g_painterUs = g_stageUs = g_particleWaitUs = 0;
}
