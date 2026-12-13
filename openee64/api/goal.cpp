// Age of AI on OpenEE64: the names of his game/api/goal.c (and gen/goal.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DPoint.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEMap.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "lle/SESoundManager.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIForm.h"
#include "lle/GESurface.h"
#include "lle/GEViewport.h"
#include "lle/GEScreen.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GERasterizer.h"
#include "lle/UIManager.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EmpireEarth.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUCBasicCitizen.h"
#include "ee/EEPhysics.h"
#include "ee/EEAIRandom.h"
#include "ee/EEDatabaseTables.h"
#include "lle/UResourceFile.h"
#include <algorithm>
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"
#include <new>
#include "ee/EEUCTransport.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGHealUnit.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEGameVariant.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEUCNavalCitizen.h"
#include "ee/EECPResourceManager.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUGUnloadTransport.h"
#include <vector>
#include <deque>
#include <map>
#include "lle/GE3DLine.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/FSFile.h"
#include "lle/USingleton.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIForest.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGLoadTransport.h"
#include "ee/UReferenceContainer.h"
#include "ee/EECPBuildManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPPersonnel.h"
#include "ee/EEWheel.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include <cstring>
#include "ee/EEEvent.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEUGPatrol.h"
#include "ee/EEUGExplore.h"
#include <string.h>
#include <math.h>
#include <typeinfo>
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "lle/SESMInstanceNode.h"
#include "lle/GEModel.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EEMiniMap.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEAEManager.h"
#include "ee/EEAIContinent.h"
#include "ee/EETown.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEPathManager.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEAIPathSector.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" ee_goal *build_goal_init(ee_build_goal *build_goal, ee_player *pl, ee_unit *building, int flag)
{
    EEUnitGoal* theGoal = ::new (static_cast<void *>(build_goal)) EEUGBuildRepair(layer::obj<EEPlayer>(pl), layer::obj<EEUnit>(building), flag != 0);
    return layer::as<ee_goal *>(theGoal);
}

// a heal (his goal.c reads the vtable: EEUGHealUnit); OpenEE64 tells a goal's class by its kind, CreateGoal's case 15
extern "C" int goal_is_heal(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->GetKind() == kGoalHealUnit ? 1 : 0;
}

extern "C" int calamity_check(int cal, ee_unit *caster, ee_unit *target, int x, int y)
{
    EECalamityManager* theManager = EECalamityManager::GetInstance();
    if (theManager == NULL || cal < 0)
        return -1;
    std::vector<EECalamityClass*>& theClasses = theManager->mCalamityClasses;
    if (theClasses.size() <= static_cast<size_t>(cal) || theClasses[cal] == NULL)
        return -1;
    GE3DPoint theLocation(0.0f, 0.0f, 0.0f);
    return static_cast<int>(theClasses[cal]->CanCastAt(layer::obj<EEComplexUnit>(caster), theLocation, static_cast<unsigned long>(x), static_cast<unsigned long>(y), true, layer::obj<EEUnit>(target)));
}

extern "C" int calamity_cost(int cal)
{
    EECalamityManager* theManager = EECalamityManager::GetInstance();
    if (theManager == NULL || cal < 0)
        return -1;
    std::vector<EECalamityClass*>& theClasses = theManager->mCalamityClasses;
    if (theClasses.size() <= static_cast<size_t>(cal) || theClasses[cal] == NULL)
        return -1;
    return static_cast<int>(theClasses[cal]->mCost);
}

extern "C" void goal_add_passenger(ee_goal *goal, ee_unit *u)
{
    layer::obj<EEUGLoadContainer>(goal)->AddUnit(layer::obj<EEComplexUnit>(u));
}

extern "C" void *goal_attack_alloc(void)
{
    return ::operator new(sizeof(EEUGAttackUnit));
}

extern "C" ee_goal *goal_attack_init(void *mem, ee_unit *u, ee_unit *target)
{
    EEUnitGoal* theGoal = ::new (mem) EEUGAttackUnit(layer::obj<EEComplexUnit>(u), layer::obj<EEUnit>(target), true, false);
    return layer::as<ee_goal *>(theGoal);
}

extern "C" ee_goal *goal_attack_move_init(void *mem, float *xy)
{
    EEUnitGoal* theGoal = ::new (mem) EEUGLocation(GE2DPoint(xy[0], xy[1]), true, false, false, 0.0f, false, static_cast<unsigned char>(0));
    return layer::as<ee_goal *>(theGoal);
}

extern "C" void *goal_build_alloc(void)
{
    return ::operator new(sizeof(EEUGBuildRepair));
}

extern "C" void *goal_cast_alloc(void)
{
    return ::operator new(sizeof(EEUGCastCalamity));
}

extern "C" ee_goal *goal_cast_init(void *mem, ee_unit *caster, ee_unit *target, int x, int y, int tech)
{
    EEUnitGoal* theGoal = ::new (mem) EEUGCastCalamity(layer::obj<EEComplexUnit>(caster), layer::obj<EEUnit>(target), static_cast<long>(x), static_cast<long>(y), static_cast<long>(tech), true);
    return layer::as<ee_goal *>(theGoal);
}

extern "C" void goal_drop_passenger(ee_goal *goal, ee_unit *u)
{
    layer::obj<EEUnitGoal>(goal)->Abandon(layer::obj<EEComplexUnit>(u));
}

extern "C" char goal_fits(ee_goal *goal, void *unit)
{
    return layer::as<char>(layer::obj<EEUGGather>(goal)->FindGatherSpot(layer::obj<EEComplexUnit>(unit)));
}

extern "C" void *goal_garrison_alloc(void)
{
    return ::operator new(sizeof(EEUGLoadGarrison));
}

extern "C" ee_goal *goal_garrison_init(void *mem, ee_unit *holder, void *vec)
{
    // his vector is four pointers: unused, the first unit's place, the place after the last, the same again
    void* theParts[4];
    std::memcpy(theParts, vec, sizeof theParts);
    EEComplexUnit** theFirst = static_cast<EEComplexUnit**>(theParts[1]);
    EEComplexUnit** theLast = static_cast<EEComplexUnit**>(theParts[2]);
    std::vector<EEComplexUnit*> theUnits(theFirst, theLast);
    EEUnitGoal* theGoal = ::new (mem) EEUGLoadGarrison(layer::obj<EEComplexUnit>(holder), theUnits, true);
    std::copy(theUnits.begin(), theUnits.end(), theFirst);
    return layer::as<ee_goal *>(theGoal);
}

extern "C" int goal_garrison_waits(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadGarrison)
        return 0;
    return static_cast<EEUGLoadContainer*>(theGoal)->mUnits.mItems.empty() ? 0 : 1;
}

extern "C" void *goal_get_0x38(const ee_goal *o)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(o);
    if (theGoal->mKind != kGoalGather)
        return NULL;
    return static_cast<EEUGGather*>(theGoal)->mResource;
}

extern "C" void *goal_get_0x3c(const ee_goal *o)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(o);
    if (theGoal->mKind == kGoalBuildRepair)
        return static_cast<EEUGBuildRepair*>(theGoal)->mTarget;
    if (theGoal->mKind == kGoalGather)
        return static_cast<EEUGGather*>(theGoal)->mStorage;
    return NULL;
}

extern "C" ee_unit *goal_get_building(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalBuildRepair)
        return NULL;
    return layer::as<ee_unit *>(static_cast<EEUGBuildRepair*>(theGoal)->mTarget);
}

extern "C" ee_unit *goal_get_holder(const ee_goal *o)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(o);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return NULL;
    return layer::as<ee_unit *>(static_cast<EEUGLoadContainer*>(theGoal)->mContainer);
}

extern "C" int goal_get_meeting_ship_x(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return 0;
    return layer::as<int>(static_cast<EEUGLoadContainer*>(theGoal)->mContainerTile.mX);
}

extern "C" int goal_get_meeting_ship_y(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return 0;
    return layer::as<int>(static_cast<EEUGLoadContainer*>(theGoal)->mContainerTile.mY);
}

extern "C" int goal_get_meeting_x(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return 0;
    return layer::as<int>(static_cast<EEUGLoadContainer*>(theGoal)->mUnitTile.mX);
}

extern "C" int goal_get_meeting_y(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return 0;
    return layer::as<int>(static_cast<EEUGLoadContainer*>(theGoal)->mUnitTile.mY);
}

extern "C" ee_unit **goal_get_pending_begin(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return NULL;
    return layer::as<ee_unit **>(static_cast<EEUGLoadContainer*>(theGoal)->mUnits.mItems.data());
}

extern "C" ee_unit **goal_get_pending_end(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return NULL;
    std::vector<EEComplexUnit*>& theUnits = static_cast<EEUGLoadContainer*>(theGoal)->mUnits.mItems;
    return layer::as<ee_unit **>(theUnits.data() + theUnits.size());
}

extern "C" float goal_get_reach_sq(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0.0f;
    return static_cast<EEUGUnloadTransport*>(theGoal)->mUnloadRangeSquared;
}

extern "C" ee_unit *goal_get_site(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalGather)
        return NULL;
    return layer::as<ee_unit *>(static_cast<EEUGGather*>(theGoal)->mResource);
}

extern "C" ee_unit *goal_get_target(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalAttackUnit)
        return NULL;
    return layer::as<ee_unit *>(static_cast<EEUGAttackUnit*>(theGoal)->mTarget);
}

extern "C" int goal_get_unload_x(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0;
    return layer::as<int>(static_cast<EEUGUnloadTransport*>(theGoal)->mDestination.mX);
}

extern "C" int goal_get_unload_y(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0;
    return layer::as<int>(static_cast<EEUGUnloadTransport*>(theGoal)->mDestination.mY);
}

extern "C" int goal_get_water2_x(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0;
    return layer::as<int>(static_cast<EEUGUnloadTransport*>(theGoal)->mFirstCargoTile.mX);
}

extern "C" int goal_get_water2_y(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0;
    return layer::as<int>(static_cast<EEUGUnloadTransport*>(theGoal)->mFirstCargoTile.mY);
}

extern "C" int goal_get_water_x(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0;
    return layer::as<int>(static_cast<EEUGUnloadTransport*>(theGoal)->mUnloadTile.mX);
}

extern "C" int goal_get_water_y(const ee_goal *g)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalUnloadTransport)
        return 0;
    return layer::as<int>(static_cast<EEUGUnloadTransport*>(theGoal)->mUnloadTile.mY);
}

extern "C" int goal_is_attack(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalAttackUnit ? 1 : 0;
}

extern "C" int goal_is_build(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalBuildRepair ? 1 : 0;
}

extern "C" int goal_is_cast(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalCastCalamity ? 1 : 0;
}

extern "C" int goal_is_garrison(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalLoadGarrison ? 1 : 0;
}

extern "C" int goal_is_gather(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalGather ? 1 : 0;
}

extern "C" int goal_is_load(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalLoadTransport ? 1 : 0;
}

extern "C" int goal_is_location(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalLocation ? 1 : 0;
}

extern "C" int goal_is_unload(const ee_goal *g)
{
    return layer::obj<EEUnitGoal>(g)->mKind == kGoalUnloadTransport ? 1 : 0;
}

extern "C" void *goal_load_alloc(void)
{
    return ::operator new(sizeof(EEUGLoadTransport));
}

extern "C" ee_goal *goal_load_init(void *mem, ee_unit *holder, void *vec)
{
    // his vector is four pointers: unused, the first unit's place, the place after the last, the same again
    void* theParts[4];
    std::memcpy(theParts, vec, sizeof theParts);
    EEComplexUnit** theFirst = static_cast<EEComplexUnit**>(theParts[1]);
    EEComplexUnit** theLast = static_cast<EEComplexUnit**>(theParts[2]);
    std::vector<EEComplexUnit*> theUnits(theFirst, theLast);
    EEUnitGoal* theGoal = ::new (mem) EEUGLoadTransport(layer::obj<EEComplexUnit>(holder), theUnits, true);
    std::copy(theUnits.begin(), theUnits.end(), theFirst);
    return layer::as<ee_goal *>(theGoal);
}

extern "C" void *goal_move_alloc(void)
{
    return ::operator new(sizeof(EEUGLocation));
}

// the slot goal's tag and its goal made underneath (formation.cpp: EEActiveGroup::MakeSlotGoal)
extern ee_goal* const gSlotGoalTag;
EEUnitGoal* SlotGoalUnderneath(const float* inPoint, float inHeading);

extern "C" void *goal_move_at(ee_goal *g, float *pt, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f)
{
    // d carries the yaw's bits; of the flags only the low byte counts
    float theYaw;
    std::memcpy(&theYaw, &d, sizeof theYaw);
    // his slot goal: the function underneath makes it of the order, his point and yaw (its flags are the order's)
    if (g == gSlotGoalTag)
        return SlotGoalUnderneath(pt, theYaw);
    EEUGLocation* theGoal = ::new (static_cast<void*>(g)) EEUGLocation(reinterpret_cast<const GE3DPoint*>(pt), (a & 0xff) != 0, (b & 0xff) != 0, (c & 0xff) != 0, theYaw, (e & 0xff) != 0, static_cast<unsigned char>(f));
    return theGoal;
}

extern "C" ee_goal *goal_move_init(void *mem, float *xy)
{
    EEUnitGoal* theGoal = ::new (mem) EEUGLocation(GE2DPoint(xy[0], xy[1]), true, true, false, 0.0f, false, static_cast<unsigned char>(0));
    return layer::as<ee_goal *>(theGoal);
}

extern "C" ee_goal *goal_part(ee_goal *goal)
{
    return layer::as<ee_goal *>(layer::obj<EEUnitGoal>(goal)->Clone());
}

extern "C" void goal_set_meeting(ee_goal *g, int sx, int sy, int px, int py)
{
    EEUnitGoal* theGoal = layer::obj<EEUnitGoal>(g);
    if (theGoal->mKind != kGoalLoadTransport && theGoal->mKind != kGoalLoadGarrison)
        return;
    EEUGLoadContainer* theLoad = static_cast<EEUGLoadContainer*>(theGoal);
    theLoad->mContainerTile.mX = layer::as<long>(sx);
    theLoad->mContainerTile.mY = layer::as<long>(sy);
    theLoad->mUnitTile.mX = layer::as<long>(px);
    theLoad->mUnitTile.mY = layer::as<long>(py);
}

extern "C" vec3 goal_target(ee_goal *goal, ee_unit *u)
{
    GE3DPoint thePoint(0.0f, 0.0f, 0.0f);
    layer::obj<EEUnitGoal>(goal)->GetDestination(layer::obj<EEComplexUnit>(u), thePoint);
    vec3 theResult = { thePoint.mX, thePoint.mY, thePoint.mZ };
    return theResult;
}

extern "C" void *goal_unload_alloc(void)
{
    return ::operator new(sizeof(EEUGUnloadTransport));
}

// over: EECPResourceManager::FerryGatherers
// EECPResourceManager::FerryGatherers: his patch_unload_ctor (dll/ai/landing.c hook_unload_ctor). Retail hooks the
// unload goal's construction at eight calls and tells them apart by the return address; the one it refuses goals at
// is this function's (unload_from_rm: the resource manager's ferry, which a landing's, an outpost ferry's or the mod's
// own transports never make). The game's other seven only have his hook keep a diagnostic list, and stay the game's.
// Here his hook is asked first, with the room the goal would be built in: a goal refused (NULL) leaves the ferry
// unmade, as retail's unbuilt goal leaves FerryGatherers; an answer of the room itself lets the function underneath
// make the ferry whole. The goal is never built in that room (goal_unload_init below).
extern "C" { typedef ee_goal *(*unload_ctor_hook)(ee_goal *, ee_unit *, int, int, int); }
static unload_ctor_hook sHook_unload_ctor;
static bool sAtFerry;
// his installer counts the call sites it patched: the one override stands for retail's ferry site alone
extern "C" int patch_unload_ctor(unload_ctor_hook h, int *of) { sHook_unload_ctor = h; if (of != NULL) *of += 1; return 1; }
extern "C" bool (*sNext_ferry_gatherers)(EECPResourceManager*, std::vector<EEComplexUnit*>&, EEComplexUnit*, EEUnit*) __asm__(AOI_DECORATED("?FerryGatherers@EECPResourceManager@@QEAA_NAEAV?$vector@PEAVEEComplexUnit@@V?$allocator@PEAVEEComplexUnit@@@std@@@std@@PEAVEEComplexUnit@@PEAVEEUnit@@@Z$next", "_ZN19EECPResourceManager14FerryGatherersERSt6vectorIP13EEComplexUnitSaIS2_EES2_P6EEUnit$next", "_ZN19EECPResourceManager14FerryGatherersERNSt3__16vectorIP13EEComplexUnitNS0_9allocatorIS3_EEEES3_P6EEUnit$next"));

bool EECPResourceManager::FerryGatherers(std::vector<EEComplexUnit*>& inUnits, EEComplexUnit* inTransport, EEUnit* inResource)
{
    if (sHook_unload_ctor == NULL)
        return sNext_ferry_gatherers(this, inUnits, inTransport, inResource);
    alignas(EEUGUnloadTransport) unsigned char theRoom[sizeof(EEUGUnloadTransport)];
    sAtFerry = true;
    ee_goal* theGoal = sHook_unload_ctor(layer::as<ee_goal *>(static_cast<void*>(theRoom)), layer::as<ee_unit *>(inTransport),
                                         static_cast<int>(inResource->GetTileX()), static_cast<int>(inResource->GetTileY()), 1);
    sAtFerry = false;
    if (theGoal == NULL)
        return true;
    return sNext_ferry_gatherers(this, inUnits, inTransport, inResource);
}

// over: EECPPersonnel::UnloadTransport
// EECPPersonnel::UnloadTransport: his patch_shore_to_unload (dll/ai/landing.c hook_idle_unload_shore). Retail hooks
// this function's look-up of where a loaded idle transport lands (the continent manager's GetContinentAt), and an
// answer of nowhere ends it: no unload for a landing's or an outpost ferry's transport. Here his hook is asked before
// the function underneath, which does that look-up itself when his hook lets it go on (continent_mgr_shore_to_unload
// in api/map.cpp).
extern "C" { typedef int (*shore_to_unload_hook)(ee_continent_mgr *, ee_unit *); }
static shore_to_unload_hook sHook_shore_to_unload;
extern "C" int patch_shore_to_unload(shore_to_unload_hook h) { sHook_shore_to_unload = h; return 1; }
extern "C" void (*sNext_unload_transport)(EECPPersonnel*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?UnloadTransport@EECPPersonnel@@QEAAXPEAVEEComplexUnit@@@Z$next", "_ZN13EECPPersonnel15UnloadTransportEP13EEComplexUnit$next"));

void EECPPersonnel::UnloadTransport(EEComplexUnit* inUnit)
{
    if (sHook_shore_to_unload != NULL && sHook_shore_to_unload(layer::as<ee_continent_mgr *>(&gContinentManager), layer::as<ee_unit *>(inUnit)) == 0)
        return;
    sNext_unload_transport(this, inUnit);
}

// his landing.c asks which call made a goal: the ferry's is the one above, the others are never hooked here
extern "C" int unload_from_rm(uintptr_t at) { (void)at; return sAtFerry ? 1 : 0; }
extern "C" int unload_site(uintptr_t at) { (void)at; return -1; }
extern "C" uintptr_t unload_site_at(int i) { (void)i; return 0; }

// the unload goal built in goal's room; at the ferry above, the room is the answer alone and the function underneath
// builds the goal
extern "C" ee_goal *goal_unload_init(ee_goal *goal, ee_unit *holder, int x, int y, int flag)
{
    if (sAtFerry)
        return goal;
    EEUnitGoal* theGoal = ::new (static_cast<void*>(goal)) EEUGUnloadTransport(layer::obj<EEComplexUnit>(holder), layer::as<long>(x), layer::as<long>(y), flag != 0);
    return layer::as<ee_goal *>(theGoal);
}

// over: EEUGAttackUnit::Step
extern "C" { typedef void (*attack_unit_tick_hook)(ee_attack_goal *, ee_unit *); }
static attack_unit_tick_hook sHook_attack_unit_tick;
extern "C" int patch_attack_unit_tick(attack_unit_tick_hook h) { sHook_attack_unit_tick = h; return 1; }
extern "C" void (*sNext_attack_unit_tick)(EEUGAttackUnit*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?Step@EEUGAttackUnit@@UEAAXPEAVEEComplexUnit@@@Z$next", "_ZN14EEUGAttackUnit4StepEP13EEComplexUnit$next"));

// EEUGAttackUnit::Step: his patch_attack_unit_tick (hook_lob_tick, lob.c)
void EEUGAttackUnit::Step(EEComplexUnit* inUnit)
{
    if (sHook_attack_unit_tick == NULL) {
        sNext_attack_unit_tick(this, inUnit);
        return;
    }
    sHook_attack_unit_tick(layer::as<ee_attack_goal *>(this), layer::give<ee_unit *>(inUnit));
}

extern "C" void eeug_attack_unit_tick(ee_attack_goal *attack_goal, ee_unit *u) { sNext_attack_unit_tick(layer::obj<EEUGAttackUnit>(attack_goal), layer::arg(u)); }

// over: EEUGBuildRepair::EvaluateCondition
// EEUGBuildRepair::EvaluateCondition: his patch_build_condition
extern "C" { typedef char (*build_condition_hook)(ee_build_goal *, ee_unit *, uint32_t); }
static build_condition_hook sHook_build_condition;
extern "C" int patch_build_condition(build_condition_hook h) { sHook_build_condition = h; return 1; }
extern "C" bool (*sNext_build_condition)(EEUGBuildRepair*, EEComplexUnit*, unsigned long) __asm__(EE_MOD_DECORATED("?EvaluateCondition@EEUGBuildRepair@@UEAA_NPEAVEEComplexUnit@@K@Z$next", "_ZN15EEUGBuildRepair17EvaluateConditionEP13EEComplexUnitm$next"));

// serves his hook_build_condition (dll/engine/buildretry.c): the answer underneath, a citizen left beside its site noted
bool EEUGBuildRepair::EvaluateCondition(EEComplexUnit* inUnit, unsigned long inEvent)
{
    if (sHook_build_condition == NULL)
        return sNext_build_condition(this, inUnit, inEvent);
    return sHook_build_condition(layer::as<ee_build_goal *>(this), layer::as<ee_unit *>(inUnit), layer::as<uint32_t>(inEvent)) != 0;
}

// the original his hook calls
extern "C" char build_goal_condition(ee_build_goal *build_goal, ee_unit *u, uint32_t cond) { return sNext_build_condition(layer::obj<EEUGBuildRepair>(build_goal), layer::obj<EEComplexUnit>(u), layer::as<unsigned long>(cond)) ? 1 : 0; }

// over: EEUGBuildRepair::ReplaceUnit
// EEUGBuildRepair::ReplaceUnit: his patch_build_replaced
extern "C" { typedef void (*build_replaced_hook)(ee_build_goal *, ee_unit *, void *, int); }
static build_replaced_hook sHook_build_replaced;
extern "C" int patch_build_replaced(build_replaced_hook h) { sHook_build_replaced = h; return 1; }
extern "C" void (*sNext_build_replaced)(EEUGBuildRepair*, EEComplexUnit*, EEComplexUnit*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?ReplaceUnit@EEUGBuildRepair@@UEAAXPEAVEEComplexUnit@@00@Z$next", "_ZN15EEUGBuildRepair11ReplaceUnitEP13EEComplexUnitS1_S1_$next"));
// the third argument of the call his hook stands in: a pointer here, which his int cannot carry
static thread_local EEComplexUnit* sThird_build_replaced;

// serves his hook_build_replaced (dll/engine/buildretry.c): no replacing unit, nothing replaced
void EEUGBuildRepair::ReplaceUnit(EEComplexUnit* inOld, EEComplexUnit* inNew, EEComplexUnit* inThird)
{
    if (sHook_build_replaced == NULL) {
        sNext_build_replaced(this, inOld, inNew, inThird);
        return;
    }
    EEComplexUnit* theOuter = sThird_build_replaced;
    sThird_build_replaced = inThird;
    sHook_build_replaced(layer::as<ee_build_goal *>(this), layer::as<ee_unit *>(inOld), layer::as<void *>(inNew), 0);
    sThird_build_replaced = theOuter;
}

// the original his hook calls; its int is not read (the third argument is the one kept above)
extern "C" void build_goal_replaced(ee_build_goal *build_goal, ee_unit *old, void *repl, int arg) { (void)arg; sNext_build_replaced(layer::obj<EEUGBuildRepair>(build_goal), layer::obj<EEComplexUnit>(old), layer::obj<EEComplexUnit>(repl), sThird_build_replaced); }

// over: EEComplexUnit::StepAside
// EEComplexUnit::StepAside: his patch_goal_fits (hook_goal_cast, the call of FindGatherSpot on the unchecked cast)
extern "C" { typedef char (*goal_fits_fn)(ee_goal *, void *); }
static goal_fits_fn sHook_goal_fits;
extern "C" int patch_goal_fits(goal_fits_fn h) { sHook_goal_fits = h; return 1; }
extern "C" bool (*sNext_goal_fits)(EEComplexUnit*, EEPlayer*, EEUnitClass*, long, long, bool) __asm__(EE_MOD_DECORATED("?StepAside@EEComplexUnit@@UEAA_NPEAVEEPlayer@@PEAVEEUnitClass@@JJ_N@Z$next", "_ZN13EEComplexUnit9StepAsideEP8EEPlayerP11EEUnitClassllb$next"));
bool EEComplexUnit::StepAside(EEPlayer* inPlayer, EEUnitClass* inClass, long inX, long inY, bool inForce)
{
    // the one case in which the game's text casts the goal and calls FindGatherSpot on the result unchecked
    // (the same conditions as its text); with a gather goal his hook only calls the game, so that is left to it
    if (sHook_goal_fits != NULL && this->mCommand != NULL && this->mCommand->mType == kActionWaitForOpenPosition) {
        bool theUnarmed = this->GetUnitClass()->mFamily == kUnitFamilyAnimal && this->GetStats()->mAttack == 0.0f;
        if (this->GetStats()->mMaxVelocity > 0.0f && inPlayer != NULL
            && (inPlayer == this->mPlayer || this->mPlayer->mEnemies[inPlayer->mPlayerID] == 0 || theUnarmed || inForce)
            && dynamic_cast<EEUGGather*>(this->GetGoal()) == NULL) {
            if (sHook_goal_fits(NULL, layer::as<void *>(this)) != 0) {
                this->StartAction(kActionMoveToWaitingArea);
                this->GetUnitClass()->ActionChanged(this);
            }
            return false;
        }
    }
    return sNext_goal_fits(this, inPlayer, inClass, inX, inY, inForce);
}

extern "C" int unit_drop_off(ee_unit *u)
{
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(u);
    EEUnitGoal* theGoal = theUnit->mActiveGoal;
    EEUnitClass* theClass = theUnit->mUnitClass;
    if (theGoal == NULL || theClass == NULL || theGoal->mKind != kGoalGather || theUnit->mResourceAmount <= 0)
        return 0;
    EEUGGather* theGather = static_cast<EEUGGather*>(theGoal);
    EEUnit* theStorage = static_cast<EEUCBasicCitizen*>(theClass)->FindStorage(theUnit, false);
    if (theStorage == NULL || theStorage->mHitPoints <= 0)
        return 0;
    if (theStorage != theGather->mStorage)
        theGather->SetStorage(theStorage);
    theUnit->SetGatheredResource(NULL);
    theUnit->StartAction(kActionMoveToStorage);
    theClass->ActionChanged(theUnit);
    return 1;
}
