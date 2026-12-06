// Age of AI on OpenEE64: the names of his game/api/world.c (and gen/world.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <deque>
#include "lle/LowLevelEngine.h"
#include "lle/TSEvent.h"
#include "lle/TSThread.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/TMTimer.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/RTSGraphics.h"
#include "ee/EEPhysics.h"
#include "ee/EECommunications.h"
#include <stdio.h>
#include <string.h>
#include <map>
#include <vector>
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GERectangle.h"
#include "lle/U2DPoint.h"
#include "lle/UIEvent.h"
#include "lle/UResourceFile.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/GEModelManager.h"
#include "lle/FSFileSpec.h"
#include "lle/FSFile.h"
#include "lle/FSMemoryFile.h"
#include "lle/ESChecksum.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DRectangle.h"
#include "lle/USingleton.h"
#include "lle/SESoundManager.h"
#include "lle/UIControl.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIHotKey.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIFormManager.h"
#include "lle/GELine.h"
#include "lle/FSRestorable.h"
#include "lle/FSPersistent.h"
#include "lle/NESynchronousClient.h"
#include "lle/NESynchronousServer.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEHumanPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EETeam.h"
#include "ee/EEGameState.h"
#include "ee/EEGameOptions.h"
#include "ee/EEStatisticsRecord.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEColorTable.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EECampaignFormManager.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEPCalamityHelper.h"
#include "ee/EEEffectManager.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/URandom.h"
#include "lle/TSReadWriteLock.h"
#include "ee/EEUserInterface.h"
#include "ee/EESaveLoad.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEGameStateLoader.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEStartingResources.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EEGameState::Create
// EEGameState::Create: his patch_game_start (hook_game_start, dll/eeaimod.c:383)
extern "C" { typedef char (*game_start_hook)(ee_game_state *, ee_setup *, void *); }
static game_start_hook sHook_game_start;
extern "C" int patch_game_start(game_start_hook h) { sHook_game_start = h; return 1; }
extern "C" bool (*sNext_game_start)(EEGameState*, EEGameOptions&, UWideString&) __asm__(EE_MOD_DECORATED("?Create@EEGameState@@QEAA_NAEAVEEGameOptions@@AEAVUWideString@@@Z$next", "_ZN11EEGameState6CreateER13EEGameOptionsR11UWideString$next"));
// how deep the calling thread is inside the function underneath Create: for an override of a function Create calls
// that must act only there (his patch_player_color, once EEGetPlayerColor is marked)
thread_local int gLayerGameStateCreateDepth;
static bool CreateUnderneath(EEGameState* inState, EEGameOptions& inOptions, UWideString& outErrorMessage)
{
    gLayerGameStateCreateDepth++;
    bool theResult = sNext_game_start(inState, inOptions, outErrorMessage);
    gLayerGameStateCreateDepth--;
    return theResult;
}
bool EEGameState::Create(EEGameOptions& inOptions, UWideString& outErrorMessage)
{
    if (sHook_game_start == NULL)
        return CreateUnderneath(this, inOptions, outErrorMessage);
    return sHook_game_start(layer::as<ee_game_state *>(this), layer::give<ee_setup *>(inOptions), layer::give<void *>(outErrorMessage)) != 0;
}
// "the original" his hook calls (eeaimod.c:502): the function underneath, never the override
extern "C" char game_state_start(ee_game_state *o, ee_setup *setup, void *p2)
{
    return CreateUnderneath(layer::obj<EEGameState>(o), *layer::obj<EEGameOptions>(setup), *layer::obj<UWideString>(p2)) ? 1 : 0;
}

extern "C" float physics_random_range(ee_physics *physics, float lo, float hi)
{
    return static_cast<float>(layer::obj<EEPhysics>(physics)->RTSPhysics::GetRandom(lo, hi));
}
// Linux and macOS: the game's std::deque is the system C++ library's (libstdc++, libc++), whose layout his C does not
// know (dll/game/world.c): read here as the same std::deque. An element of `size` bytes is read through a deque of
// that many bytes, which the library lays out alike (its blocks are sized by the element's size); the count is a
// deque of pointers' (dll/game/world.c says why that is enough).
#if !defined(_WIN32)
namespace {
template <unsigned N> struct Bytes { unsigned char b[N]; };
template <unsigned N> uint8_t *DequeSlot(const void *inDeque, unsigned inIndex)
{
    const auto *theDeque = static_cast<const std::deque<Bytes<N>> *>(inDeque);
    return inIndex < theDeque->size() ? const_cast<uint8_t *>(theDeque->at(inIndex).b) : nullptr;
}
}

extern "C" unsigned deque_count(const void *dq)
{
    return dq ? static_cast<unsigned>(static_cast<const std::deque<void *> *>(dq)->size()) : 0;
}

extern "C" uint8_t *deque_slot(const void *dq, unsigned off, unsigned size)
{
    if (!dq)
        return nullptr;
    switch (size)
    {
    case 1: return DequeSlot<1>(dq, off);
    case 2: return DequeSlot<2>(dq, off);
    case 4: return DequeSlot<4>(dq, off);
    case 8: return DequeSlot<8>(dq, off);
    case 12: return DequeSlot<12>(dq, off);
    case 16: return DequeSlot<16>(dq, off);
    case 20: return DequeSlot<20>(dq, off);
    case 24: return DequeSlot<24>(dq, off);
    case 32: return DequeSlot<32>(dq, off);
    default: return nullptr;   // a size his code does not ask for
    }
}
#endif
