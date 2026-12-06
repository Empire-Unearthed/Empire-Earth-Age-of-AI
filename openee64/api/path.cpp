// Age of AI on OpenEE64: the names of his game/api/path.c (and gen/path.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <map>
#include <vector>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEViewport.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GETerrainMesh.h"
#include "lle/GERectangle.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEFormation.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEPathManager.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEGroupCluster.h"
#include "ee/EEModOverride.h"
#include "ee/EEGroupCluster.h"
#include <typeinfo>
#include <math.h>
#include <deque>
#include "lle/FSFile.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/USingleton.h"
#include "lle/UReferenceCounter.h"
#include "lle/UMemoryPool.h"
#include "ee/EEPhysics.h"
#include "ee/EEMap.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAIAStarFastStorage.h"
#include "ee/EEAIAStarBoundedStorage.h"
#include "ee/EEAIAStarGraphStorage.h"
#include "ee/EEAIAStarGoalBase.h"
#include "ee/EEAIAStarGraphGoalBase.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EEAIAStarPathfindingGoalBase.h"
#include "ee/EEAIAStarPathfindingGoal.h"
#include "ee/EEAIAStarBoundedPathGoal.h"
#include "ee/EEAIAStarPathGraphGoal.h"
#include "ee/EEAIAStarMachine.h"
#include "ee/EEAIAStarMachineSteps.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIPathSector.h"
#include "ee/EEAIPathSubSector.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIContinent.h"
#include "ee/EEMathInline.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EEPathManager::RequestUnitPath
// EEPathManager::RequestUnitPath: his patch_path_request (hook_path_request / hook_path_request_aoc, dll/engine/shiproute.c)
extern "C" {
typedef void (*path_request_hook)(void *mgr, ee_unit *u, int *from, int *to, int sync, int limit, int sectors, void *ctx);
typedef void (*path_request_aoc_hook)(void *mgr, ee_unit *u, int *from, int *to, int sync, int limit, int sectors, void *ctx, int skip_try);
}
static path_request_hook sHook_path_request;
static path_request_aoc_hook sHook_path_request_aoc;
// the eighth argument of the request under way, for the 7-argument hook, which cannot hand it on
static thread_local bool sPathRequestArg8 = false;
extern "C" int patch_path_request(path_request_hook h, path_request_aoc_hook h_aoc)
{
    sHook_path_request = h;
    sHook_path_request_aoc = h_aoc;
    return (h != NULL || h_aoc != NULL) ? 1 : 0;
}
extern "C" void (*sNext_path_request)(EEPathManager*, EEComplexUnit*, const EETileCoordinate&, const EETileCoordinate&, bool, long, bool, EEAIGraphPathGoalModifierBase*, bool) __asm__(EE_MOD_DECORATED("?RequestUnitPath@EEPathManager@@QEAAXPEAVEEComplexUnit@@AEBV?$U2DPoint@J@@1_NJ2PEAVEEAIGraphPathGoalModifierBase@@2@Z$next", "_ZN13EEPathManager15RequestUnitPathEP13EEComplexUnitRK8U2DPointIlES5_blbP29EEAIGraphPathGoalModifierBaseb$next"));
void EEPathManager::RequestUnitPath(EEComplexUnit* inUnit, const EETileCoordinate& inFrom, const EETileCoordinate& inTo,
                                    bool inUnlimitedRevs, long inRevs, bool inUseGraph, EEAIGraphPathGoalModifierBase* inModifier,
                                    bool inArg8)
{
    if (sHook_path_request_aoc == NULL && sHook_path_request == NULL) {
        sNext_path_request(this, inUnit, inFrom, inTo, inUnlimitedRevs, inRevs, inUseGraph, inModifier, inArg8);
        return;
    }
    // his tiles are two ints; ours two longs (8 bytes each outside Windows)
    int theFrom[2] = { (int)inFrom.GetX(), (int)inFrom.GetY() };
    int theTo[2] = { (int)inTo.GetX(), (int)inTo.GetY() };
    if (sHook_path_request_aoc != NULL) {
        sHook_path_request_aoc(this, layer::as<ee_unit *>(inUnit), theFrom, theTo, inUnlimitedRevs ? 1 : 0, (int)inRevs,
                               inUseGraph ? 1 : 0, inModifier, inArg8 ? 1 : 0);
        return;
    }
    bool theOuter = sPathRequestArg8;
    sPathRequestArg8 = inArg8;
    sHook_path_request(this, layer::as<ee_unit *>(inUnit), theFrom, theTo, inUnlimitedRevs ? 1 : 0, (int)inRevs,
                       inUseGraph ? 1 : 0, inModifier);
    sPathRequestArg8 = theOuter;
}
// the game's request, with the eighth argument given
extern "C" void path_mgr_request_aoc(void *mgr, ee_unit *u, int *from, int *to, int sync, int limit, int sectors, void *ctx, int skip_try)
{
    EETileCoordinate theFrom((long)from[0], (long)from[1]);
    EETileCoordinate theTo((long)to[0], (long)to[1]);
    sNext_path_request(layer::obj<EEPathManager>(mgr), layer::obj<EEComplexUnit>(u), theFrom, theTo, sync != 0, (long)limit,
                       sectors != 0, layer::obj<EEAIGraphPathGoalModifierBase>(ctx), skip_try != 0);
}
// the game's request as the 7-argument hook calls it: the eighth argument is the one the override was called with
extern "C" void path_mgr_request(ee_path_mgr *o, ee_unit *u, int *from, int *to, int sync, int limit, int sectors, void *ctx)
{
    path_mgr_request_aoc(o, u, from, to, sync, limit, sectors, ctx, sPathRequestArg8 ? 1 : 0);
}

// over: EEGroup::RequestPath
// EEGroup::RequestPath: his patch_group_sector_route (hook_group_sector_route, dll/engine/shiproute.c). The two tiles
// are EETileCoordinates, U2DPoint<long> (8-byte coordinates on Linux and macOS): his hook gets them copied into his
// int[2] {x, y}. OpenEE64 passes them const, so what his hook changes reaches only the original it calls
extern "C" { typedef void (*group_sector_route_hook)(ee_group *, int *, int *, void *); }
static group_sector_route_hook sHook_group_sector_route;
extern "C" int patch_group_sector_route(group_sector_route_hook h) { sHook_group_sector_route = h; return 1; }
extern "C" void (*sNext_group_sector_route)(EEGroup*, const EETileCoordinate&, const EETileCoordinate&,
                                            EEGroupCluster*) __asm__(EE_MOD_DECORATED(
    "?RequestPath@EEGroup@@QEAAXAEBV?$U2DPoint@J@@0PEAUEEGroupCluster@@@Z$next",
    "_ZN7EEGroup11RequestPathERK8U2DPointIlES3_P14EEGroupCluster$next"));
void EEGroup::RequestPath(const EETileCoordinate& inFrom, const EETileCoordinate& inTo, EEGroupCluster* inCluster)
{
    if (sHook_group_sector_route == NULL) {
        sNext_group_sector_route(this, inFrom, inTo, inCluster);
        return;
    }
    int theFrom[2] = { static_cast<int>(inFrom.mX), static_cast<int>(inFrom.mY) };
    int theTo[2] = { static_cast<int>(inTo.mX), static_cast<int>(inTo.mY) };
    sHook_group_sector_route(layer::as<ee_group *>(this), theFrom, theTo, layer::as<void *>(inCluster));
}
// the original his hook calls: his int[2] tiles as EETileCoordinates
extern "C" void group_sector_route(ee_group *o, int *from, int *to, void *units)
{
    long theFromX = from[0];
    long theFromY = from[1];
    long theToX = to[0];
    long theToY = to[1];
    EETileCoordinate theFrom(theFromX, theFromY);
    EETileCoordinate theTo(theToX, theToY);
    sNext_group_sector_route(layer::obj<EEGroup>(o), theFrom, theTo, layer::obj<EEGroupCluster>(units));
}

extern "C" ee_unit **unitlist_get_begin(const void *units)
{
    return layer::as<ee_unit **>(layer::obj<EEGroupCluster>(units)->mUnits.data());
}

extern "C" ee_unit **unitlist_get_end(const void *units)
{
    std::vector<EEComplexUnit*>& theUnits = layer::obj<EEGroupCluster>(units)->mUnits;
    return layer::as<ee_unit **>(theUnits.data() + theUnits.size());
}
