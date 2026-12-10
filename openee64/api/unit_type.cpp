// Age of AI on OpenEE64: the names of his game/api/unit_type.c (and gen/unit_type.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <stdio.h>
#include <typeinfo>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/SESoundManager.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPhysics.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "ee/EEEffectManager.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCBasicPriest.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"
#include "ee/EEUCBasicPriest.h"
#include "ee/EEModManager.h"
#include "ee/EEModSaveLayout.h"
#include "ee/EEUCUpgradeTable.h"
#include "EEDataText.h"
#include "lle/USingleton.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/UResourceFile.h"
#include "lle/FSPersistent.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEAEManager.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEMiniMap.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEWheel.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEButtonObject.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGLocation.h"
#include "ee/EEAIContinentManager.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEAnimal.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitClassRecord.h"
#include "ee/EEDbObject.h"
#include "ee/EEDatabase.h"
#include "ee/EEUCAirAnimal.h"
#include "ee/EEUCAmbient.h"
#include "ee/EEUCBasicCitizen.h"
#include "ee/EEUCBomb.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCFortress.h"
#include "ee/EEUCGate.h"
#include "ee/EEUCHelicopter.h"
#include "ee/EEUCHelicopterPriest.h"
#include "ee/EEUCHelicopterTransport.h"
#include "ee/EEUCLand.h"
#include "ee/EEUCLandCitizen.h"
#include "ee/EEUCLandMilitaryHero.h"
#include "ee/EEUCLandPriest.h"
#include "ee/EEUCLandTransport.h"
#include "ee/EEUCMiningBuilding.h"
#include "ee/EEUCMissile.h"
#include "ee/EEUCNaval.h"
#include "ee/EEUCNavalBuilding.h"
#include "ee/EEUCNavalCitizen.h"
#include "ee/EEUCNavalPriest.h"
#include "ee/EEUCNavalTransport.h"
#include "ee/EEUCProjectile.h"
#include "ee/EEUCResource.h"
#include "ee/EEUCSeaAnimal.h"
#include "ee/EEUCSubmergedNaval.h"
#include "ee/EEUCTorpedo.h"
#include "ee/EEUCTransport.h"
#include "ee/EEFOFindNewTargetInMeleeRange.h"
#include "ee/EEMathInline.h"
#include <algorithm>
#include "lle/GESurface.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GERasterizer.h"
#include "lle/TSCriticalSection.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include "lle/GE3DLine.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/U2DPoint.h"
#include "ee/EEUGHealUnit.h"
#include "ee/EEAIArea.h"
#include "ee/EEHerd.h"
#include "ee/EEPathManager.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EECPBehavior.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EELocationCalamityClass.h"
#include "ee/EECCVolcano.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEUGExplore.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEGameVariant.h"
#include "ee/EEUGUnloadTransport.h"
#include <cstring>
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern EE_DATA EEToHitTable gToHitTable;

extern "C" float attack_bonus(ee_unit_type *atd, ee_unit_type *ttd, int api, int tpi)
{
    return gToHitTable.GetAttackFactor(layer::obj<EEUnitClass>(atd)->mAmmoType, layer::obj<EEUnitClass>(ttd),
                                       layer::as<unsigned long>(api), layer::as<unsigned long>(tpi));
}

extern "C" char eeuc_basic_priest_can_convert(ee_unit_type *unit_type, ee_unit *priest, ee_unit *target, char *immune)
{
    bool theShielded = *immune != 0;
    bool theResult = layer::obj<EEUCBasicPriest>(unit_type)->EEUCBasicPriest::CanConvert(layer::obj<EEComplexUnit>(priest), layer::obj<EEComplexUnit>(target), theShielded);
    *immune = theShielded ? 1 : 0;
    return theResult ? 1 : 0;
}

extern "C" int is_missile_class(const void *pc)
{
    // the exact class, as his vtable test (not EEUCTorpedo); by decorated name: the same across modules (raw_name:
    // name() would bring the runtime's demangler, and its heap, into the module)
    const EEUnitClass& theClass = *layer::obj<EEUnitClass>(pc);
    return std::strcmp(layer::class_name(typeid(theClass)), layer::class_name(typeid(EEUCMissile))) == 0 ? 1 : 0;
}

extern "C" int is_projectile_class(const void *pc)
{
    // the exact class, as his vtable test (not EEUCBomb); by decorated name, as is_missile_class
    const EEUnitClass& theClass = *layer::obj<EEUnitClass>(pc);
    return std::strcmp(layer::class_name(typeid(theClass)), layer::class_name(typeid(EEUCProjectile))) == 0 ? 1 : 0;
}

// over: EEUnitClass::FireShot
// over: EEUnitClass::FireOnAttackFrame
extern "C" { typedef void (*fire_hook)(ee_unit_type *, ee_unit *); }
static fire_hook sHook_fire;
// not 0 while EEUnitClass::FireOnAttackFrame runs down to its call of FireShot: that call is not one of his four sites
static thread_local int sFireOnFrame;
// not 0 while the function underneath FireShot runs down to its call of EEFindDropLocation, the shot's aim (his
// patch_aim's call site): that call takes it, so the shot's later calls are not his site
static thread_local int sShotAim;
extern "C" int patch_fire(fire_hook h, int *of) { sHook_fire = h; if (of != NULL) *of += 4; return 4; }
extern "C" void (*sNext_fire)(EEUnitClass*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?FireShot@EEUnitClass@@QEAAXPEAVEEComplexUnit@@@Z$next", "_ZN11EEUnitClass8FireShotEP13EEComplexUnit$next"));
extern "C" void (*sNext_fire_on_frame)(EEUnitClass*, EEComplexUnit*, long, long) __asm__(EE_MOD_DECORATED("?FireOnAttackFrame@EEUnitClass@@QEAAXPEAVEEComplexUnit@@JJ@Z$next", "_ZN11EEUnitClass17FireOnAttackFrameEP13EEComplexUnitll$next"));

// the shot fired underneath, which tells EEFindDropLocation its aim (every shot's: his patch_aim is in FireShot itself)
static void FireShotUnderneath(EEUnitClass* inClass, EEComplexUnit* inUnit)
{
    int theShotAim = sShotAim;
    sShotAim = 1;
    sNext_fire(inClass, inUnit);
    sShotAim = theShotAim;
}

// EEUnitClass::FireShot: his patch_fire (hook_fire, aim.c), for the callers his four call sites stand in
void EEUnitClass::FireShot(EEComplexUnit* inUnit)
{
    int theOnFrame = sFireOnFrame;
    sFireOnFrame = 0;   // a shot this one sets off is its own call
    if (sHook_fire == NULL || theOnFrame != 0)
        FireShotUnderneath(this, inUnit);
    else
        sHook_fire(layer::as<ee_unit_type *>(this), layer::give<ee_unit *>(inUnit));
    sFireOnFrame = theOnFrame;
}

// EEUnitClass::FireOnAttackFrame: passed through; it tells FireShot that the caller is not one of his patch_fire sites
void EEUnitClass::FireOnAttackFrame(EEComplexUnit* inUnit, long inArg, long inFrame)
{
    sFireOnFrame++;
    sNext_fire_on_frame(this, inUnit, inArg, inFrame);
    sFireOnFrame--;
}

extern "C" void unit_type_fire(ee_unit_type *unit_type, ee_unit *u) { FireShotUnderneath(layer::obj<EEUnitClass>(unit_type), layer::arg(u)); }

// over: EEFindDropLocation
// EEFindDropLocation serves two of his installers, each one call site of it: patch_aim (the shot's, in
// EEUnitClass::FireShot) and patch_missile_aim (a homing missile's, each step, in EEPMMissile::Home). Its other callers
// - the range tests (EECanBallisticHit, EEGetHitDistanceSquared), the aircraft's runs, the unit AI - go to the function
// underneath, unled, as on retail. The shot is told by sShotAim, which FireShotUnderneath sets and its first call takes
// (before it FireShot only starts the reload); the missile by its class's physics model, EEPMMissile, the one Home
// steers (Home is not opened, and no other caller is a missile)
extern "C" { typedef void (*aim_hook)(ee_unit *, ee_unit **, float *, void *); }
static aim_hook sHook_aim;
static aim_hook sHook_missile_aim;
extern "C" int patch_aim(aim_hook h) { sHook_aim = h; return 1; }
extern "C" int patch_missile_aim(aim_hook h) { sHook_missile_aim = h; return 1; }
extern "C" void (*sNext_aim)(EEComplexUnit*, EEUnit**, GE3DPoint*, EEUnit*) __asm__(EE_MOD_DECORATED("?EEFindDropLocation@@YAXPEAVEEComplexUnit@@PEAPEAVEEUnit@@PEAVGE3DPoint@@PEAV2@@Z$next", "_Z18EEFindDropLocationP13EEComplexUnitPP6EEUnitP9GE3DPointS2_$next"));

// a missile homing: its class's physics model is EEPMMissile (by decorated name, as is_missile_class: Art of
// Conquest's module makes its own). A class may have no physics model (the game tests it before each step): the range
// tests ask for buildings too
static bool IsHoming(const EEComplexUnit* inUnit)
{
    const EEPhysicsModel* theModel = inUnit->mUnitClass->mPhysicsModel;
    return theModel != NULL && std::strcmp(layer::class_name(typeid(*theModel)), layer::class_name(typeid(EEPMMissile))) == 0;
}

void EEFindDropLocation(EEComplexUnit* inUnit, EEUnit** outTarget, GE3DPoint* outLocation, EEUnit* inTarget)
{
    aim_hook theHook = NULL;
    if (sShotAim != 0) {
        sShotAim = 0;
        theHook = sHook_aim;
    } else if (sHook_missile_aim != NULL && IsHoming(inUnit)) {
        theHook = sHook_missile_aim;
    }
    if (theHook == NULL) {
        sNext_aim(inUnit, outTarget, outLocation, inTarget);
        return;
    }
    // his point is a float[3]: the aim copied back, never the point itself handed over
    float theAim[3] = { 0.0f, 0.0f, 0.0f };
    theHook(layer::as<ee_unit *>(inUnit), layer::as<ee_unit **>(outTarget), theAim, inTarget);
    outLocation->mX = theAim[0];
    outLocation->mY = theAim[1];
    outLocation->mZ = theAim[2];
}

// the aim his hooks ask first: the function underneath (the game's, or another mod's), his fourth argument its target
// (spread_missiles' other target, else none: the goal's)
extern "C" void unit_aim(ee_unit *u, ee_unit **target, float *aim, void *zero)
{
    GE3DPoint thePoint;
    sNext_aim(layer::obj<EEComplexUnit>(u), layer::as<EEUnit**>(target), &thePoint, static_cast<EEUnit*>(zero));
    aim[0] = thePoint.mX;
    aim[1] = thePoint.mY;
    aim[2] = thePoint.mZ;
}

// over: EEUCMissile::LaunchProjectile
extern "C" { typedef int (*missile_launch_hook)(ee_unit_type *, ee_unit *, float *); }
static missile_launch_hook sHook_missile_launch;
extern "C" int patch_missile_launch(missile_launch_hook h) { sHook_missile_launch = h; return 1; }
extern "C" bool (*sNext_missile_launch)(EEUCMissile*, EEComplexUnit*, const GE3DPoint&) __asm__(EE_MOD_DECORATED("?LaunchProjectile@EEUCMissile@@UEAA_NPEAVEEComplexUnit@@AEBVGE3DPoint@@@Z$next", "_ZN11EEUCMissile16LaunchProjectileEP13EEComplexUnitRK9GE3DPoint$next"));

// EEUCMissile::LaunchProjectile: his patch_missile_launch (hook_missile_launch, aim.c), for EEUCMissile itself only
// (he patches that class's vtable; EEUCTorpedo inherits the function and is passed through)
bool EEUCMissile::LaunchProjectile(EEComplexUnit* inUnit, const GE3DPoint& inLocation)
{
    if (sHook_missile_launch == NULL || typeid(*this) != typeid(EEUCMissile))
        return sNext_missile_launch(this, inUnit, inLocation);
    return sHook_missile_launch(layer::as<ee_unit_type *>(this), layer::give<ee_unit *>(inUnit), layer::give<float *>(inLocation)) != 0;
}

extern "C" int eeuc_missile_launch(ee_unit_type *unit_type, ee_unit *m, float *aim) { return sNext_missile_launch(layer::obj<EEUCMissile>(unit_type), layer::arg(m), layer::arg(aim)) ? 1 : 0; }

// over: EEUCProjectile::CheckGroundImpact
extern "C" { typedef char (*proj_down_hook)(ee_unit_type *, ee_unit *); }
static proj_down_hook sHook_proj_down;
extern "C" int patch_proj_down(proj_down_hook h) { sHook_proj_down = h; return 1; }
extern "C" bool (*sNext_proj_down)(EEUCProjectile*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?CheckGroundImpact@EEUCProjectile@@UEAA_NPEAVEEComplexUnit@@@Z$next", "_ZN14EEUCProjectile17CheckGroundImpactEP13EEComplexUnit$next"));

// EEUCProjectile::CheckGroundImpact: his patch_proj_down (hook_proj_down, aim.c), for EEUCProjectile itself only
// (he patches that class's vtable; EEUCBomb inherits the function and is passed through)
bool EEUCProjectile::CheckGroundImpact(EEComplexUnit* inUnit)
{
    if (sHook_proj_down == NULL || typeid(*this) != typeid(EEUCProjectile))
        return sNext_proj_down(this, inUnit);
    return sHook_proj_down(layer::as<ee_unit_type *>(this), layer::give<ee_unit *>(inUnit)) != 0;
}

extern "C" char eeuc_projectile_down(ee_unit_type *unit_type, ee_unit *projectile) { return sNext_proj_down(layer::obj<EEUCProjectile>(unit_type), layer::arg(projectile)) ? 1 : 0; }

extern "C" int priest_can_convert(ee_unit *priest, ee_unit *target, int *university)
{
    EEComplexUnit* thePriest = layer::obj<EEComplexUnit>(priest);
    bool theShielded = false;
    // the base body called directly, as his: the unit's class need not be a priest class
    bool theResult = static_cast<EEUCBasicPriest*>(thePriest->mUnitClass)->EEUCBasicPriest::CanConvert(thePriest, layer::obj<EEComplexUnit>(target), theShielded);
    if (university != NULL)
        *university = theShielded ? 1 : 0;
    return theResult ? 1 : 0;
}

extern "C" float unit_stats_get_armor(const ee_unit_stats *st, int c)
{
    return layer::obj<EEUnitClassUpgrade>(st)->mArmor[c];
}

extern "C" int unit_type_airport_facing(int x, int y)
{
    return layer::as<int>(EEGetFacingQuarter(layer::as<long>(x), layer::as<long>(y)));
}

extern "C" char unit_type_can_carry(ee_unit_type *td, ee_unit *transport, ee_unit *u)
{
    EEUCTransport* theClass = layer::obj<EEUCTransport>(td);
    return theClass->CanCarry(layer::obj<EEComplexUnit>(transport), layer::obj<EEComplexUnit>(u)) ? 1 : 0;
}

extern "C" ee_unit *unit_type_create(ee_unit_type *unit_type, int x, int y, int player, int p4, int p5)
{
    // p5 is the creator unit, which his spec declares as an int: only 0 can pass
    EEUnit* theCreator = reinterpret_cast<EEUnit*>(static_cast<uintptr_t>(static_cast<uint32_t>(p5)));
    EEUnit* theUnit = layer::obj<EEUnitClass>(unit_type)->CreateUnit(layer::as<long>(x), layer::as<long>(y), layer::as<long>(player), p4 != 0, theCreator);
    return layer::as<ee_unit *>(theUnit);
}

extern "C" ee_unit *unit_type_create_at(ee_unit_type *unit_type, ee_player *pl, float x, float y, ee_map *map, float angle)
{
    EEUnit* theUnit = layer::obj<EEUnitClass>(unit_type)->CreateUnitAtPoint(layer::obj<EEPlayer>(pl), x, y, layer::obj<EEMap>(map), angle);
    return layer::as<ee_unit *>(theUnit);
}

extern "C" ee_unit *unit_type_create_on(ee_unit_type *unit_type, ee_player *pl, int x, int y, ee_map *map, float angle)
{
    EEUnit* theUnit = layer::obj<EEUnitClass>(unit_type)->CreateUnitAtTile(layer::obj<EEPlayer>(pl), layer::as<long>(x), layer::as<long>(y), layer::obj<EEMap>(map), angle);
    return layer::as<ee_unit *>(theUnit);
}

extern "C" void unit_type_goal_assigned(ee_unit_type *td, ee_unit *u)
{
    layer::obj<EEUnitClass>(td)->ActionChanged(layer::obj<EEComplexUnit>(u));
}

extern "C" uint8_t unit_type_is_land_building(ee_unit_type *unit_type)
{
    return layer::as<uint8_t>(layer::obj<EEUnitClass>(unit_type)->IsLandBuilding());
}

extern "C" void unit_type_next_behaviour(ee_unit_type *unit_type, ee_unit *u)
{
    layer::obj<EEUnitClass>(unit_type)->ActionChanged(layer::obj<EEComplexUnit>(u));
}

extern "C" ee_unit *unit_type_place_at(ee_unit_type *unit_type, float *m, int player, int p3, int p4)
{
    // p4 is the creator unit, which his spec declares as an int: only 0 can pass
    EEUnit* theCreator = reinterpret_cast<EEUnit*>(static_cast<uintptr_t>(static_cast<uint32_t>(p4)));
    EEUnit* theUnit = layer::obj<EEUnitClass>(unit_type)->CreateUnitAt(*layer::obj<GETransformation>(m), layer::as<long>(player), p3 != 0, theCreator);
    return layer::as<ee_unit *>(theUnit);
}

extern "C" void unit_type_place_drawn(ee_unit_type *unit_type, float *pos)
{
    layer::obj<EEUnitClass>(unit_type)->GroundLocation(*layer::obj<GE3DPoint>(pos));
}

extern "C" int unit_type_terrain_ok(const ee_unit_type *td, int kind)
{
    return layer::obj<EEUnitClass>(td)->mTerrainTypes[kind] ? 1 : 0;
}
