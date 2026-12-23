// 04.07 PICTO BOX PHOTOS: dSnap_Obj::draw on the CPU. Every registered object's cylinder or ball is
// drawn with its number over a copy of the scene's depth, as the GameCube draws them in the EFB's
// alpha (GX_LEQUAL, depth written, back faces culled). No game or SDK header: tests build it alone.
#pragma once
#include <cstdint>
#include <cmath>

namespace snap {
struct V4 { float x, y, z, w; };

struct Target {
    int left, top, width, height; // logical EFB pixels
    float *depth;                 // 0 near .. 1 far, one per pixel
    uint8_t *id;                  // 0x3F: nobody
    float vx, vy, vw, vh, vn, vf; // viewport
};

inline V4 to_clip(const float m[3][4], const float p[4][4], float x, float y, float z)
{
    const float e[4] = {m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3], m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3],
                        m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3], 1.f};
    float c[4];
    for (int r = 0; r < 4; ++r)
        c[r] = p[r][0] * e[0] + p[r][1] * e[1] + p[r][2] * e[2] + p[r][3] * e[3];
    return {c[0], c[1], c[2], c[3]};
}

// A triangle after clipping: x, y in pixels, z as the depth buffer has it.
inline void fill(Target &t, const float (*v)[3], int number)
{
    // cM3d_VectorProduct2d of the projected corners is positive on the front faces (CalcArea2D).
    const float area = (v[1][0] - v[0][0]) * (v[2][1] - v[0][1]) - (v[1][1] - v[0][1]) * (v[2][0] - v[0][0]);
    if (!(area > 0.f))
        return;
    float x0 = std::fmin(v[0][0], std::fmin(v[1][0], v[2][0])), x1 = std::fmax(v[0][0], std::fmax(v[1][0], v[2][0]));
    float y0 = std::fmin(v[0][1], std::fmin(v[1][1], v[2][1])), y1 = std::fmax(v[0][1], std::fmax(v[1][1], v[2][1]));
    x0 = std::fmax(x0, float(t.left));
    y0 = std::fmax(y0, float(t.top));
    x1 = std::fmin(x1, float(t.left + t.width));
    y1 = std::fmin(y1, float(t.top + t.height));
    if (x0 >= x1 || y0 >= y1)
        return;
    const float inv = 1.f / area;
    for (int y = int(y0); y < int(std::ceil(y1)); ++y)
        for (int x = int(x0); x < int(std::ceil(x1)); ++x) {
            const float px = float(x) + 0.5f, py = float(y) + 0.5f;
            const float a = ((v[1][0] - px) * (v[2][1] - py) - (v[1][1] - py) * (v[2][0] - px)) * inv;
            const float b = ((v[2][0] - px) * (v[0][1] - py) - (v[2][1] - py) * (v[0][0] - px)) * inv;
            const float c = 1.f - a - b;
            if (a < 0.f || b < 0.f || c < 0.f)
                continue;
            const float z = a * v[0][2] + b * v[1][2] + c * v[2][2];
            const int at = (y - t.top) * t.width + (x - t.left);
            if (at < 0 || at >= t.width * t.height || z > t.depth[at])
                continue;
            t.depth[at] = z;
            t.id[at] = uint8_t(number);
        }
}

inline void triangle(Target &t, const V4 *in, int number)
{
    // Clip against the near plane (z = -w), where w is also positive.
    V4 poly[4];
    int n = 0;
    for (int i = 0; i < 3; ++i) {
        const V4 &a = in[i], &b = in[(i + 1) % 3];
        const float da = a.z + a.w, db = b.z + b.w;
        if (da >= 0.f)
            poly[n++] = a;
        if ((da >= 0.f) != (db >= 0.f)) {
            const float k = da / (da - db);
            poly[n++] = {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, a.w + (b.w - a.w) * k};
        }
    }
    if (n < 3)
        return;
    float s[4][3];
    for (int i = 0; i < n; ++i) {
        const float w = poly[i].w;
        if (!(w > 1e-6f))
            return;
        s[i][0] = t.vx + (poly[i].x / w + 1.f) * 0.5f * t.vw;
        s[i][1] = t.vy + (1.f - poly[i].y / w) * 0.5f * t.vh;
        s[i][2] = t.vf + poly[i].z / w * (t.vf - t.vn); // GX: z/w is -1 near, 0 far
    }
    for (int i = 1; i + 1 < n; ++i) {
        const float tri[3][3] = {{s[0][0], s[0][1], s[0][2]}, {s[i][0], s[i][1], s[i][2]}, {s[i + 1][0], s[i + 1][1], s[i + 1][2]}};
        fill(t, tri, number);
    }
}

inline void draw(Target &t, const float model[3][4], const float proj[4][4], const float (*tri)[3][3], int triangles, int number)
{
    for (int i = 0; i < triangles; ++i) {
        V4 c[3];
        for (int k = 0; k < 3; ++k)
            c[k] = to_clip(model, proj, tri[i][k][0], tri[i][k][1], tri[i][k][2]);
        triangle(t, c, number);
    }
}
} // namespace snap
