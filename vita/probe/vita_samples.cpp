// 04.00 WORKER SAMPLES (LOG): a thread that looks, about a thousand times a second, at what the GX
// worker (aurora lib/gx/vita_zones.hpp) and the game thread (f_pc_manager.cpp) are doing. The marks
// cost a few instructions, so the times are those of a normal run, which CPU PROFILE's are not. It is
// real time: a thread that waits or is held up counts where it stands.

#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <cstdio>
#include <cstring>

extern "C" int tww_vita_samples = 1; // vita_menu.cpp
extern "C" volatile unsigned aurora_vita_zone, aurora_vita_zone_phase;
extern "C" volatile unsigned tww_vita_game_zone = 0;
extern "C" volatile unsigned tww_vita_game_part; // 04.23: c_bg_s.cpp, VITA_PART
extern "C" unsigned tww_vita_helper_cpu_mask();

namespace {
constexpr unsigned kZones = 32, kPhases = 24, kGame = 128;
const char* const kNames[kZones] = {
    "idle", "dispatch", "bp", "cp", "xf", "native_xf", "texobj", "aurora", "replay", "patch", "prepared", "arrays",
    "pipe_memo", "pipe_fill", "pipe_find", "pipe_miss", "textures", "bind", "uniforms", "record", "gx_draw", "quads",
    "quad_verts", "immediate", "task", "split", "cull", "lock"};
unsigned g_worker[kPhases][kZones], g_taken, g_since;
struct Game { unsigned zone, n; } g_game[kGame];
volatile bool g_clear;
// 04.23: what the game thread does inside a process: of all of them, and of the enemies that weigh most and Link.
constexpr unsigned kParts = 16, kWho = 6;
const char* const kPartNames[kParts] = {"rest", "ground", "line", "wall", "roof", "anim", "sound", "light",
    "shadow_poly", "damage", "think", "hair", "armour"};
const unsigned kWhoZone[kWho] = {0, 0xbe, 0xbd, 0xc0, 0xa9, 0x101};
const char* const kWhoNames[kWho] = {"all", "bokoblin", "moblin", "darknut", "link", "items"};
unsigned g_parts[kWho][kParts];

int sampler(SceSize, void*)
{
    for (;;) {
        // Not a divisor of a frame or of the display's period.
        sceKernelDelayThread(tww_vita_samples ? 930 : 200000);
        if (g_clear) {
            std::memset(g_worker, 0, sizeof g_worker);
            std::memset(g_game, 0, sizeof g_game);
            std::memset(g_parts, 0, sizeof g_parts);
            g_taken = 0;
            g_since = sceKernelGetProcessTimeLow();
            g_clear = false;
        }
        if (!tww_vita_samples)
            continue;
        const unsigned zone = aurora_vita_zone, phase = aurora_vita_zone_phase, game = tww_vita_game_zone;
        ++g_worker[phase < kPhases ? phase : kPhases - 1][zone < kZones ? zone : kZones - 1];
        ++g_taken;
        const unsigned part = tww_vita_game_part < kParts ? tww_vita_game_part : 0;
        ++g_parts[0][part];
        for (unsigned w = 1; w < kWho; ++w)
            if (game == kWhoZone[w])
                ++g_parts[w][part];
        for (unsigned i = 0, at = game * 2654435761u >> 25; i < kGame; ++i, at = (at + 1) % kGame)
            if (g_game[at].n == 0 || g_game[at].zone == game) {
                g_game[at].zone = game;
                ++g_game[at].n;
                break;
            }
    }
    return 0;
}
} // namespace

// Every 10 s, with the frames of the window. Hundredths of a millisecond per frame.
extern "C" void tww_vita_samples_report(int fd, unsigned frames, void (*log)(int, const char*, ...))
{
    static bool started = false;
    if (!started) {
        started = true;
        const SceUID thread = sceKernelCreateThread("tww_samples", sampler, 156, 16 * 1024, 0, int(tww_vita_helper_cpu_mask()), nullptr);
        if (thread >= 0)
            sceKernelStartThread(thread, 0, nullptr);
        return;
    }
    if (!tww_vita_samples || !frames || !g_taken || g_clear)
        return;
    const float each = float(sceKernelGetProcessTimeLow() - g_since) / g_taken / frames / 10.0f;
    char line[700];
    unsigned total[kZones] = {};
    for (unsigned p = 0; p < kPhases; ++p)
        for (unsigned z = 0; z < kZones; ++z)
            total[z] += g_worker[p][z];
    const auto print = [&](const char* name, const unsigned* counts) {
        int n = std::snprintf(line, sizeof line, "vita-samples-worker-0.01ms %s", name);
        for (unsigned z = 0; z < kZones; ++z)
            if (counts[z] && kNames[z])
                n += std::snprintf(line + n, sizeof line - n, " %s=%u", kNames[z], unsigned(counts[z] * each + 0.5f));
        log(fd, "%s\n", line);
    };
    log(fd, "vita-samples taken=%u frames=%u each_us=%u\n", g_taken, frames, unsigned(each * 10.0f * frames));
    print("all", total);
    // The painter phases' numbers of vita-worker-phase: opa_p, opa, 2d.
    print("opa_p", g_worker[7]);
    print("opa", g_worker[8]);
    print("shadow", g_worker[4]);
    print("2d", g_worker[22]);
    for (unsigned w = 0; w < kWho; ++w) {
        int n = std::snprintf(line, sizeof line, "vita-samples-parts-0.01ms %s", kWhoNames[w]);
        unsigned sum = 0;
        for (unsigned p = w == 0 ? 1 : 0; p < kParts; ++p) {
            sum += g_parts[w][p];
            if (g_parts[w][p] && kPartNames[p])
                n += std::snprintf(line + n, sizeof line - n, " %s=%u", kPartNames[p], unsigned(g_parts[w][p] * each + 0.5f));
        }
        if (sum)
            log(fd, "%s\n", line);
    }
    int n = std::snprintf(line, sizeof line, "vita-samples-game-0.01ms");
    for (int k = 0; k < 40; ++k) {
        Game* best = nullptr;
        for (auto& g : g_game)
            if (g.n && (!best || g.n > best->n))
                best = &g;
        if (!best || n > int(sizeof line) - 24)
            break;
        n += std::snprintf(line + n, sizeof line - n, " %x=%u", best->zone, unsigned(best->n * each + 0.5f));
        best->n = 0;
    }
    log(fd, "%s\n", line);
    g_clear = true;
}
