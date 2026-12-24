// CORE LAYOUT (01.95): which threads run on which of the Vita's cores.
//
// CLASSIC (up to 01.94): the game thread on core 0, the GX worker on core 1, the
// game's own threads (audio, DVD, decompression) and the DSP/AI threads on cores 0
// and 2, so they share core 0 with the game thread.
//
// MH3 (as Monster Hunter Tri's port lays its threads out): the game thread alone on
// core 0, the GX worker alone on core 1, every helper thread on two other cores:
// 2 and 3 when CapUnlocker opens core 3, else 1 and 2. Helpers always get two cores:
// pinned to one (01.60) the DSP boot hung, a thread waiting on another one of the
// same core never let it run.
//
// A start in MH3 writes ux0:data/tww/cores_pending and removes it after 120 frames; if a start finds the file, the last one did not get
// that far, and this start uses CLASSIC (logged as vita-cores fallback).

#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <cstdint>

namespace pc {
void writef(int, const char* format, ...);
}

extern "C" void tww_vita_thread_register(const char* name);

namespace {
constexpr char kPending[] = "ux0:data/tww/cores_pending";
constexpr unsigned kCore0 = SCE_KERNEL_CPU_MASK_USER_0, kCore1 = SCE_KERNEL_CPU_MASK_USER_1,
                   kCore2 = SCE_KERNEL_CPU_MASK_USER_2, kCore3 = SCE_KERNEL_CPU_MASK_USER_0 << 3;
unsigned g_helperMask = kCore0 | kCore2;
bool g_pending;
unsigned g_frames;
} // namespace

extern "C" int tww_vita_core_layout = 1; // menu: 0 CLASSIC, 1 MH3 (next start)
extern "C" int tww_vita_core3 = 0;       // CapUnlocker opened core 3

extern "C" unsigned tww_vita_helper_cpu_mask() { return g_helperMask; }

// 03.97: the threads that make the sound go first. Every thread of the pthread library runs at 159;
// 03.96 put the painter (157) and the model helper (158) before them, and the sound broke up at times.
// The DMA clock (154) hands out finished blocks, JAudio and the DSP (155) make the next ones.
// 04.01 AUDIO OFF PAINTER CORE (vita_menu.cpp): the painter is alone on core 3, but the sound's threads
// go before it and may run on cores 2 and 3, so each time one took core 3 the painter stopped and,
// 14 ms a frame, the game thread waited for it. While the painter draws they use core 2, and core 0,
// where the game thread has that time to spare; then 2 and 3 again.
extern "C" int tww_vita_audio_away = 1;
extern "C" unsigned tww_vita_audio_moves = 0;
namespace {
SceUID g_audioThreads[4];
int g_audioCount;
bool g_audioAway;
}
extern "C" void tww_vita_audio_keep_away(int away)
{
    const bool want = away && tww_vita_audio_away && tww_vita_core3;
    if (g_audioAway == want)
        return;
    g_audioAway = want;
    ++tww_vita_audio_moves;
    const int count = __atomic_load_n(&g_audioCount, __ATOMIC_ACQUIRE);
    for (int i = 0; i < count && i < 4; ++i)
        sceKernelChangeThreadCpuAffinityMask(g_audioThreads[i], int(want ? kCore0 | kCore2 : g_helperMask));
}

extern "C" void tww_vita_audio_priority(int clock)
{
    static int next = 0;
    const int at = __atomic_fetch_add(&next, 1, __ATOMIC_RELAXED);
    if (at < 4) {
        g_audioThreads[at] = sceKernelGetThreadId();
        __atomic_fetch_add(&g_audioCount, 1, __ATOMIC_RELEASE);
    }
    sceKernelChangeThreadPriority(sceKernelGetThreadId(), clock ? 154 : 155);
}

// Called once the settings are read, before any helper thread starts.
extern "C" void tww_vita_cores_setup()
{
    const SceUID self = sceKernelGetThreadId();
    const int before = sceKernelGetThreadCpuAffinityMask(self);
    tww_vita_core3 = sceKernelChangeThreadCpuAffinityMask(self, int(kCore3)) >= 0;
    sceKernelChangeThreadCpuAffinityMask(self, before > 0 ? before : int(kCore0 | kCore1 | kCore2));

    bool fallback = false;
    if (tww_vita_core_layout == 1) {
        const SceUID old = sceIoOpen(kPending, SCE_O_RDONLY, 0);
        if (old >= 0) {
            sceIoClose(old);
            fallback = true;
        }
    }
    if (tww_vita_core_layout == 1 && !fallback) {
        g_helperMask = tww_vita_core3 ? kCore2 | kCore3 : kCore1 | kCore2;
        const SceUID file = sceIoOpen(kPending, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
        if (file >= 0)
            sceIoClose(file);
        g_pending = true;
    } else {
        g_helperMask = kCore0 | kCore2;
        if (fallback)
            sceIoRemove(kPending);  // the next start tries MH3 again
    }
    pc::writef(2, "vita-cores layout=%s core3=%d helper_mask=0x%x%s\n",
               g_helperMask == (kCore0 | kCore2) ? "classic" : "mh3", tww_vita_core3, g_helperMask,
               fallback ? " (fallback: the last MH3 start did not reach the game)" : "");
}

// 04.22: a start that ends for another reason (the disc cannot be opened) does not count as a failed one.
extern "C" void tww_vita_cores_cancel()
{
    if (g_pending)
        sceIoRemove(kPending);
    g_pending = false;
}

// Every presented frame; 120 frames (the DSP boot hang came before the first one)
// make the start count as good. 01.95-01.97 waited 600, and a start closed before
// that (a quick look at the title screen) made the next one fall back to CLASSIC.
extern "C" void tww_vita_cores_frame()
{
    if (!g_pending || ++g_frames < 120)
        return;
    g_pending = false;
    sceIoRemove(kPending);
    pc::writef(2, "vita-cores start-confirmed\n");
}

// 03.83 SLEEPING THREADS. The toolchain's pthread library implements a cancellable wait (every
// pthread_cond_wait, so every std::condition_variable) as a loop: look at a "cancelled" event
// flag, wait on the semaphore for 500 us, again. The 03.82 log: each of the game's 13 idle
// threads took ~2.5 % of a core that way (~24 ms per frame between them), on the helper cores.
// Nothing in the port calls pthread_cancel, so the wait is the plain one (pte_osSemaphorePend, as
// sem_wait_nocancel uses). Linked with --wrap (CMakeLists.txt). A thread already asleep when the
// option goes OFF starts polling after its next wake.
extern "C" int tww_vita_sleeping_threads = 1; // vita_menu.cpp SLEEPING THREADS
extern "C" int pte_osSemaphorePend(int semaphore, unsigned int* timeout_ms);
extern "C" int __real_pte_osSemaphoreCancellablePend(int semaphore, unsigned int* timeout_ms);
extern "C" int __wrap_pte_osSemaphoreCancellablePend(int semaphore, unsigned int* timeout_ms)
{
    return tww_vita_sleeping_threads ? pte_osSemaphorePend(semaphore, timeout_ms)
                                     : __real_pte_osSemaphoreCancellablePend(semaphore, timeout_ms);
}

// 03.85 MODELS ON TWO CORES (vita_model_recorder.cpp): one thread on the helper cores that runs a
// job of the game thread. Jobs come one after another while the frame is drawn, so it looks for the
// next one a little before it sleeps.
namespace {
SceUID g_modelWake = -1, g_modelThread = -1;
bool g_modelPinned;
unsigned g_modelClaimed, g_modelWithdrawn; // the last job somebody took: the helper, or the join
int g_modelState; // 0 not started, 1 running, 2 could not start
void (*g_modelJob)();
unsigned g_modelAsked, g_modelDone, g_modelUs; // jobs asked for / finished
bool g_modelSleeping;

int model_helper_main(SceSize, void*)
{
    tww_vita_thread_register("models");
    unsigned done = 0;
    for (;;) {
        for (int i = 0; i < 6000 && __atomic_load_n(&g_modelAsked, __ATOMIC_ACQUIRE) == done; ++i)
            __asm__ volatile("yield");
        if (__atomic_load_n(&g_modelAsked, __ATOMIC_ACQUIRE) == done) {
            __atomic_store_n(&g_modelSleeping, true, __ATOMIC_SEQ_CST);
            if (__atomic_load_n(&g_modelAsked, __ATOMIC_SEQ_CST) == done)
                sceKernelWaitSema(g_modelWake, 1, nullptr);
            __atomic_store_n(&g_modelSleeping, false, __ATOMIC_SEQ_CST);
            continue;
        }
        const unsigned job = __atomic_load_n(&g_modelAsked, __ATOMIC_ACQUIRE); // one at a time
        unsigned before = job - 1;
        if (__atomic_compare_exchange_n(&g_modelClaimed, &before, job, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
            const unsigned start = sceKernelGetProcessTimeLow();
            g_modelJob();
            g_modelUs += sceKernelGetProcessTimeLow() - start;
            __atomic_store_n(&g_modelDone, job, __ATOMIC_RELEASE);
        }
        done = job;
    }
    return 0;
}
} // namespace

extern "C" bool tww_vita_model_helper_start(void (*job)())
{
    if (g_modelState == 0) {
        g_modelState = 2;
        g_modelWake = sceKernelCreateSema("tww_models_wake", 0, 0, 0x7fffffff, nullptr);
        const SceUID thread = sceKernelCreateThread("tww_models", model_helper_main, sceKernelGetThreadCurrentPriority() - 1,
                                                    0x10000, 0, int(g_helperMask), nullptr);
        g_modelThread = thread;
        if (g_modelWake >= 0 && thread >= 0 && sceKernelStartThread(thread, 0, nullptr) >= 0)
            g_modelState = 1;
    }
    if (g_modelState != 1)
        return false;
    g_modelJob = job;
    __atomic_store_n(&g_modelAsked, g_modelAsked + 1, __ATOMIC_SEQ_CST);
    if (__atomic_exchange_n(&g_modelSleeping, false, __ATOMIC_SEQ_CST))
        sceKernelSignalSema(g_modelWake, 1);
    return true;
}

// A wait on the helper: it has a core to itself most of the time, but may have lost it.
extern "C" void tww_vita_model_helper_relax(unsigned spins)
{
    // 03.95: with the game thread alone on its core and the painter alone on core 3, a wait of up to
    // ~1.5 ms spins (03.94 slept every 4096 turns, and each sleep lasts far more than its 50 us).
    if ((spins & 4095) == 4095 && (spins > 60000 || (g_helperMask & kCore0) || !tww_vita_core3))
        sceKernelDelayThread(50);
    else
        __asm__ volatile("yield");
}

// 03.96: with the painter on core 3 (DRAW OVERLAP) the helper stays on core 2. In 03.95 it was woken
// on core 3, behind the painter, which waited for it there.
extern "C" void tww_vita_model_helper_pin(bool pinned)
{
    if (g_modelState != 1 || g_modelPinned == pinned)
        return;
    g_modelPinned = pinned;
    // Called by the game thread (160). The toolchain's threads (audio, render) run at 159.
    sceKernelChangeThreadPriority(g_modelThread, sceKernelGetThreadCurrentPriority() - 2);
    sceKernelChangeThreadCpuAffinityMask(g_modelThread, int(pinned ? kCore2 : g_helperMask));
}

extern "C" unsigned tww_vita_model_helper_withdrawn()
{
    const unsigned n = g_modelWithdrawn;
    g_modelWithdrawn = 0;
    return n;
}

extern "C" void tww_vita_model_helper_join()
{
    // 03.96: a job the helper has not reached is taken back, not waited for: whoever asked has drawn
    // every packet by now.
    unsigned before = g_modelAsked - 1;
    if (__atomic_load_n(&g_modelDone, __ATOMIC_ACQUIRE) != g_modelAsked &&
        __atomic_compare_exchange_n(&g_modelClaimed, &before, g_modelAsked, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        ++g_modelWithdrawn;
        __atomic_store_n(&g_modelDone, g_modelAsked, __ATOMIC_RELEASE);
        return;
    }
    for (unsigned spins = 0; __atomic_load_n(&g_modelDone, __ATOMIC_ACQUIRE) != g_modelAsked; ++spins)
        tww_vita_model_helper_relax(spins);
}

extern "C" unsigned tww_vita_model_helper_us()
{
    const unsigned us = g_modelUs;
    g_modelUs = 0;
    return us;
}

// 03.86 MODEL LISTS WITHOUT OS LOCK. J3D writes a material's list with interrupts disabled, which in
// this port is one lock for the whole console: the game thread and the audio threads waited for each
// other at every animated material. What has to be exclusive is the GD library's current list, also
// used by the code that loads models: it has its own lock now.
extern "C" int tww_vita_gd_own_lock = 1; // vita_menu.cpp
extern "C" int OSDisableInterrupts(void);
extern "C" int OSRestoreInterrupts(int level);
namespace {
SceKernelLwMutexWork g_gdLock;
const bool g_gdLockMade = sceKernelCreateLwMutex(&g_gdLock, "tww_gd", SCE_KERNEL_MUTEX_ATTR_RECURSIVE, 0, nullptr) >= 0;
int g_gdDepth, g_gdLevel; // under the lock
bool g_gdOsLock;
SceUID g_gameThread;
unsigned g_osWaits[2], g_osWaitUs[2]; // the game thread's, the others'
} // namespace

extern "C" void tww_vita_gd_begin()
{
    if (g_gdLockMade)
        sceKernelLockLwMutex(&g_gdLock, 1, nullptr);
    if (g_gdDepth++ == 0) {
        g_gdOsLock = !tww_vita_gd_own_lock || !g_gdLockMade;
        if (g_gdOsLock)
            g_gdLevel = OSDisableInterrupts();
    }
}

extern "C" void tww_vita_gd_end()
{
    if (--g_gdDepth == 0 && g_gdOsLock)
        OSRestoreInterrupts(g_gdLevel);
    if (g_gdLockMade)
        sceKernelUnlockLwMutex(&g_gdLock, 1);
}

// Called with the lock taken.
extern "C" void tww_vita_os_lock_waited(unsigned us)
{
    const int k = sceKernelGetThreadId() == g_gameThread ? 0 : 1;
    ++g_osWaits[k];
    g_osWaitUs[k] += us;
}

extern "C" void tww_vita_os_lock_take(unsigned* out4)
{
    g_gameThread = sceKernelGetThreadId(); // the report runs on the game thread
    for (int k = 0; k < 2; ++k) {
        out4[k * 2] = g_osWaits[k];
        out4[k * 2 + 1] = g_osWaitUs[k];
        g_osWaits[k] = g_osWaitUs[k] = 0;
    }
}
