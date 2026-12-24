// 04.07 HIDE ACTORS BEHIND SCENERY: the game draws every actor in front of the camera, also the ones
// with a hill or a house in between (on the way to Outset's forest, the whole village: 04.06 log,
// villagers and pigs, 21 fps against 27-30). An actor whose cull box cannot be seen from the camera,
// by the game's own collision, is not drawn. Its logic goes on as if it had been.
//
// Conservative: the eight corners of the box and two points of its axis; one clear line is enough to
// draw it. Lines go only against the static scenery, not through what the game's camera ignores.
// Two failed tests in a row to hide, one clear line to show it again. Never the player, enemies,
// actors near the camera, big ones, in events or right after the camera jumps.
#include "d/d_com_inf_game.h"
#include "d/d_bg_s.h"
#include "SSystem/SComponent/c_counter.h"
#include "d/d_bg_s_lin_chk.h"
#include "f_op/f_op_actor.h"
#include "f_op/f_op_actor_mng.h"
#include "f_op/f_op_camera_mng.h"
#include "pc_internal.h"
#include <psp2/kernel/processmgr.h>
#include <cstdio>
#include <cstring>

extern "C" void tww_vita_actor_cull_box(fopAc_ac_c *actor, cXyz *min, cXyz *max);
extern "C" {
int tww_vita_hidden_actors = 1; // vita_menu.cpp HIDE ACTORS BEHIND SCENERY
}

namespace {
constexpr float kNear = 500.f, kBig = 600.f, kJump = 300.f;
struct Entry {
    fpc_ProcID id;
    u32 next;   // frame of the next test
    u8 failed;  // tests in a row without a clear line
    u8 point;   // the last point seen
    s16 name;
};
Entry g_entries[256];
u32 g_frame = ~0u, g_jumpFrame;
cXyz g_eye;
bool g_ready;
unsigned g_tests, g_rays, g_hiddenDraws, g_us;
struct Name { s16 name; unsigned n; } g_names[16];

// 04.08: a line costs ~88 us (04.07 log: 100 lines, 9 ms a frame with 30 actors hidden). What stopped
// each line is remembered, a triangle of the static scenery: while it is still in the way there is
// nothing to ask. Real lines have a budget per frame, and an actor waits its turn with what it had.
constexpr int kRaysPerFrame = 6;
int g_raysLeft;

struct Blocker {
    cXyz a, b, c;
    float side; // of the eye, when it was found
};
struct Blockers {
    Blocker tri[10];
    u16 known;
} g_blockers[256];

inline cXyz sub(const cXyz &a, const cXyz &b) { return cXyz(a.x - b.x, a.y - b.y, a.z - b.z); }
inline cXyz cross(const cXyz &a, const cXyz &b) { return cXyz(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline float dot(const cXyz &a, const cXyz &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

float side_of(const Blocker &t, const cXyz &p)
{
    return dot(cross(sub(t.b, t.a), sub(t.c, t.a)), sub(p, t.a));
}

// The segment from the eye to p crosses the triangle, from the same side as when it was found.
bool still_blocks(const Blocker &t, const cXyz &p)
{
    const cXyz e1 = sub(t.b, t.a), e2 = sub(t.c, t.a), d = sub(p, g_eye);
    const cXyz h = cross(d, e2);
    const float det = dot(e1, h);
    if (det > -1e-4f && det < 1e-4f)
        return false;
    const float inv = 1.f / det;
    const cXyz o = sub(g_eye, t.a);
    const float u = dot(o, h) * inv;
    if (u < 0.f || u > 1.f)
        return false;
    const cXyz q = cross(o, e1);
    const float v = dot(d, q) * inv, at = dot(e2, q) * inv;
    return v >= 0.f && u + v <= 1.f && at > 0.f && at < 1.f && side_of(t, g_eye) * t.side > 0.f;
}

bool clear_line(cXyz to, fopAc_ac_c *actor, Blockers &memory, int i)
{
    ++g_rays;
    --g_raysLeft;
    cXyz eye = g_eye;
    dBgS_CamLinChk line;
    line.Set(&eye, &to, actor);
    if (!dComIfG_Bgsp()->LineCrossNonMoveBG(&line))
        return true;
    Blocker &t = memory.tri[i];
    dComIfG_Bgsp()->GetTriPnt(line, &t.a, &t.b, &t.c);
    t.side = side_of(t, g_eye);
    memory.known |= u16(1u << i);
    return false;
}

// 1: some point of the actor's box can be seen. 0: none. -1: not known yet, no lines left this frame.
int seen(fopAc_ac_c *actor, Entry &e, Blockers &memory)
{
    cXyz lo, hi;
    tww_vita_actor_cull_box(actor, &lo, &hi);
    if (hi.x - lo.x > kBig || hi.y - lo.y > kBig || hi.z - lo.z > kBig)
        return 1;
    const float mx = (lo.x + hi.x) * 0.5f, mz = (lo.z + hi.z) * 0.5f;
    MtxP m = fopAcM_GetMtx(actor);
    bool unknown = false;
    for (int k = 0; k < 10; ++k) {
        const int i = (e.point + k) % 10;
        cXyz p = i == 8 ? cXyz(mx, hi.y, mz) : i == 9 ? cXyz(mx, lo.y + (hi.y - lo.y) * 0.6f, mz)
                                                      : cXyz(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z);
        cXyz w = p;
        if (m != NULL)
            mDoMtx_multVec(m, &p, &w);
        if (k == 0) {
            const cXyz d = sub(w, g_eye);
            if (dot(d, d) < kNear * kNear)
                return 1;
        }
        if ((memory.known >> i & 1) && still_blocks(memory.tri[i], w))
            continue;
        memory.known &= u16(~(1u << i));
        if (g_raysLeft <= 0) {
            unknown = true;
            continue;
        }
        if (clear_line(w, actor, memory, i)) {
            e.point = u8(i);
            return 1;
        }
    }
    return unknown ? -1 : 0;
}
} // namespace

extern "C" int tww_vita_actor_hidden(fopAc_ac_c *actor, int forced)
{
    if (!tww_vita_hidden_actors || forced || actor->group == fopAc_PLAYER_e || actor->group == fopAc_ENEMY_e ||
        !fopAcM_CheckStatus(actor, fopAcStts_CULL_e) || dComIfGp_event_runCheck())
        return 0;
    const u32 frame = g_Counter.mCounter0;
    if (frame != g_frame) {
        camera_class *camera = dComIfGp_getCamera(0);
        g_ready = camera != NULL;
        if (!g_ready)
            return 0;
        const cXyz eye = camera->view.mLookat.mEye;
        const float dx = eye.x - g_eye.x, dy = eye.y - g_eye.y, dz = eye.z - g_eye.z;
        if (dx * dx + dy * dy + dz * dz > kJump * kJump)
            g_jumpFrame = frame;
        g_eye = eye;
        g_frame = frame;
        g_raysLeft = kRaysPerFrame;
        // Another room or stage: its scenery is another.
        static int s_room = -100;
        const int room = dComIfGp_roomControl_getStayNo();
        if (room != s_room || frame - g_jumpFrame == 0) {
            s_room = room;
            for (Blockers &b : g_blockers)
                b.known = 0;
        }
    }
    if (!g_ready || frame - g_jumpFrame < 3)
        return 0;
    const fpc_ProcID id = fopAcM_GetID(actor);
    const u32 slot = (u32(id) * 2654435761u) >> 24;
    Entry &e = g_entries[slot];
    Blockers &memory = g_blockers[slot];
    if (e.id != id) {
        std::memset(&e, 0, sizeof e);
        e.id = id;
        e.name = fopAcM_GetName(actor);
        e.point = 9;
        e.next = frame;
        memory.known = 0;
    }
    if (s32(frame - e.next) >= 0) {
        const uint64_t t0 = sceKernelGetProcessTimeWide();
        ++g_tests;
        // A remembered triangle is asked for again now and then, one point at a time.
        if (((frame + u32(id)) & 31) == 0)
            memory.known &= u16(~(1u << ((frame >> 5) % 10)));
        const int now = seen(actor, e, memory);
        if (now > 0)
            e.failed = 0;
        else if (now == 0 && e.failed < 2)
            ++e.failed;
        // Hidden, about to be or not known: again in the next frame. Seen: every few, spread by the id.
        e.next = frame + (now > 0 ? 8 + (u32(id) & 3) : 1);
        g_us += unsigned(sceKernelGetProcessTimeWide() - t0);
    }
    if (e.failed < 2)
        return 0;
    ++g_hiddenDraws;
    for (Name &n : g_names)
        if (n.n == 0 || n.name == e.name) {
            n.name = e.name;
            ++n.n;
            break;
        }
    return 1;
}

extern "C" void GXVitaNativeLineStats(u32* out5); // 04.12 aurora
extern "C" void GXVitaLineGroupStats(u32* out2); // 04.13 aurora
extern "C" int aurora_vita_line_groups;
extern "C" int tww_vita_reflect_once; // 04.14 d_a_bgn.cpp
extern "C" unsigned tww_vita_reflect_counts[2];
// 04.15
extern "C" int tww_vita_overlap_events, tww_vita_event_realtime, tww_vita_particle_sort, tww_vita_fast_mist, tww_vita_ripple_native;
extern "C" unsigned tww_vita_event_stats[4], tww_vita_particle_sort_stats[4], tww_vita_mist_sprites[2], tww_vita_ripple_quads;
extern unsigned tww_vita_demo_stats[3]; // d_demo.cpp
extern "C" int aurora_vita_trim_particles; // 04.16
// 04.17
extern "C" int tww_vita_fast_sand, aurora_vita_fast_smoke, tww_vita_particle_groups, tww_vita_link_anm_nowait, tww_vita_demo_one_pass;
extern "C" volatile int tww_vita_cheat_clothes;
extern "C" int aurora_vita_cmpr_clear; // 04.19
extern "C" int tww_vita_sky_nowait; // 04.20
extern "C" int aurora_vita_indirect_lod; // 04.21
extern "C" int tww_vita_fast_anim, pc_aim_gyro(void); // 04.24
extern "C" unsigned tww_vita_envelope_stats[2];
extern "C" int aurora_vita_native_ropes; // 04.23
extern "C" void aurora_vita_short_stats(unsigned* out3); // 04.25
extern "C" int aurora_vita_shaders_later();
extern "C" void GXVitaNativeRopeStats(unsigned* out2);
extern "C" const char* GXVitaGxTevText();
extern "C" int tww_vita_fast_collision, tww_vita_stencil_shadows, tww_vita_mist_one_pass, aurora_vita_stencil_ready; // 04.23
extern "C" unsigned tww_vita_stencil_shadow_count;
extern "C" unsigned aurora_vita_moved_boundaries();
extern "C" unsigned tww_vita_sky_released, tww_vita_sky_kept;
extern "C" void aurora_vita_cmpr_counts(unsigned* out2);
extern "C" unsigned tww_vita_link_anm_frees, tww_vita_particle_group_stats[2];
extern unsigned tww_vita_demo_pass_saved; // f_pc_manager.cpp
extern "C" void GXVitaTrimStats(u32* out4);
extern "C" unsigned aurora_vita_overdue_tasks;
extern "C" int aurora_vita_native_lines;
extern "C" void GXVitaNativeFireStats(u32* out3); // 04.11 aurora
extern "C" uint32_t aurora_vita_fire_draws();
extern "C" int aurora_vita_native_fire;
extern "C" int tww_vita_mist_lowres, tww_vita_mist_blur; // vita_runtime_hooks.cpp (04.09)
extern "C" unsigned tww_vita_mist_counts[3];
extern "C" void tww_vita_hidden_log(unsigned frames)
{
    const double f = frames ? double(frames) : 1.0;
    char line[320];
    int len = 0;
    line[0] = '\0';
    for (const Name &n : g_names)
        if (n.n && len < int(sizeof line) - 24)
            len += std::snprintf(line + len, sizeof line - len, " %x:%.1f", unsigned(u16(n.name)), n.n / f);
    pc::writef(2, "vita-hidden-actors enabled=%d per_frame hidden=%.1f tests=%.1f rays=%.1f us=%.0f names%s\n", tww_vita_hidden_actors,
               g_hiddenDraws / f, g_tests / f, g_rays / f, g_us / f, line);
    u32 fire[3];
    GXVitaNativeFireStats(fire);
    pc::writef(2, "vita-native-fire enabled=%d per_frame particles=%.1f draws=%.1f gx=%.1f why=%u\n", aurora_vita_native_fire,
               fire[0] / f, aurora_vita_fire_draws() / f, fire[1] / f, fire[2]);
    pc::writef(2, "vita-events overlap=%d realtime=%d frames=%u extra_ticks=%u max_debt_ms=%u lost_ms=%u demo_updates=%u demo_frames=%u demo_max_debt_ms=%u\n",
               tww_vita_overlap_events, tww_vita_event_realtime, tww_vita_event_stats[0], tww_vita_event_stats[1],
               tww_vita_event_stats[2] / 1000, tww_vita_event_stats[3] / 1000, tww_vita_demo_stats[0], tww_vita_demo_stats[1],
               tww_vita_demo_stats[2] / 1000);
    pc::writef(2, "vita-particle-sort enabled=%d per_frame emitters=%.1f particles=%.1f changes_before=%.1f after=%.1f mist=%d sprites=%.1f alpha0=%.1f ripples=%d %.1f\n",
               tww_vita_particle_sort, tww_vita_particle_sort_stats[0] / f, tww_vita_particle_sort_stats[1] / f,
               tww_vita_particle_sort_stats[2] / f, tww_vita_particle_sort_stats[3] / f, tww_vita_fast_mist,
               tww_vita_mist_sprites[0] / f, tww_vita_mist_sprites[1] / f, tww_vita_ripple_native, tww_vita_ripple_quads / f);
    u32 trim[4];
    GXVitaTrimStats(trim);
    pc::writef(2, "vita-trim enabled=%d per_frame quads=%.1f cut=%.1f kept_percent=%.1f other_formats=%.1f\n", aurora_vita_trim_particles,
               trim[0] / f, trim[1] / f, trim[0] ? trim[2] / 2.56f / trim[0] : 100.0f, trim[3] / f);
    pc::writef(2, "vita-0417 one_pass=%d saved_passes=%u link_nowait=%d link_frees=%.1f groups=%d textures_kept=%.1f matrices_baked=%.1f fast_smoke=%d fast_sand=%d clothes=%d\n",
               tww_vita_demo_one_pass, tww_vita_demo_pass_saved, tww_vita_link_anm_nowait, tww_vita_link_anm_frees / f,
               tww_vita_particle_groups, tww_vita_particle_group_stats[0] / f, tww_vita_particle_group_stats[1] / f,
               aurora_vita_fast_smoke, tww_vita_fast_sand, int(tww_vita_cheat_clothes));
    pc::writef(2, "vita-sky-nowait enabled=%d released=%u kept=%u\n", tww_vita_sky_nowait, tww_vita_sky_released, tww_vita_sky_kept);
    tww_vita_sky_released = tww_vita_sky_kept = 0;
    pc::writef(2, "vita-0421 indirect_lod=%d moved_boundaries=%u\n", aurora_vita_indirect_lod, aurora_vita_moved_boundaries());
    pc::writef(2, "vita-0423 stencil_shadows=%d ready=%d drawn=%u mist_one_pass=%d fast_collision=%d\n", tww_vita_stencil_shadows, aurora_vita_stencil_ready, tww_vita_stencil_shadow_count,
               tww_vita_mist_one_pass, tww_vita_fast_collision);
    tww_vita_stencil_shadow_count = 0;
    unsigned shorts[3];
    aurora_vita_short_stats(shorts);
    pc::writef(2, "vita-0425 short_shaders ready=%u began_long=%u changed=%u waiting=%d\n", shorts[0], shorts[1], shorts[2],
               aurora_vita_shaders_later());
    pc::writef(2, "vita-0424 fast_anim=%d envelope_weights=%u products=%u aim_gyro=%d\n", tww_vita_fast_anim, tww_vita_envelope_stats[0],
               tww_vita_envelope_stats[1], pc_aim_gyro());
    tww_vita_envelope_stats[0] = tww_vita_envelope_stats[1] = 0;
    {
        unsigned ropes[2];
        GXVitaNativeRopeStats(ropes);
        pc::writef(2, "vita-native-ropes enabled=%d fits=%u left_on_gx=%u\n", aurora_vita_native_ropes, ropes[0], ropes[1]);
        static unsigned written;
        const char* text = GXVitaGxTevText();
        for (unsigned length = unsigned(std::strlen(text)); written < length;) {
            const unsigned part = length - written < 400 ? length - written : 400;
            pc::writef(2, "vita-gx-tev %.*s\n", int(part), text + written);
            written += part;
        }
    }
    unsigned cmpr[2];
    aurora_vita_cmpr_counts(cmpr);
    pc::writef(2, "vita-cmpr cutout_colours=%d dxt1=%u dxt5=%u\n", aurora_vita_cmpr_clear, cmpr[0], cmpr[1]);
    tww_vita_demo_pass_saved = tww_vita_link_anm_frees = tww_vita_particle_group_stats[0] = tww_vita_particle_group_stats[1] = 0;
    for (unsigned& v : tww_vita_event_stats) v = 0;
    for (unsigned& v : tww_vita_demo_stats) v = 0;
    for (unsigned& v : tww_vita_particle_sort_stats) v = 0;
    tww_vita_mist_sprites[0] = tww_vita_mist_sprites[1] = tww_vita_ripple_quads = 0;
    if (tww_vita_reflect_counts[0])
        pc::writef(2, "vita-reflections once=%d per_frame drawn=%.1f left_out=%.1f\n", tww_vita_reflect_once,
                   tww_vita_reflect_counts[0] / f, tww_vita_reflect_counts[1] / f);
    tww_vita_reflect_counts[0] = tww_vita_reflect_counts[1] = 0;
    u32 lines[5];
    GXVitaNativeLineStats(lines);
    u32 groups[2];
    GXVitaLineGroupStats(groups);
    pc::writef(2, "vita-native-lines enabled=%d per_frame strips=%.1f vertices=%.1f gx=%.1f why=%u us=%.0f line_groups=%d groups=%.1f fits=%.1f overdue_tasks=%u\n", aurora_vita_native_lines,
               lines[0] / f, lines[1] / f, lines[2] / f, lines[3], lines[4] / f, aurora_vita_line_groups, groups[0] / f, groups[1] / f,
               aurora_vita_overdue_tasks);
    pc::writef(2, "vita-mist enabled=%d blur=%d per_frame low=%.2f low_in_blur=%.2f full=%.2f\n", tww_vita_mist_lowres != 0,
               tww_vita_mist_blur, tww_vita_mist_counts[0] / f, tww_vita_mist_counts[1] / f, tww_vita_mist_counts[2] / f);
    std::memset(tww_vita_mist_counts, 0, sizeof tww_vita_mist_counts);
    g_hiddenDraws = g_tests = g_rays = g_us = 0;
    std::memset(g_names, 0, sizeof g_names);
}
