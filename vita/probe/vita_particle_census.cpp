// 03.95 PARTICLE CENSUS: how much of the screen each particle effect covers, to know what the GPU
// is given when many are up at once (cutting grass with a round attack: frames of 150-200 ms).
// Every particle quad passes here with its corners in view space; its area on the screen, in whole
// screens, is added to its emitter's id (dPa_name) for this frame. The log has the averages and the
// frame with the most of them.

#include <cstdio>
#include <cstring>

extern "C" void GXGetProjectionv(float* p);

// 03.98 CUT GRASS LEAVES (vita_menu.cpp): 0 HIDDEN, 1 TINY (an eighth of the size), 2 LIMITED, 3 FULL.
// The leaves of a round attack in the grass cover 9 to 13 screens in one frame, one over another, and
// take 150-250 ms. Hiding only the ones over a tenth of the screen (03.97) was not enough: most are
// a hundredth each, and there are 900. LIMITED also makes all of them smaller when together they
// would cover more than kLeafScreens, by what the frame before had: with few leaves nothing changes.
extern "C" int tww_vita_cut_grass_leaves = 3; // 03.99: FULL by default, LIGHT QUADS makes it cheap enough
constexpr float kNearLeaf = 0.10f, kLeafScreens = 1.0f;

namespace {
struct Effect { unsigned short id; unsigned quads; float screens, nearest; };
constexpr int kEffects = 48;
Effect g_frame[kEffects], g_peak[kEffects];
int g_frameCount, g_peakCount;
unsigned g_frameQuads, g_peakQuads, g_quads;
float g_frameScreens, g_peakScreens, g_screens;
float g_proj[7];
Effect* g_current;
bool g_leaves;
unsigned g_hidden;
float g_hiddenScreens;
float g_leafWanted, g_leafDrawn, g_leafSize = 1.0f, g_leafSmallest = 1.0f; // this frame's screens; the size and its lowest
}
#include <cmath>

extern "C" void tww_vita_census_emitter(unsigned id)
{
    // ID_IT_JN_O_KUSA_KEN / RUN, their scene versions, and the round attack's.
    g_leaves = id == 0x03DA || id == 0x03DB || id == 0x805D || id == 0x805E || id == 0x0021 || id == 0x0024;
    GXGetProjectionv(g_proj);
    g_current = nullptr;
    if (g_proj[0] != 0.0f) // the 2D ones
        return;
    for (int i = 0; i < g_frameCount; ++i)
        if (g_frame[i].id == id) {
            g_current = &g_frame[i];
            return;
        }
    if (g_frameCount < kEffects) {
        g_current = &g_frame[g_frameCount++];
        *g_current = Effect{static_cast<unsigned short>(id), 0, 0.0f, 1.0e9f};
    }
}

static float quad_screens(Effect* e, const float* q);

// q: four corners of x, y, z, s, t; m takes them to view space. Returns the size to draw it at.
extern "C" float tww_vita_census_quad(const float* q, const float m[3][4])
{
    Effect* e = g_current;
    if (!e)
        return 1.0f;
    float v[20];
    for (int i = 0; i < 20; i += 5)
        for (int k = 0; k < 3; ++k)
            v[i + k] = m[k][0] * q[i] + m[k][1] * q[i + 1] + m[k][2] * q[i + 2] + m[k][3];
    const float screens = quad_screens(e, v);
    float size = 1.0f;
    if (g_leaves && tww_vita_cut_grass_leaves < 3) {
        bool hide = tww_vita_cut_grass_leaves == 0;
        if (tww_vita_cut_grass_leaves == 1)
            size = 0.125f;
        else if (!hide) {
            hide = screens > kNearLeaf;
            if (!hide) {
                g_leafWanted += screens;
                size = g_leafSize;
                // The first frame of an attack has nothing before it to go by.
                hide = g_leafDrawn > 2.0f * kLeafScreens;
            }
        }
        if (hide) {
            ++g_hidden;
            g_hiddenScreens += screens;
            return 0.0f;
        }
        g_leafDrawn += screens * size * size;
    }
    e->screens += screens * size * size;
    return size;
}

static float quad_screens(Effect* e, const float* q)
{
    ++e->quads;
    float x[4], y[4], low[2] = {1.0e9f, 1.0e9f}, high[2] = {-1.0e9f, -1.0e9f};
    for (int i = 0; i < 4; ++i) {
        const float z = q[i * 5 + 2] < -1.0f ? q[i * 5 + 2] : -1.0f;
        if (-z < e->nearest)
            e->nearest = -z;
        const float w = -1.0f / z;
        x[i] = (g_proj[1] * q[i * 5] + g_proj[2] * z) * w;
        y[i] = (g_proj[3] * q[i * 5 + 1] + g_proj[4] * z) * w;
        low[0] = x[i] < low[0] ? x[i] : low[0];
        high[0] = x[i] > high[0] ? x[i] : high[0];
        low[1] = y[i] < low[1] ? y[i] : low[1];
        high[1] = y[i] > high[1] ? y[i] : high[1];
    }
    float area = ((x[2] - x[0]) * (y[3] - y[1]) - (x[3] - x[1]) * (y[2] - y[0])) * 0.5f;
    if (area < 0.0f)
        area = -area;
    // The part inside the screen, by the bounding box's.
    const float w = high[0] - low[0], h = high[1] - low[1];
    const float cw = (high[0] < 1.0f ? high[0] : 1.0f) - (low[0] > -1.0f ? low[0] : -1.0f);
    const float ch = (high[1] < 1.0f ? high[1] : 1.0f) - (low[1] > -1.0f ? low[1] : -1.0f);
    if (w <= 0.0f || h <= 0.0f || cw <= 0.0f || ch <= 0.0f)
        return 0.0f;
    return area * (cw / w) * (ch / h) * 0.25f; // the screen is 2 x 2
}

// Every frame, once the painter has finished.
extern "C" void tww_vita_census_frame()
{
    float screens = 0.0f;
    unsigned quads = 0;
    for (int i = 0; i < g_frameCount; ++i) {
        screens += g_frame[i].screens;
        quads += g_frame[i].quads;
    }
    g_screens += screens;
    g_quads += quads;
    if (screens > g_peakScreens) {
        g_peakScreens = screens;
        g_peakQuads = quads;
        g_peakCount = g_frameCount;
        std::memcpy(g_peak, g_frame, sizeof(Effect) * g_frameCount);
    }
    g_frameCount = 0;
    g_current = nullptr;
    g_leafSize = g_leafWanted > kLeafScreens ? std::sqrt(kLeafScreens / g_leafWanted) : 1.0f;
    if (g_leafSize < g_leafSmallest)
        g_leafSmallest = g_leafSize;
    g_leafWanted = g_leafDrawn = 0.0f;
}

// vita-particle-census: leaves hidden and their screens (x100, both of the whole
// window), quads and screens (x100) per frame; of the peak frame, the same and its effects, id:quads:screens x100:distance of the nearest corner.
extern "C" void tww_vita_census_report(int fd, unsigned frames, void (*log)(int, const char*, ...))
{
    char line[420];
    const unsigned f = frames ? frames : 1;
    int n = std::snprintf(line, sizeof line, "vita-particle-census leaves=%d smallest_x100=%u hidden=%u hidden_screens_x100=%u quads=%u screens_x100=%u peak_quads=%u peak_screens_x100=%u", tww_vita_cut_grass_leaves,
                          unsigned(g_leafSmallest * 100.0f), g_hidden,
                          unsigned(g_hiddenScreens * 100.0f), g_quads / f,
                          unsigned(g_screens * 100.0f / f), g_peakQuads, unsigned(g_peakScreens * 100.0f));
    for (int k = 0; k < 8; ++k) {
        Effect* best = nullptr;
        for (int i = 0; i < g_peakCount; ++i)
            if (g_peak[i].quads && (!best || g_peak[i].screens > best->screens))
                best = &g_peak[i];
        if (!best)
            break;
        n += std::snprintf(line + n, sizeof line - n, " %04x:%u:%u:%u", best->id, best->quads, unsigned(best->screens * 100.0f),
                           best->nearest < 1.0e8f ? unsigned(best->nearest) : 0u);
        best->quads = 0;
    }
    log(fd, "%s\n", line);
    g_hidden = 0;
    g_leafSmallest = 1.0f;
    g_hiddenScreens = 0.0f;
    g_peakCount = 0;
    g_peakQuads = g_quads = 0;
    g_peakScreens = g_screens = 0.0f;
}
