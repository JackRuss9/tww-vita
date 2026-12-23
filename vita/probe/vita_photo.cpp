// 04.06 PICTO BOX PHOTOS: the picture and the subject of a photo, read back from the GPU.
//
// The GameCube's GXCopyTex leaves the photo in main memory, where encode_s3tc compresses it, and
// dSnap_packet::Judge peeks the EFB's alpha, where every registered object has just been drawn with
// its own number, to know who is in the picture. Here both are EFB copies that stay on the GPU: they
// are read once, after the frame that made them (tww_vita_photo_frame_end). As the desktop's
// native/src/pc/game_hooks/pc_capture.cpp. OFF: a grey photo with nobody in it, as before.
#include "pc/game_hooks.h"
#include "pc_internal.h"
#include "d/d_com_inf_game.h"
#include "d/d_snap.h"
#include <dolphin/gx.h>
#include <psp2/kernel/processmgr.h>
#include <algorithm>
#include <cstdio>
#include <cstring>

extern "C" int aurora_vita_read_copy(const void *dest, void (*use)(const uint8_t *, uint32_t, uint32_t, void *), void *arg);
extern "C" {
int tww_vita_picto_photos = 1; // vita_menu.cpp PICTO BOX PHOTOS
}

namespace {
struct Capture {
    int state; // 0 none, 1 asked, 2 in dest
    void *dest;
    u32 width, height;
    int format;
} g_capture;

alignas(32) u8 g_peekKey[32]; // names the copy of the shutter's area
void (*g_peekDone)();
u16 g_peekLeft, g_peekTop, g_peekWidth, g_peekHeight;
const uint8_t *g_peek; // while g_peekDone runs
uint32_t g_peekSrcWidth, g_peekSrcHeight;
unsigned g_lumaMin, g_lumaMax;

// GX's tiled layout, as encode_s3tc reads it: I8 in 8x4 tiles, RGB565 in 4x4 (host u16). rgba null: grey.
void write_photo(const uint8_t *rgba, uint32_t sw, uint32_t sh, void *)
{
    uint8_t *out = static_cast<uint8_t *>(g_capture.dest);
    const u32 w = g_capture.width, h = g_capture.height;
    g_lumaMin = 255;
    g_lumaMax = 0;
    for (u32 y = 0; y < h; ++y)
        for (u32 x = 0; x < w; ++x) {
            uint32_t c[3] = {128, 128, 128};
            if (rgba) {
                const uint32_t x0 = x * sw / w, x1 = std::max(x0 + 1, (x + 1) * sw / w);
                const uint32_t y0 = y * sh / h, y1 = std::max(y0 + 1, (y + 1) * sh / h);
                uint32_t sum[3] = {};
                for (uint32_t sy = y0; sy < y1; ++sy)
                    for (uint32_t sx = x0; sx < x1; ++sx)
                        for (int k = 0; k < 3; ++k)
                            sum[k] += rgba[(size_t(sy) * sw + sx) * 4 + k];
                const uint32_t n = (x1 - x0) * (y1 - y0);
                for (int k = 0; k < 3; ++k)
                    c[k] = (sum[k] + n / 2) / n;
            }
            const unsigned luma = (c[0] * 30 + c[1] * 59 + c[2] * 11) / 100;
            g_lumaMin = std::min(g_lumaMin, luma);
            g_lumaMax = std::max(g_lumaMax, luma);
            if (g_capture.format == GX_TF_I8) {
                // The copy is already the luma, 16..235, which encode_s3tc asserts.
                out[(size_t(y / 4) * (w / 8) + x / 8) * 32 + (y % 4) * 8 + x % 8] = uint8_t(std::clamp<uint32_t>(c[0], 16, 235));
            } else {
                const u16 texel = u16((c[0] & 0xF8) << 8 | (c[1] & 0xFC) << 3 | c[2] >> 3);
                std::memcpy(out + (size_t(y / 4) * (w / 4) + x / 4) * 32 + (y % 4) * 8 + (x % 4) * 2, &texel, sizeof texel);
            }
        }
}

void run_peek(const uint8_t *rgba, uint32_t w, uint32_t h, void *done)
{
    g_peek = rgba;
    g_peekSrcWidth = w;
    g_peekSrcHeight = h;
    reinterpret_cast<void (*)()>(done)();
    g_peek = nullptr;
}
} // namespace

bool pc_gph_capture_ready(void *dest, u32 width, u32 height, int format)
{
    if (dest == nullptr || (format != GX_TF_I8 && format != GX_TF_RGB565))
        return true;
    if (g_capture.state == 2 && g_capture.dest == dest) {
        g_capture.state = 0;
        return true;
    }
    g_capture = {1, dest, width, height, format};
    if (!tww_vita_picto_photos) {
        write_photo(nullptr, 0, 0, nullptr);
        g_capture.state = 0;
        return true;
    }
    return false; // tww_vita_photo_frame_end reads it; the next frame goes on
}

void pc_efb_peek_request(u16 left, u16 top, u16 width, u16 height, void (*done)())
{
    if (!tww_vita_picto_photos) {
        if (done)
            done();
        return;
    }
    g_peekLeft = left;
    g_peekTop = top;
    g_peekWidth = width;
    g_peekHeight = height;
    g_peekDone = done;
    GXSetCopyFilter(GX_FALSE, nullptr, GX_FALSE, nullptr); // numbers, not colours: no mixing of rows
    GXSetTexCopySrc(left, top, width, height);
    GXSetTexCopyDst(width, height, GX_TF_RGBA8, GX_FALSE);
    GXCopyTex(g_peekKey, GX_FALSE);
    GXPixModeSync();
}

u32 pc_efb_peek_argb(u16 x, u16 y)
{
    if (!g_peek || x < g_peekLeft || y < g_peekTop || x >= g_peekLeft + g_peekWidth || y >= g_peekTop + g_peekHeight)
        return 0xFFFFFFFF;
    const uint32_t sx = (uint32_t(x - g_peekLeft) * 2 + 1) * g_peekSrcWidth / (2u * g_peekWidth);
    const uint32_t sy = (uint32_t(y - g_peekTop) * 2 + 1) * g_peekSrcHeight / (2u * g_peekHeight);
    const uint8_t *p = g_peek + (size_t(sy) * g_peekSrcWidth + sx) * 4;
    return u32(p[3]) << 24 | u32(p[0]) << 16 | u32(p[1]) << 8 | p[2];
}

void pc_snap_judged(int count, const dSnap_RegistObjElm *table, int result)
{
    char line[400];
    int len = 0, seen = 0;
    line[0] = '\0';
    for (int i = 0; i < count; ++i) {
        const dSnap_Obj &obj = table[i].m_obj;
        if (obj.mCapturedPixels == 0)
            continue;
        ++seen;
        if (len < int(sizeof line) - 40)
            len += std::snprintf(line + len, sizeof line - len, " %02x:%d/%.2f", int(obj.mPhotoNo), int(obj.mCapturedPixels), double(obj.mCapturedRatio));
    }
    pc::writef(2, "vita-photo judged registered=%d seen=%d result=%d readback=%d src=%ux%u photo:pixels/ratio%s\n", count, seen, result,
               g_peek != nullptr, unsigned(g_peekSrcWidth), unsigned(g_peekSrcHeight), line);
}

extern "C" void tww_vita_photo_frame_end()
{
    if (g_capture.state != 1 && !g_peekDone)
        return;
    const uint64_t start = sceKernelGetProcessTimeWide();
    if (g_capture.state == 1) {
        const int failed = aurora_vita_read_copy(g_capture.dest, write_photo, nullptr);
        if (failed)
            write_photo(nullptr, 0, 0, nullptr);
        g_capture.state = 2;
        pc::writef(2, "vita-photo picture %ux%u format=%d failed=%d luma=%u..%u\n", unsigned(g_capture.width), unsigned(g_capture.height),
                   g_capture.format, failed, g_lumaMin, g_lumaMax);
    }
    if (g_peekDone) {
        void (*done)() = g_peekDone;
        g_peekDone = nullptr;
        const int failed = aurora_vita_read_copy(g_peekKey, run_peek, reinterpret_cast<void *>(done));
        if (failed) {
            pc::writef(2, "vita-photo peek failed=%d\n", failed);
            done();
        }
    }
    pc::writef(2, "vita-photo readback_us=%u\n", unsigned(sceKernelGetProcessTimeWide() - start));
}
