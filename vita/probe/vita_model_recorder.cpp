// tww-vita 03.85 MODELS ON TWO CORES.
//
// Drawing the models' material packets (J3DMatPacket::draw) is the largest single piece of the
// game thread: ~160 packets, ~17 ms per frame in Outset with CPU PROFILE. Since the lists became
// tokens, a packet is little more than comparing its lists with the copies the worker has and
// writing its matrices, and it depends on no other packet (each starts by resetting the VCD/VAT
// cache). So a thread on the helper cores makes the FIFO bytes of the packets from the end of the
// draw buffer while the game thread draws from the start; when it reaches them it only appends
// them. The order in the FIFO is the same.
//
// record() is J3DMatPacket::draw, J3DShape::drawFast and the matrix loads of J3DShapeMtx.cpp
// written over local state: it reads the game's objects and writes only to its own buffer, while
// the originals go through j3dSys, the shape (shared by every instance of a model) and static
// members. Anything unusual (billboards, bump mapping, indexed matrices, a list not seen before)
// is left to the game thread, which then draws the packet as always.
//
// The textures are loaded by the game thread when it appends the packet: they go through the GX
// API's own state (GXLoadTexObj, the texture scale registers).
//
// The first packets, and one in 256 after them, are drawn both ways and compared byte by byte; a
// difference turns the option off (vita-model-recorder wrong=, and the line that follows).

#include <atomic>
#include <cstring>

#define private public
#define protected public
#include "JSystem/JSystem.h"
#include "JSystem/J3DGraphAnimator/J3DModel.h"
#include "JSystem/J3DGraphAnimator/J3DModelData.h"
#include "JSystem/J3DGraphBase/J3DDrawBuffer.h"
#include "JSystem/J3DGraphBase/J3DGD.h"
#include "JSystem/J3DGraphBase/J3DMaterial.h"
#include "JSystem/J3DGraphBase/J3DMatBlock.h"
#include "JSystem/J3DGraphBase/J3DPacket.h"
#include "JSystem/J3DGraphBase/J3DShape.h"
#include "JSystem/J3DGraphBase/J3DShapeDraw.h"
#include "JSystem/J3DGraphBase/J3DShapeMtx.h"
#include "JSystem/J3DGraphBase/J3DSys.h"
#include "JSystem/J3DGraphBase/J3DTevs.h"
#include "JSystem/J3DGraphBase/J3DTransform.h"
#include "JSystem/J3DGraphBase/J3DVertex.h"
#include "pc/game_hooks/j3d_shape.h"
#undef private
#undef protected

#include "vita_model_recorder.h"

extern "C" int tww_vita_model_recorder = 1; // vita_menu.cpp MODELS ON TWO CORES
extern "C" int tww_vita_all_native, tww_vita_link_native, aurora_vita_skip_matrix_arrays;
extern "C" int tww_vita_cpu_profile;
extern "C" unsigned long long tww_vita_prof_now(void);
extern "C" void tww_vita_prof_packet(void* vtable, unsigned long long us);
// vita_cores.cpp: the helper thread.
extern "C" bool tww_vita_model_helper_start(void (*job)());
extern "C" void tww_vita_model_helper_join();
extern "C" void tww_vita_model_helper_relax(unsigned spins);
extern "C" unsigned tww_vita_model_helper_us();

// packets by the helper, packets left to the game thread by the helper, packets the game thread
// took, buffers, waits, wait us, checked, wrong, [8..15] reasons to leave one
extern "C" unsigned tww_vita_model_recorder_stats[16];
unsigned tww_vita_model_recorder_stats[16];
// packet index, bytes there, bytes recorded, first different byte, then 8 + 8 bytes
extern "C" int tww_vita_overlap_active; // vita_overlap.cpp
extern "C" unsigned tww_vita_model_recorder_wrong[4];
unsigned tww_vita_model_recorder_wrong[4];

namespace {
enum State { Free, Recording, Recorded, Left, Taken, Other };
enum Why { WhyMaterial, WhyShapeList, WhyDrawList, WhyMatrix, WhyNbt, WhyRoom };

constexpr u32 MaxPackets = 1024, ArenaBytes = 768 * 1024, MaxEffects = 96;
struct Entry {
    J3DPacket* packet;
    std::atomic<int> state;
    GXVitaRecord record;
};
Entry s_entries[MaxPackets];
alignas(16) u8 s_arena[ArenaBytes];
GXVitaRecordEffect s_effects[8192];
u32 s_count;
unsigned s_fpscr;

template <class T> const void* vtable_of(const T& object) { return *reinterpret_cast<void* const*>(&object); }
struct Vtables {
    const void *matPacket, *shape, *material, *imm, *multiImm, *concat, *multiConcat;
};
const Vtables& vtables() {
    static const Vtables tables = [] {
        J3DMatPacket packet;
        J3DShape shape;
        J3DMaterial material;
        J3DShapeMtxImm imm(0);
        J3DShapeMtxMultiImm multiImm(0, 0, NULL);
        J3DShapeMtxConcatView concat(0);
        J3DShapeMtxMultiConcatView multiConcat(0, 0, NULL);
        return Vtables{vtable_of(packet), vtable_of(shape), vtable_of(material), vtable_of(imm),
                       vtable_of(multiImm), vtable_of(concat), vtable_of(multiConcat)};
    }();
    return tables;
}
const Vtables* s_tables;
bool s_wrong;

struct Recorder {
    GXVitaRecord& r;
    int why = -1;

    bool leave(int reason) {
        why = reason;
        return false;
    }
    bool room(u32 bytes) const { return r.capacity - r.size >= bytes; }
    void u8_(u8 v) { r.out[r.size++] = v; }
    void u16_(u16 v) {
        u8_(v >> 8);
        u8_(v);
    }
    void u32_(u32 v) {
        u16_(v >> 16);
        u16_(v);
    }
    // GXVitaLoadXfNative
    void xf(u32 address, const f32* floats, u32 count) {
        u8_(0x50);
        u16_(0x003E);
        u16_(address);
        u16_(count);
        memcpy(r.out + r.size, floats, count * 4);
        r.size += count * 4;
    }
    void position(const Mtx m, u32 row) { xf(row << 2, &m[0][0], 12); }
    void normal(const Mtx m, u32 row) {
        const f32 n[9] = {m[0][0], m[0][1], m[0][2], m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2]};
        xf(0x400 + row * 3, n, 9);
    }
    // J3DCurrentMtx::load
    void currentMtx(const J3DCurrentMtx& m) {
        u8_(0x08);
        u8_(0x30);
        u32_(m.getMtxIdxRegA());
        u8_(0x08);
        u8_(0x40);
        u32_(m.getMtxIdxRegB());
        u8_(0x10);
        u16_(1);
        u16_(0x1018);
        u32_(m.getMtxIdxRegA());
        u32_(m.getMtxIdxRegB());
    }
    // J3DLoadArrayBasePtr
    void array(u32 index, const void* data, u32 size) {
        u8_(0x50);
        u16_(0x0010 + index);
        u32_(0);
        u32_((u32)(uintptr_t)data);
        u32_(size);
        u8_(0);
    }
    // J3DShape::loadVtxArray after J3DVertexBuffer::setArray (without bump mapping)
    void vertexArrays(const J3DShape* shape, const J3DModel* model) {
        const J3DVertexBuffer* buffer = const_cast<J3DModel*>(model)->getVertexBuffer();
        J3DVertexData* data = shape->mVertexData;
        const void* pos = buffer->mCurrentVtxPos;
        const void* nrm = buffer->mCurrentVtxNrm;
        const void* col = buffer->mCurrentVtxCol;
        array(0, pos, J3DVtxArraySize(data, pos, data->getVtxPosArray(), data->getVtxNum(),
                                      data->getVtxPosType() == GX_F32 ? 0x0C : 0x06));
        array(1, nrm, J3DVtxArraySize(data, nrm, data->getVtxNrmArray(), data->getNrmNum(),
                                      data->getVtxNrmType() == GX_F32 ? 0x0C : 0x06));
        array(2, col, J3DVtxArraySize(data, col, data->getVtxColorArray(0), data->getColNum(), sizeof(GXColor)));
    }

    struct Pose {
        J3DModel* model;
        const u8* scaleFlags;
        Mtx* drawMtx; // of the current view
        const Mtx* base;
        u32 pipeline;
    };
    // loadNrmMtx of J3DShapeMtxImm / MultiImm / ConcatView / MultiConcatView (without bump mapping)
    void normalOf(const Pose& p, Mtx m, u16 index, u32 row) {
        const u8 flag = index >= p.model->getModelData()->getJointNum() ? 0 : p.scaleFlags[index];
        if (flag == 1) {
            normal(m, row);
        } else {
            Mtx33 inverse;
            J3DPSCalcInverseTranspose(m, inverse);
            xf(0x400 + row * 3, &inverse[0][0], 9);
        }
    }
    // The four pipelines: PNGP, PCPU, NCPU, PNCPU (bit 0: the base matrix for positions, bit 1: for
    // normals).
    void load(const Pose& p, Mtx m, u16 index, u32 slot, u32 normalRow) {
        position(p.pipeline & 1 ? *p.base : m, slot * 3);
        if (p.pipeline & 2)
            normal(*p.base, slot * 3);
        else
            normalOf(p, m, index, normalRow);
    }
    void loadConcat(const Pose& p, u16 use, u32 slot, u32 normalRow) {
        J3DModelData* data = p.model->getModelData();
        const u16 index = data->getDrawMtxIndex(use);
        Mtx* source = data->getDrawMtxFlag(use) ? (Mtx*)p.model->getPaintWeightAnmMtx(0) : (Mtx*)p.model->getPaintAnmMtx(0);
        Mtx m;
        if (p.pipeline != 3)
            MTXConcat(*p.base, source[index], m);
        load(p, m, index, slot, normalRow);
    }
    bool matrices(const Pose& p, const J3DShapeMtx* mtx) {
        const void* table = vtable_of(*mtx);
        const u32 each = 7 + 48 + 7 + 36;
        if (table == s_tables->concat) {
            if (!room(each))
                return leave(WhyRoom);
            loadConcat(p, mtx->mUseMtxIndex, 0, 0);
        } else if (table == s_tables->imm) {
            if (!room(each))
                return leave(WhyRoom);
            load(p, p.drawMtx[mtx->mUseMtxIndex], mtx->mUseMtxIndex, 0, 0);
        } else if (table == s_tables->multiConcat) {
            const auto* multi = static_cast<const J3DShapeMtxMultiConcatView*>(mtx);
            if (!room(each * multi->mUseMtxNum))
                return leave(WhyRoom);
            for (u32 i = 0; i < multi->mUseMtxNum; i++) {
                const u16 use = multi->mUseMtxIndexTable[i];
                if (use != 0xFFFF)
                    loadConcat(p, use, i, i * 3);
            }
        } else if (table == s_tables->multiImm) {
            const auto* multi = static_cast<const J3DShapeMtxMultiImm*>(mtx);
            if (!room(each * multi->mUseMtxNum))
                return leave(WhyRoom);
            for (u32 i = 0; i < multi->mUseMtxNum; i++) {
                const u16 use = multi->mUseMtxIndexTable[i];
                if (use != 0xFFFF)
                    load(p, p.drawMtx[use], use, i, i * 3);
            }
        } else {
            return leave(WhyMatrix);
        }
        return true;
    }

    bool list(const void* data, u32 size, int material, int reason) {
        return GXVitaRecordList(&r, data, size, material) || leave(reason);
    }

    // J3DMatPacket::draw from the material's list on.
    bool packet(J3DMatPacket* mat) {
        const J3DDisplayListObj* object = mat->getDisplayListObj();
        if (object == NULL || !list(object->getDisplayList(0), object->getDisplayListSize(), 1, WhyMaterial))
            return why < 0 ? leave(WhyMaterial) : false;
        J3DShapePacket* p = mat->getShapePacket();
        const J3DShape* shape = p->getShape();
        // loadPreDrawSetting
        const void* vcdVat = shape->mVcdVatCmd;
        if (!list(vcdVat, J3DShape::kVcdVatDLSize, 0, WhyShapeList))
            return false;
        if (!room(64))
            return leave(WhyRoom);
        currentMtx(shape->mCurrentMtx);
        bool envelope = false; // sEnvelopeFlag of the packet before only repeats the load above
        for (; p != NULL; p = (J3DShapePacket*)p->getNextPacket()) {
            object = p->getDisplayListObj();
            if (object != NULL && !list(object->getDisplayList(0), object->getDisplayListSize(), 0, WhyShapeList))
                return false;
            shape = p->getShape();
            if (p->checkFlag(J3DShpFlag_Hidden) || shape == NULL)
                continue;
            // J3DShape::drawFast
            if (vtable_of(*shape) != s_tables->shape)
                return leave(WhyMatrix);
            if (shape->mHasNBT)
                return leave(WhyNbt);
            if (vcdVat != shape->mVcdVatCmd) {
                vcdVat = shape->mVcdVatCmd;
                if (!list(vcdVat, J3DShape::kVcdVatDLSize, 0, WhyShapeList))
                    return false;
            }
            if (!room(256))
                return leave(WhyRoom);
            if (envelope && !shape->mHasPNMTXIdx)
                currentMtx(shape->mCurrentMtx);
            vertexArrays(shape, p->getModel());
            envelope = shape->mHasPNMTXIdx;
            const Pose pose = {p->getModel(), p->mpScaleFlagArray, p->mpDrawMtx[*p->mpCurrentViewNo],
                               p->getBaseMtxPtr(), shape->getPipeline()};
            if (pose.pipeline > 3)
                return leave(WhyMatrix);
            const bool noMtx = shape->checkFlag(J3DShpFlag_NoMtx);
            if (noMtx) {
                position(*pose.base, 0);
                normal(*pose.base, 0);
            }
            for (u32 i = 0; i < shape->getMtxGroupNum(); i++) {
                const J3DShapeMtx* mtx = noMtx ? NULL : shape->getShapeMtx(i);
                if (mtx != NULL && !matrices(pose, mtx))
                    return false;
                const J3DShapeDraw* draw = shape->getShapeDraw(i);
                if (draw != NULL && !list(draw->getDisplayList(), draw->getDisplayListSize(), 0, WhyDrawList))
                    return false;
            }
        }
        return true;
    }
};

// The helper: from the last packet back, until the game thread's side is reached.
void helper_job() {
#if defined(__arm__)
    __asm__ volatile("vmsr fpscr, %0" : : "r"(s_fpscr)); // the same rounding and denormals
#endif
    u32 used = 0, effects = 0;
    for (u32 i = s_count; i-- > 0;) {
        Entry& e = s_entries[i];
        int expected = Free;
        if (!e.state.compare_exchange_strong(expected, Recording, std::memory_order_acq_rel)) {
            if (expected == Taken)
                break;
            continue;
        }
        const u32 effectRoom = 8192 - effects;
        e.record = {s_arena + used, 0, ArenaBytes - used, s_effects + effects, 0,
                    effectRoom < MaxEffects ? effectRoom : MaxEffects, 0};
        Recorder recorder{e.record};
        if (recorder.packet(static_cast<J3DMatPacket*>(e.packet))) {
            used += (e.record.size + 15) & ~15u;
            effects += e.record.effectCount;
            if (used > ArenaBytes)
                used = ArenaBytes;
            e.state.store(Recorded, std::memory_order_release);
        } else {
            ++tww_vita_model_recorder_stats[8 + (recorder.why & 7)];
            e.state.store(Left, std::memory_order_release);
        }
    }
}

// Everything J3DMatPacket::draw does besides the recorded bytes.
void append(J3DMatPacket* packet, const GXVitaRecord& record) {
    j3dSys.setTexture(packet->mpTexture);
    j3dSys.setMatPacket(packet);
    J3DMaterial* material = packet->mpMaterial;
    j3dSys.setMaterialMode(material->mMaterialMode);
    packet->loadTexture(material->mTevBlock);
    GXVitaRecordFlush();
    GXVitaRecordSplice(&record);
    if (vtable_of(*material) == s_tables->material)
        loadNBTScale(*material->mTexGenBlock->getNBTScale());
    const J3DShape* last = NULL;
    for (J3DShapePacket* p = packet->getShapePacket(); p != NULL; p = (J3DShapePacket*)p->getNextPacket()) {
        if (!p->checkFlag(J3DShpFlag_Hidden) && p->getShape() != NULL) {
            p->prepareDraw();
            last = p->getShape();
        }
    }
    if (last != NULL) { // setArrayAndBindPipeline
        J3DShapeMtx::setCurrentPipeline(last->getPipeline());
        j3dSys.setModelDrawMtx(last->mDrawMtx[*last->mCurrentViewNo]);
        j3dSys.setModelNrmMtx(last->mNrmMtx[*last->mCurrentViewNo]);
        J3DShapeMtx::sCurrentScaleFlag = last->mScaleFlagArray;
        J3DShapeMtx::sNBTFlag = last->mHasNBT;
        J3DShape::sEnvelopeFlag = last->mHasPNMTXIdx;
    }
    J3DShape::resetVcdVatCache();
}

void check(u32 index, J3DMatPacket* packet, const GXVitaRecord& record) {
    // The textures first: loaded again by draw(), they leave only their tokens in front.
    j3dSys.setTexture(packet->mpTexture);
    packet->loadTexture(packet->mpMaterial->mTevBlock);
    GXVitaRecordFlush();
    J3DShape::sEnvelopeFlag = 0;
    unsigned mark[2], where[3];
    GXVitaRecordMark(mark);
    packet->draw();
    const int same = GXVitaRecordCompare(&record, mark, where);
    if (same < 0)
        return;
    ++tww_vita_model_recorder_stats[6];
    if (same == 0) {
        if (tww_vita_model_recorder_stats[7]++ == 0) {
            tww_vita_model_recorder_wrong[0] = index;
            for (int i = 0; i < 3; i++)
                tww_vita_model_recorder_wrong[1 + i] = where[i];
        }
        // With the actors beside the painter the packet may just have changed between its two
        // drawings (03.94 log: 1 of 5534).
        s_wrong = !tww_vita_overlap_active; // off until the next start; the menu option (which is saved) stays
    }
}
} // namespace

bool tww_vita_draw_recorded(J3DPacket** buffer, u32 size, bool tail) {
    if (s_wrong || !tww_vita_all_native || !tww_vita_link_native || !aurora_vita_skip_matrix_arrays ||
        j3dSys.checkFlag(J3DSysFlag_UNK2) || !GXVitaRecordReady())
        return false;
    static bool active = false; // a packet that draws a buffer of its own inside this one
    if (active)
        return false;
    s_tables = &vtables();
    u32 count = 0, models = 0;
    for (u32 b = 0; b < size; b++) {
        for (J3DPacket* p = buffer[tail ? size - 1 - b : b]; p != NULL; p = p->getNextPacket()) {
            if (count == MaxPackets)
                return false;
            const bool model = vtable_of(*p) == s_tables->matPacket;
            models += model;
            s_entries[count].packet = p;
            s_entries[count++].state.store(model ? Free : Other, std::memory_order_relaxed);
        }
    }
    if (models < 4)
        return false;
    s_count = count;
#if defined(__arm__)
    __asm__ volatile("vmrs %0, fpscr" : "=r"(s_fpscr));
#endif
    if (!tww_vita_model_helper_start(helper_job))
        return false;
    active = true;
    unsigned* stats = tww_vita_model_recorder_stats;
    ++stats[3];
    static u32 turn = 0;
    for (u32 i = 0; i < count; i++) {
        Entry& e = s_entries[i];
        const unsigned long long t = tww_vita_cpu_profile ? tww_vita_prof_now() : 0;
        int state = Free;
        if (e.state.compare_exchange_strong(state, Taken, std::memory_order_acq_rel)) {
            ++stats[2];
            e.packet->draw();
        } else if (state == Other) {
            e.packet->draw();
        } else {
            if (state == Recording) {
                const unsigned long long start = tww_vita_prof_now();
                for (unsigned spins = 0; (state = e.state.load(std::memory_order_acquire)) == Recording; ++spins)
                    tww_vita_model_helper_relax(spins);
                ++stats[4];
                stats[5] += (unsigned)(tww_vita_prof_now() - start);
            }
            J3DMatPacket* packet = static_cast<J3DMatPacket*>(e.packet);
            if (state != Recorded || s_wrong) {
                ++stats[1];
                packet->draw();
            } else {
                ++stats[0];
                if (stats[6] < 4096 || (++turn & 255) == 0)
                    check(i, packet, e.record);
                else
                    append(packet, e.record);
            }
        }
        if (tww_vita_cpu_profile)
            tww_vita_prof_packet(const_cast<void*>(vtable_of(*e.packet)), tww_vita_prof_now() - t);
    }
    tww_vita_model_helper_join();
    active = false;
    return true;
}
