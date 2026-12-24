#include <psp2/kernel/threadmgr.h>
#include "gpu.h"
#include "vita_disc_choice.hpp"
#include "vita_dvd_platform.h"
#include "pc_internal.h"
#include "pc/pc_qol.h"
#include "cos_sdk/hooks.h"
#include "m_Do/m_Do_audio.h"
#include "JSystem/JKernel/JKRHeap.h"

#include <aurora/dvd.h>
#include <dolphin/os.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" void aurora_set_guest_write_hooks(uint64_t (*generation)(const void*, size_t), void (*notify)(const void*, size_t));
extern "C" bool aurora_vita_guest_writes_init();
extern "C" uint64_t aurora_vita_guest_write_generation(const void* p, size_t size);
extern "C" void aurora_vita_guest_write_notify(const void* p, size_t size);

extern "C" {
int tww_vita_async_log = 1; // 03.48 vita_menu.cpp ASYNC LOG (logv below)
unsigned int _newlib_heap_size_user = 96 * 1024 * 1024;
unsigned int _pthread_stack_default_user = 1024 * 1024;
unsigned int _sceUserMainThreadStackSize = 2 * 1024 * 1024;
}

extern "C" int aurora_main(int argc, char **argv);
extern "C" void tww_vita_settings_load();
extern "C" void tww_vita_profiler_start(void) __attribute__((weak));
extern "C" int tww_vita_gxm_init(SceUID log, int argc, char **argv);

namespace {
constexpr char DataDir[] = "ux0:data/tww";
char DiscPath[320] = ""; // find_disc()
SceUID game_log = -1;


extern "C" unsigned tww_vita_helper_cpu_mask();

void *thread_launch(OSThread *) { return JKRHeap::getCurrentHeap(); }

extern "C" void tww_vita_thread_register(const char *name);
extern "C" void tww_vita_audio_priority(int clock); // vita_cores.cpp

void thread_start(OSThread *thread, void *heap)
{
    {
        // 02.65: named by OS priority for the CPU report (JAudio's threads are the high ones).
        char name[12];
        std::snprintf(name, sizeof name, "os%d", thread ? static_cast<int>(thread->priority) : -1);
        tww_vita_thread_register(name);
        if (thread && thread->priority == 2)
            tww_vita_audio_priority(0); // 03.97 JAudio
    }
    JKRHeap::sCurrentHeap = static_cast<JKRHeap *>(heap);
    // The game's own threads (audio, DVD, decompression, card) may run on any core:
    // they would otherwise inherit the game thread's core 0. Pinned to one core
    // together (01.60) the audio threads' DSP boot hung. Cores 0 and 2 (01.70):
    // core 1 is the GX worker's alone.
    // 01.95: the helper cores of CORE LAYOUT (vita_cores.cpp).
    sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), int(tww_vita_helper_cpu_mask()));
}

// 03.48 ASYNC LOG: the lines go to a ring buffer in memory and a low-priority thread writes them
// to the card every 50 ms, so the 10 s report (~100 lines, ~400 ms of synchronous writes) no
// longer stops the game. Milestones, fatal messages and a full buffer drain it at once.
namespace {
constexpr uint32_t kLogRing = 256u << 10;
char g_logRing[kLogRing];
uint32_t g_logHead = 0, g_logTail = 0; // bytes; entries [int fd][u16 len][text]
SceKernelLwMutexWork g_logLock, g_logIoLock;
bool g_logStarted = false;
int g_logThreadResult = 1; // 03.50: creation/start result (negative: no writer thread)
volatile uint32_t g_logBytes = 0, g_logDrops = 0, g_logWrites = 0, g_logMaxUs = 0, g_logSyncDrains = 0;
char g_logBatch[kLogRing];

uint32_t log_used() { return g_logHead - g_logTail; }

void log_ring_put(const void* data, uint32_t n)
{
    const auto* b = static_cast<const char*>(data);
    for (uint32_t i = 0; i < n; ++i)
        g_logRing[(g_logHead + i) % kLogRing] = b[i];
    g_logHead += n;
}

// Writes every queued line (in order, consecutive lines of one file in one write).
void log_drain()
{
    sceKernelLockLwMutex(&g_logIoLock, 1, nullptr);
    sceKernelLockLwMutex(&g_logLock, 1, nullptr);
    const uint32_t n = log_used();
    for (uint32_t i = 0; i < n; ++i)
        g_logBatch[i] = g_logRing[(g_logTail + i) % kLogRing];
    g_logTail += n;
    sceKernelUnlockLwMutex(&g_logLock, 1);
    const uint64_t start = sceKernelGetProcessTimeWide();
    uint32_t pos = 0;
    while (pos + 6 <= n) {
        int fd;
        uint16_t len;
        std::memcpy(&fd, g_logBatch + pos, 4);
        std::memcpy(&len, g_logBatch + pos + 4, 2);
        uint32_t end = pos + 6 + len, runStart = pos + 6, runLen = len;
        // join the following entries of the same file into one write
        char* out = g_logBatch + runStart;
        while (end + 6 <= n) {
            int fd2;
            uint16_t len2;
            std::memcpy(&fd2, g_logBatch + end, 4);
            std::memcpy(&len2, g_logBatch + end + 4, 2);
            if (fd2 != fd)
                break;
            std::memmove(out + runLen, g_logBatch + end + 6, len2);
            runLen += len2;
            end += 6 + len2;
        }
        if (fd >= 0 && runLen) {
            sceIoWrite(fd, out, runLen);
            ++g_logWrites;
        }
        pos = end;
    }
    const uint32_t us = uint32_t(sceKernelGetProcessTimeWide() - start);
    if (us > g_logMaxUs)
        g_logMaxUs = us;
    sceKernelUnlockLwMutex(&g_logIoLock, 1);
}

int log_thread(SceSize, void*)
{
    for (;;) {
        sceKernelDelayThread(50000);
        if (log_used())
            log_drain();
    }
    return 0;
}

void log_start()
{
    sceKernelCreateLwMutex(&g_logLock, "tww_log", 0, 0, nullptr);
    sceKernelCreateLwMutex(&g_logIoLock, "tww_log_io", 0, 0, nullptr);
    // Low user priority, any core: it runs when the game threads wait. 03.50: 0x10000100 + 60
    // (03.48/03.49) was outside the user range: the thread was never created, and the ring was
    // only written when it filled (a synchronous drain of ~256 KB).
    const SceUID thread = sceKernelCreateThread("tww_log_writer", log_thread, 0x10000100 + 20, 64 * 1024, 0, 0, nullptr);
    g_logThreadResult = thread;
    if (thread >= 0)
        g_logThreadResult = sceKernelStartThread(thread, 0, nullptr);
    g_logStarted = true;
}
} // namespace

extern "C" void tww_vita_log_flush()
{
    if (g_logStarted && log_used()) {
        ++g_logSyncDrains;
        log_drain();
    }
}

extern "C" int tww_vita_log_thread_result() { return g_logThreadResult; }

extern "C" void tww_vita_log_stats_peek(uint32_t* backlog)
{
    *backlog = g_logStarted ? log_used() : 0;
}

extern "C" void tww_vita_log_stats(uint32_t* bytes, uint32_t* drops, uint32_t* writes, uint32_t* max_us, uint32_t* backlog, uint32_t* sync_drains)
{
    *bytes = g_logBytes;
    *drops = g_logDrops;
    *writes = g_logWrites;
    *max_us = g_logMaxUs;
    *backlog = g_logStarted ? log_used() : 0;
    *sync_drains = g_logSyncDrains;
    g_logBytes = g_logDrops = g_logWrites = g_logMaxUs = g_logSyncDrains = 0;
}

void logv(SceUID log, const char *format, va_list arguments)
{
    char message[768];
    const int length = std::vsnprintf(message, sizeof(message), format, arguments);
    if (log < 0 || length <= 0)
        return;
    const size_t count = static_cast<size_t>(length) < sizeof(message)
        ? static_cast<size_t>(length) : sizeof(message) - 1;
    if (!tww_vita_async_log) {
        tww_vita_log_flush(); // keep the order with lines queued before the switch
        sceIoWrite(log, message, count);
        return;
    }
    if (!g_logStarted)
        log_start();
    const int fd = log;
    const uint16_t len = static_cast<uint16_t>(count);
    sceKernelLockLwMutex(&g_logLock, 1, nullptr);
    bool full = log_used() + 6 + len > kLogRing;
    if (!full) {
        log_ring_put(&fd, 4);
        log_ring_put(&len, 2);
        log_ring_put(message, len);
        g_logBytes += len;
    }
    const bool noWriter = g_logThreadResult < 0 && log_used() > (16u << 10);
    sceKernelUnlockLwMutex(&g_logLock, 1);
    if (noWriter)
        tww_vita_log_flush(); // 03.50: without the thread, small synchronous drains as before
    if (full) {
        // The writer is behind: drain here (synchronous, as before) and queue the line.
        tww_vita_log_flush();
        sceKernelLockLwMutex(&g_logLock, 1, nullptr);
        if (log_used() + 6 + len <= kLogRing) {
            log_ring_put(&fd, 4);
            log_ring_put(&len, 2);
            log_ring_put(message, len);
            g_logBytes += len;
        } else
            ++g_logDrops;
        sceKernelUnlockLwMutex(&g_logLock, 1);
    }
}

// Homebrew starts at 333 MHz CPU and 111 MHz GPU; the game needs the maximum.
void raise_clocks(SceUID log)
{
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    char message[160];
    const int length = std::snprintf(message, sizeof(message),
        "vita-clocks arm=%d bus=%d gpu=%d xbar=%d\n",
        scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(),
        scePowerGetGpuClockFrequency(), scePowerGetGpuXbarClockFrequency());
    if (log >= 0 && length > 0)
        sceIoWrite(log, message, static_cast<SceSize>(length));
}
}

void probe_log(SceUID log, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    logv(log, format, arguments);
    va_end(arguments);
}

extern "C" void tww_vita_cores_cancel(); // vita_cores.cpp
extern "C" void tww_vita_notice(const char* const* lines, int count); // vita_menu.cpp

namespace pc {
Config gConfig;

void writef(int, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    logv(game_log, format, arguments);
    va_end(arguments);
}

void discMessage(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    logv(game_log, format, arguments);
    va_end(arguments);
    probe_log(game_log, "\n");
}

[[noreturn]] void exitDisc()
{
    tww_vita_cores_cancel(); // not the core layout's fault
    pc_exit(PC_EXIT_DISC);
}
}

extern "C" void tww_vita_watchdog_note(const char *milestone);

extern "C" void pc_milestone(const char *name)
{
    tww_vita_watchdog_note(name);
    probe_log(game_log, "%s\n", name);
    tww_vita_log_flush();
    if (game_log >= 0)
        { tww_vita_log_flush(); sceIoSyncByFd(game_log, 0); }
}

extern "C" void probe_scheduler_diagnostic(const char *message, bool fatal)
{
    probe_log(game_log, "scheduler%s: %s\n", fatal ? " fatal" : "", message);
    if (fatal)
        tww_vita_log_flush();
    if (fatal && game_log >= 0)
        { tww_vita_log_flush(); sceIoSyncByFd(game_log, 0); }
}

extern "C" void tww_vita_settings_load();
extern "C" void tww_vita_aspect_setup();
extern "C" void tww_vita_cores_setup();
extern "C" bool tww_vita_audio_muted();
extern "C" bool tww_vita_skip_intro();

// 04.26: why the chosen file cannot be played, or null: its first block is always the disc's header.
static const char *disc_problem()
{
    unsigned char magic[4] = {}, header[8] = {};
    const SceUID file = sceIoOpen(DiscPath, SCE_O_RDONLY, 0);
    if (file < 0)
        return nullptr; // the usual path reports it
    const bool read = sceIoRead(file, magic, sizeof magic) == int(sizeof magic) && sceIoLseek(file, 0x8000, SCE_SEEK_SET) == 0x8000 &&
                      sceIoRead(file, header, sizeof header) == int(sizeof header);
    sceIoClose(file);
    if (!read || std::memcmp(magic, "CISO", 4) != 0)
        return "THE FILE IS NOT A CISO IMAGE";
    if (std::memcmp(header, "GZLE01", 6) != 0 || header[7] != 0)
        return "THIS IS ANOTHER DISC";
    return nullptr;
}

static bool file_exists(const char *path)
{
    SceIoStat stat;
    std::memset(&stat, 0, sizeof stat);
    return sceIoGetstat(path, &stat) >= 0;
}

// 04.22: any *.ciso (vita_disc_choice.hpp). Without one to open, the reason on the screen until a button is pressed.
static void find_disc()
{
    tww_disc::Choice choice;
    const SceUID dir = sceIoDopen(DataDir);
    if (dir >= 0) {
        SceIoDirent entry;
        std::memset(&entry, 0, sizeof entry);
        while (sceIoDread(dir, &entry) > 0) {
            if (!SCE_S_ISDIR(entry.d_stat.st_mode))
                choice.add(entry.d_name);
            std::memset(&entry, 0, sizeof entry);
        }
        sceIoDclose(dir);
    }
    const char *name = choice.name();
    probe_log(game_log, "vita-disc ciso_files=%d chosen=%s\n", choice.count, name ? name : "-");
    if (name) {
        std::snprintf(DiscPath, sizeof DiscPath, "%s/%s", DataDir, name);
        if (!file_exists("ur0:data/libshacccg.suprx") && !file_exists("ur0:data/external/libshacccg.suprx")) {
            probe_log(game_log, "vita-no-shader-compiler\n");
            tww_vita_log_flush();
            const char *compiler[] = {"LIBSHACCCG.SUPRX IS MISSING", "", "INSTALL IT WITH SHARKBR33D.", "IT GOES IN UR0:DATA/", "",
                                      "PRESS ANY BUTTON TO CLOSE"};
            tww_vita_notice(compiler, 6);
            pc_exit(PC_EXIT_USAGE);
        }
        if (const char *problem = disc_problem()) {
            probe_log(game_log, "vita-disc-problem %s\n", problem);
            tww_vita_log_flush();
            const char *wrong[] = {problem, "", "THE PORT NEEDS THE USA DISC REVISION 0 (GZLE01)", "CONVERTED TO CISO", "",
                                   "PRESS ANY BUTTON TO CLOSE"};
            tww_vita_notice(wrong, 6);
            pc_exit(PC_EXIT_DISC);
        }
        return;
    }
    tww_vita_log_flush();
    const char *none[] = {"NO DISC FOUND", "", "COPY YOUR GAME, AS A .CISO FILE, TO", "UX0:DATA/TWW/", "", "PRESS ANY BUTTON TO CLOSE"};
    const char *many[] = {"MORE THAN ONE .CISO FILE IN UX0:DATA/TWW/", "", "LEAVE ONLY ONE, OR NAME THE ONE TO PLAY", "TWW.CISO", "",
                          "PRESS ANY BUTTON TO CLOSE"};
    tww_vita_notice(choice.count ? many : none, 6);
    pc_exit(PC_EXIT_DISC);
}

extern "C" void pc_harness_init(int, char **)
{
    find_disc(); // before the core layout notes this start as pending
    // Settings first: COS_ASPECT must be set before the game reads it.
    tww_vita_settings_load();
    tww_vita_cores_setup();  // before any helper thread starts
    tww_vita_aspect_setup();
    pc::gConfig.audio = !tww_vita_audio_muted();
    pc::gConfig.disc = DiscPath;
    // The legend and the Outset prologue play unless SKIP INTRO is on.
    pc_qol_set("COS_QOL_SKIP_INTRO", tww_vita_skip_intro() ? "1" : "0");
    pc_milestone(tww_vita_skip_intro() ? "vita-opening-legend-skip-enabled" : "vita-opening-legend-plays");
}

extern "C" OSThread *pc_main_thread()
{
    return COSSdkGetDefaultThread();
}

extern "C" void pc_aurora_init(int argc, char **argv)
{
    if (tww_vita_gxm_init(game_log, argc, argv) != 0)
        pc_exit(PC_EXIT_USAGE);
    tww_vita_set_dvd_log(game_log);
    pc_milestone("vita-opening-disc");
    if (!aurora_dvd_open(DiscPath))
        pc::exitDisc();
    pc_milestone("vita-loading-disc-assets");
    pc::loadAssets();
    OSInit();
    COSSdkSetThreadLaunchHook(thread_launch);
    COSSdkSetThreadStartHook(thread_start);
    // Muted: the game sees its audio as ready and never starts JAudio.
    if (tww_vita_audio_muted())
        mDoAud_zelAudio_c::onInitFlag();
    // 02.82: guest write log for the texture caches (mh3-aurora-vita-guest-writes.patch).
    if (aurora_vita_guest_writes_init())
        aurora_set_guest_write_hooks(aurora_vita_guest_write_generation, aurora_vita_guest_write_notify);
    pc_milestone("vita-platform-ready");
}

extern "C" [[noreturn]] void pc_exit(int status)
{
    probe_log(game_log, "vita-process-exit %d\n", status);
    if (game_log >= 0)
        { tww_vita_log_flush(); sceIoSyncByFd(game_log, 0); }
    sceKernelExitProcess(status);
    std::abort();
}

extern "C" void tww_vita_begin_host_alloc() { JKRPcBeginHostAlloc(); }
extern "C" void tww_vita_end_host_alloc() { JKRPcEndHostAlloc(); }

int main(int argc, char **argv)
{
    sceIoMkdir(DataDir, 0777);
    game_log = sceIoOpen("ux0:data/tww/tww.log", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    pc_milestone("vita-executable-entered");
    pc_milestone("vita-build-" TWW_VITA_GAME_VERSION);
    raise_clocks(game_log);
    if (tww_vita_profiler_start)
        tww_vita_profiler_start();
    pc_exit(aurora_main(argc, argv));
}

// cos_sdk's AR/AI/DSP: MEM1's size as configured in tww_vita_gxm_init (mh3 Aurora's
// AuroraConfig differs from the headers cos_sdk is compiled with).
extern "C" uint32_t tww_vita_mem1_size() { return 128u * 1024u * 1024u; }
