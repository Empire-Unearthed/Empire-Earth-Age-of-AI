// Age of AI on OpenEE64: the names of his game/api/formation.c (and gen/formation.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <vector>
#include <deque>
#include <map>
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
#include "lle/FSFile.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/USingleton.h"
#include "lle/UReferenceCounter.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMapDimensions.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEAnimal.h"
#include "ee/EEMedia.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEAIRandom.h"
#include "ee/EEPathManager.h"
#include "ee/EEFormation.h"
#include "ee/EEFCircle.h"
#include "ee/EEFInwardCircle.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEHerd.h"
#include "ee/EEUnitCollector.h"
#include "ee/EEGlobalConstants.h"
#include <mbstring.h>
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EEFOutwardCircle.h"
#include "ee/EEFLine.h"
#include "ee/EEFLongLine.h"
#include "ee/EEFLooseLine.h"
#include "ee/EEFShortLine.h"
#include "ee/EEFStaggeredLine.h"
#include "ee/EEFWedge.h"
#include "ee/EEFDeepWedge.h"
#include "ee/EEFShallowWedge.h"
#include "ee/EEModOverride.h"
#include <string.h>
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" vec3 formation_get_center(const void *o)
{
    const GE3DPoint& theCenter = layer::obj<EEFormation>(o)->mCenter;
    vec3 theResult = { theCenter.mX, theCenter.mY, theCenter.mZ };
    return theResult;
}

extern "C" void *formation_slot(void *v, int i)
{
    return layer::obj<std::vector<EEFormationSlot> >(v)->data() + i;
}

extern "C" int formation_slot_count(const void *v)
{
    return layer::as<int>(layer::obj<std::vector<EEFormationSlot> >(v)->size());
}

extern "C" uint32_t fslot_get_facing(const void *s)
{
    // he keeps the float's bits, to write them back unchanged
    uint32_t theBits;
    static_assert(sizeof(theBits) == sizeof(float), "the heading is 4 bytes");
    const float& theHeading = layer::obj<EEFormationSlot>(s)->mHeading;
    memcpy(&theBits, &theHeading, sizeof(theBits));
    return theBits;
}

extern "C" vec3 fslot_get_pos(const void *s)
{
    const GE3DPoint& thePosition = layer::obj<EEFormationSlot>(s)->mPosition;
    vec3 theResult = { thePosition.mX, thePosition.mY, thePosition.mZ };
    return theResult;
}

extern "C" ee_unit *fslot_get_unit(const void *s)
{
    return layer::as<ee_unit *>(layer::obj<EEFormationSlot>(s)->mUnit);
}

extern "C" void fslot_set_facing(void *s, uint32_t v)
{
    // the float's bits as fslot_get_facing gave them
    static_assert(sizeof(v) == sizeof(float), "the heading is 4 bytes");
    float& theHeading = layer::obj<EEFormationSlot>(s)->mHeading;
    memcpy(&theHeading, &v, sizeof(v));
}

extern "C" void fslot_set_pos(void *s, vec3 p)
{
    GE3DPoint& thePosition = layer::obj<EEFormationSlot>(s)->mPosition;
    thePosition.mX = p.x;
    thePosition.mY = p.y;
    thePosition.mZ = p.z;
}

// over: EEFormation::Arrange
// EEFormation::Arrange: his patch_formation_slots (hook_formation_slots, dll/engine/groupmove.c)
extern "C" { typedef void (*formation_slots_hook)(void *formation, void *group, void *slots); }
static formation_slots_hook sHook_formation_slots;
extern "C" int patch_formation_slots(formation_slots_hook h) { sHook_formation_slots = h; return 1; }
extern "C" void (*sNext_formation_slots)(EEFormation*, EEGroup*, std::vector<EEFormationSlot>&) __asm__(AOI_DECORATED("?Arrange@EEFormation@@UEAAXPEAVEEGroup@@AEAV?$vector@UEEFormationSlot@@V?$allocator@UEEFormationSlot@@@std@@@std@@@Z$next", "_ZN11EEFormation7ArrangeEP7EEGroupRSt6vectorI15EEFormationSlotSaIS3_EE$next", "_ZN11EEFormation7ArrangeEP7EEGroupRNSt3__16vectorI15EEFormationSlotNS2_9allocatorIS4_EEEE$next"));
void EEFormation::Arrange(EEGroup* inGroup, std::vector<EEFormationSlot>& outSlots)
{
    if (sHook_formation_slots == NULL) { sNext_formation_slots(this, inGroup, outSlots); return; }
    sHook_formation_slots(this, inGroup, &outSlots);
}
// the game's slots, as his hook calls them first
extern "C" void formation_slots(void *formation, void *group, void *slots)
{
    sNext_formation_slots(layer::obj<EEFormation>(formation), layer::obj<EEGroup>(group), *layer::obj<std::vector<EEFormationSlot> >(slots));
}

// over: EEActiveGroup::MakeSlotGoal
// EEActiveGroup::MakeSlotGoal: his patch_slot_goal (hook_slot_goal, groupmove.c). Retail hooks LayOutFormation's
// construction of the slot goal: his hook gets the goal's memory and the constructor's arguments, puts the unit's own
// spot and facing in and builds the goal (goal_move_at). Here the function underneath makes the goal (the game's, or
// another mod's MakeSlotGoal beneath this one): his hook is given a tag for the memory - he keeps it only as a flag of
// the march, never reads or compares it (groupmove.c ff_group) - and goal_move_at on the tag asks the function
// underneath with his point and facing (goal.cpp). The other arguments are the order's, as the game passes them
extern "C" { typedef void *(*slot_goal_hook)(ee_goal *, float *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t); }
static slot_goal_hook sHook_slot_goal;
extern "C" int patch_slot_goal(slot_goal_hook h) { sHook_slot_goal = h; return 1; }
extern "C" EEUnitGoal* (*sNext_slot_goal)(EEActiveGroup*, EEComplexUnit*, EEUGLocation*, const GE3DPoint&, float) __asm__(EE_MOD_DECORATED("?MakeSlotGoal@EEActiveGroup@@QEAAPEAVEEUnitGoal@@PEAVEEComplexUnit@@PEAVEEUGLocation@@AEBVGE3DPoint@@M@Z$next", "_ZN13EEActiveGroup12MakeSlotGoalEP13EEComplexUnitP12EEUGLocationRK9GE3DPointf$next"));

// the slot goal his hook is asked for (LayOutFormation runs on the simulation's thread, one slot at a time); its
// address is the tag
struct SlotGoalCall {
    EEActiveGroup* mGroup;
    EEComplexUnit* mUnit;
    EEUGLocation* mOrder;
};
static SlotGoalCall sSlotGoal;
extern ee_goal* const gSlotGoalTag = reinterpret_cast<ee_goal*>(&sSlotGoal);

EEUnitGoal* EEActiveGroup::MakeSlotGoal(EEComplexUnit* inUnit, EEUGLocation* inOrder, const GE3DPoint& inLocation, float inHeading)
{
    if (sHook_slot_goal == NULL)
        return sNext_slot_goal(this, inUnit, inOrder, inLocation, inHeading);
    sSlotGoal.mGroup = this;
    sSlotGoal.mUnit = inUnit;
    sSlotGoal.mOrder = inOrder;
    // his point is a float[3] he writes his spot into, the heading the float's bits (fslot_get_facing)
    float thePoint[3] = { inLocation.mX, inLocation.mY, inLocation.mZ };
    uint32_t theHeading;
    static_assert(sizeof(theHeading) == sizeof(inHeading), "the heading is 4 bytes");
    memcpy(&theHeading, &inHeading, sizeof(theHeading));
    return static_cast<EEUnitGoal*>(sHook_slot_goal(gSlotGoalTag, thePoint, inOrder->GetB1C() ? 1 : 0, inOrder->mIsForcedMove ? 1 : 0,
                                                    inOrder->mShouldFace ? 1 : 0, theHeading, 0, 1));
}

// the slot goal of his point and facing, made underneath (his hook's goal_move_at on the tag)
EEUnitGoal* SlotGoalUnderneath(const float* inPoint, float inHeading)
{
    return sNext_slot_goal(sSlotGoal.mGroup, sSlotGoal.mUnit, sSlotGoal.mOrder, GE3DPoint(inPoint[0], inPoint[1], inPoint[2]), inHeading);
}
