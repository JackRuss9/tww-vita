// 04.10 SAVE STATE: D-pad up + R saves, D-pad down + L loads.
//
// Not a copy of the machine's memory (the game is native: pointers, GPU objects and nine threads), but the
// whole of the game's progress and the place Link is in: dSv_info_c (the saved game, the current area's
// switches, chests and beaten enemies, the rooms' zones and the temporary events), the stage, the room and
// the position of Link and the boat. Loading goes back there through the game's own scene change, with the
// start point the Song of Passing uses (-3), so enemies in the middle of a fight start again.
// ux0:data/tww/state.bin, kept between starts; the previous one stays as state.bak.
#include "SSystem/SComponent/c_counter.h"
#include "d/actor/d_a_player_main.h"
#include "d/actor/d_a_ship.h"
#include "d/d_com_inf_game.h"
#include "d/d_meter.h"
#include "d/d_stage.h"
#include "f_op/f_op_actor_mng.h"
#include "pc_internal.h"
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <cstring>

extern "C" void tww_vita_menu_message(const char* text); // vita_menu.cpp

namespace {
constexpr char kState[] = "ux0:data/tww/state.bin";
constexpr char kStateNew[] = "ux0:data/tww/state.tmp";
constexpr char kStateOld[] = "ux0:data/tww/state.bak";
constexpr u32 kMagic = 0x54535753; // SWST
constexpr u32 kVersion = 1;
constexpr uint64_t kPatienceUs = 700 * 1000;

struct State {
    u32 magic, version, size, check;
    char stage[16];
    s8 room, layer;
    s8 zones[64];
    u32 lastMode;
    s32 raftRoom, raftId; // the submarine or raft Link came in by (its exit asks for them)
    f32 raftPos[3];
    alignas(8) u8 info[sizeof(dSv_info_c)];
};
State g_state;          // the file's contents, or what is about to be written
bool g_apply = false;   // a load waits for the new scene
volatile int g_request; // 1 save, 2 load (set on the pad read, same thread as the game's frame)
uint64_t g_requestedAt = 0;

u32 checksum(const State& s)
{
    u32 h = 2166136261u;
    const u8* p = reinterpret_cast<const u8*>(&s) + 16;
    for (size_t i = 0; i < sizeof s - 16; ++i)
        h = (h ^ p[i]) * 16777619u;
    return h;
}

bool write_state()
{
    const SceUID f = sceIoOpen(kStateNew, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (f < 0)
        return false;
    const bool written = sceIoWrite(f, &g_state, sizeof g_state) == int(sizeof g_state);
    if (sceIoClose(f) < 0 || !written)
        return false;
    sceIoRemove(kStateOld);
    sceIoRename(kState, kStateOld);
    if (sceIoRename(kStateNew, kState) >= 0)
        return true;
    sceIoRename(kStateOld, kState);
    return false;
}

// 1 read, 0 there is none, -1 not valid.
int read_state()
{
    const SceUID f = sceIoOpen(kState, SCE_O_RDONLY, 0);
    if (f < 0)
        return 0;
    std::memset(&g_state, 0, sizeof g_state);
    const int n = sceIoRead(f, &g_state, sizeof g_state);
    sceIoClose(f);
    if (n != int(sizeof g_state) || g_state.magic != kMagic || g_state.version != kVersion ||
        g_state.size != sizeof g_state || g_state.check != checksum(g_state) || g_state.room < 0 || g_state.room >= 64)
        return -1;
    g_state.stage[sizeof g_state.stage - 1] = '\0';
    return 1;
}

// Why the game cannot be saved or left right now; null when it can.
const char* busy(daPy_lk_c* link)
{
    if (link == nullptr || dComIfGp_isEnableNextStage() || g_apply)
        return "loading";
    if (std::strcmp(dComIfGp_getStartStageName(), "sea_T") == 0 || std::strcmp(dComIfGp_getStartStageName(), "Name") == 0)
        return "title";
    if (dComIfGp_event_runCheck() || dMenu_flag())
        return "event";
    if (dComIfGs_getLife() == 0)
        return "dead";
    if (dComIfGp_getMiniGameType() != 0)
        return "minigame";
    return nullptr;
}

void save_state(daPy_lk_c* link)
{
    const s8 room = fopAcM_GetRoomNo(link);
    if (room < 0 || room >= 64) {
        tww_vita_menu_message("CANNOT SAVE HERE");
        pc::writef(2, "vita-state save refused room=%d\n", room);
        return;
    }
    const uint64_t t0 = sceKernelGetProcessTimeWide();
    std::memset(&g_state, 0, sizeof g_state);
    g_state.magic = kMagic;
    g_state.version = kVersion;
    g_state.size = sizeof g_state;
    std::strncpy(g_state.stage, dComIfGp_getStartStageName(), sizeof g_state.stage - 1);
    g_state.room = room;
    g_state.layer = dComIfGp_getStartStageLayer();
    for (int i = 0; i < 64; ++i)
        g_state.zones[i] = s8(dStage_roomControl_c::getZoneNo(i));
    // What dComIfGp_setNextStage keeps of Link between scenes.
    u32 mode = link->checkEquipDragonShield() ? 0x8000u : 0u;
    mode |= u32(link->checkTinkleShield()) << 16;
    if (link->checkNoResetFlg1(daPy_lk_c::daPyFlg1_SOUP_POWER_UP))
        mode |= 0x4000u;
    g_state.lastMode = mode;
    g_state.raftRoom = dComIfGp_getIkadaShipBeforeRoomId();
    g_state.raftId = dComIfGp_getIkadaShipId();
    cXyz raft;
    dComIfGp_getIkadaShipBeforePos(&raft);
    g_state.raftPos[0] = raft.x;
    g_state.raftPos[1] = raft.y;
    g_state.raftPos[2] = raft.z;

    std::memcpy(g_state.info, static_cast<const void*>(&g_dComIfG_gameInfo.save), sizeof g_state.info);
    auto& info = *reinterpret_cast<dSv_info_c*>(g_state.info);
    // The current area's switches go into the saved game, as when the scene ends.
    const int table = dStage_stagInfo_GetSaveTbl(dComIfGp_getStageStagInfo());
    if (table >= 0 && table < dSv_save_c::STAGE_MAX)
        info.getSavedata().putSave(table, info.getMemory());
    // As the Song of Passing (d_a_player_tact.inc).
    fopAc_ac_c* ship = dComIfGp_getShipActor();
    const fopAc_ac_c* from = ship ? ship : link;
    info.getTurnRestart().set(link->current.pos, link->shape_angle.y, room, link->getDayNightParamData(), from->current.pos,
                              from->shape_angle.y, ship != nullptr);
    info.getRestart().setRoomParam(0);
    g_state.check = checksum(g_state);
    const bool ok = write_state();
    tww_vita_menu_message(ok ? "STATE SAVED" : "STATE NOT SAVED");
    pc::writef(2, "vita-state save ok=%d stage=%s room=%d layer=%d pos=%.0f/%.0f/%.0f ship=%d ride=%d us=%u\n", ok, g_state.stage,
               room, g_state.layer, link->current.pos.x, link->current.pos.y, link->current.pos.z, ship != nullptr,
               dComIfGp_checkPlayerStatus0(0, daPyStts0_SHIP_RIDE_e) != 0, unsigned(sceKernelGetProcessTimeWide() - t0));
}

void load_state()
{
    const int read = read_state();
    if (read <= 0) {
        tww_vita_menu_message(read == 0 ? "NO SAVED STATE" : "SAVED STATE NOT VALID");
        pc::writef(2, "vita-state load read=%d\n", read);
        return;
    }
    dComIfG_TimerDeleteRequest(3);
    dComIfGp_setNextStage(g_state.stage, -3, g_state.room, g_state.layer, 0.0f, 0, FALSE);
    g_apply = true;
    tww_vita_menu_message("LOADING STATE");
    pc::writef(2, "vita-state load stage=%s room=%d layer=%d\n", g_state.stage, g_state.room, g_state.layer);
}
} // namespace

extern "C" void tww_vita_state_request(int what)
{
    g_request = what;
    g_requestedAt = sceKernelGetProcessTimeWide();
}

// Each frame of a play scene (d_kankyo.cpp vita_cheats, game thread).
extern "C" void tww_vita_state_frame()
{
    const int request = g_request;
    if (request == 0)
        return;
    daPy_lk_c* link = daPy_getPlayerLinkActorClass();
    if (const char* why = busy(link)) {
        // A moment later it may be possible (a door closing, a menu going away).
        if (sceKernelGetProcessTimeWide() - g_requestedAt < kPatienceUs)
            return;
        g_request = 0;
        tww_vita_menu_message("NOT POSSIBLE NOW");
        pc::writef(2, "vita-state %s refused: %s\n", request == 1 ? "save" : "load", why);
        return;
    }
    g_request = 0;
    if (request == 1)
        save_state(link);
    else
        load_state();
}

// The new play scene, before it reads anything (d_s_play.cpp phase_0): the old one has just put its area's
// switches in the saved game, and is gone.
extern "C" void tww_vita_state_apply()
{
    if (!g_apply)
        return;
    g_apply = false;
    if (std::strcmp(dComIfGp_getNextStageName(), g_state.stage) != 0) {
        pc::writef(2, "vita-state dropped: next stage %s\n", dComIfGp_getNextStageName()); // back to the title meanwhile
        return;
    }
    dSv_info_c& now = g_dComIfG_gameInfo.save;
    // The file and card in use stay those of now.
    const u8 dataNum = now.getDataNum(), newFile = now.getNewFile(), noFile = now.getNoFile();
    const u64 card = now.getMemCardCheckID();
    std::memcpy(static_cast<void*>(&now), g_state.info, sizeof g_state.info);
    now.setDataNum(dataNum);
    now.setNewFile(newFile);
    now.setNoFile(noFile);
    now.setMemCardCheckID(card);
    now.getRestart().setLastSceneInfo(0.0f, g_state.lastMode);
    for (int i = 0; i < 64; ++i)
        dStage_roomControl_c::setZoneNo(i, g_state.zones[i]);
    dComIfGp_setIkadaShipBeforeRoomId(g_state.raftRoom);
    dComIfGp_setIkadaShipId(g_state.raftId);
    cXyz raft(g_state.raftPos[0], g_state.raftPos[1], g_state.raftPos[2]);
    dComIfGp_setIkadaShipBeforePos(raft);
    dComIfGp_itemDataInit(); // as after loading a file: the meter reads the buttons again
    pc::writef(2, "vita-state applied stage=%s life=%d\n", g_state.stage, dComIfGs_getLife());
}
