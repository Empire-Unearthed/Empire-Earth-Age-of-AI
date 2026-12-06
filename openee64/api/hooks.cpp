// Age of AI on OpenEE64: the names of his game/api/hooks.c (and gen/hooks.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <mbstring.h>
#include <algorithm>
#include <string>
#include <list>
#include "lle/LowLevelEngine.h"
#include "platform/PlatWindow.h"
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
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEAreaUtilities.h"
#include "lle/UResourceFile.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UIScrollBar.h"
#include "lle/UITextLabel.h"
#include "lle/UITLScrolling.h"
#include "lle/UIEditBox.h"
#include "lle/UIListBox.h"
#include "lle/UILBString.h"
#include "ee/EmpireEarth.h"
#include "lle/GETerrainMesh.h"
#include "ee/EEMap.h"
#include "ee/EEGameSound.h"
#include "ee/EEGraphics.h"
#include "ee/EETileCoordinate.h"
#include "lle/NESynchronousServer.h"
#include "ee/EEServer.h"
#include "ee/EEUserInterface.h"
#include "ee/EEPhysics.h"
#include "ee/EEMouse.h"
#include "ee/EEAction.h"
#include "ee/EEUIBSavedGroup.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEUIFMGMainGroup.h"
#include <locale.h>
#include "lle/UICheckBox.h"
#include "lle/UIStatusBar.h"
#include "lle/UIBlinkingButton.h"
#include "lle/SECD.h"
#include "lle/SEMixer.h"
#include "lle/NESynchronousClient.h"
#include "ee/EEClient.h"
#include "ee/EEWonNet.h"
#include "ee/EERenderObject.h"
#include "ee/EEROUserInterface.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEGameState.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEMusicManager.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEPathManager.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEArtificialIntelligence.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEMiniMap.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EESaveLoad.h"
#include "ee/EESMDialogMessage.h"
#include "lle/UIFormManager.h"
#include "ee/EEUIEChatLogEvents.h"
#include "ee/EECBUIListBox.h"
#include "ee/EECivilizationManager.h"
#include "ee/EECivilizationBuilder.h"
#include "ee/EEUIEPDCSEvents.h"
#include "ee/EEUIEWonNetServerSelectEvents.h"
#include "ee/EEUIFError.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEABootClientFromCanceledGame.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/RTSMousePointer.h"
#include "ee/EEStatisticsRecord.h"
#include "ee/EESETSEffectControls.h"
#include "lle/FSMemoryFile.h"
#include "ee/EEAQuickSaveLoad.h"
#include "ee/EEModOverride.h"
#include "ee/EEModCivilizations.h"
#include "ee/EEModEvents.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <typeinfo>
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPlane.h"
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "lle/GEModel.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAEManager.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EETown.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEAIRandom.h"
#include "ee/EEWheel.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUGGather.h"
#include "ee/EEAIPathSector.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include <vector>
#include "ee/EEGlobalConstants.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GEPolygonArray.h"
#include "lle/GEMaterial.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GELight.h"
#include "lle/UIAnchor.h"
#include "ee/RTSGraphics.h"
#include "ee/EERenderLists.h"
#include "ee/EEEffect.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEDoppelganger.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEUICSelectUnits.h"
#include "ee/EESEUICTriggerSelectUnits.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEAreaEffectKindIDs.h"
#include "lle/FSFile.h"
#include "ee/EETileLocation.h"
#include "ee/EEButtonObject.h"
#include "ee/EEFormation.h"
#include "ee/EEUICUnitIconBar.h"
#include "ee/EEUIFMGStatusBox.h"
#include "ee/EEUIFMGStatusButton.h"
#include "ee/EEUIEMGHotKeyStatusButton.h"
#include "ee/EECivilization.h"
#include "ee/EEGameVariant.h"
#include "ee/EEStringIDs.h"
#include <deque>
#include <map>
#include "lle/U2DPoint.h"
#include "lle/USingleton.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPResearchManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPDiplomacyManager.h"
#include "ee/EECPPlayerInteractionManager.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPExplorationManager.h"
#include "ee/EECPPersonnel.h"
#include "ee/EECPDefenseCommander.h"
#include "ee/EECPBuildManager.h"
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include <EEAIFunctionObjects.h>
#include "ee/EECalamityManager.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EETeam.h"
#include "ee/EEVictoryCondition.h"
#include "ee/EEVCWonder.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIPathArea.h"
#include "ee/EECPBehavior.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EECivilizationManager::ApplyUpgrade
// EECivilizationManager::ApplyUpgrade: the apply half of his patch_civ_powers
extern "C" {
typedef char (*has_civ_power_fn)(void *, void *, int);
typedef char (*apply_civ_attribute_fn)(void *, int, int);
}
static apply_civ_attribute_fn sHook_civ_powers_apply;
extern "C" bool (*sNext_civ_powers_apply)(EECivilizationManager*, unsigned short, long) __asm__(EE_MOD_DECORATED("?ApplyUpgrade@EECivilizationManager@@QEAA_NGJ@Z$next", "_ZN21EECivilizationManager12ApplyUpgradeEtl$next"));

// the original his hook calls, through the pointer his installer hands back (*apply_orig)
extern "C" {
static char civ_powers_apply_original(void *table, int attribute, int player_id)
{
    return sNext_civ_powers_apply(layer::obj<EECivilizationManager>(table), static_cast<unsigned short>(attribute), static_cast<long>(player_id)) ? 1 : 0;
}
}

// his installer's parameters. The has half is not served here: EECivPowersManager::HasPower is a function of Art of
// Conquest's module, not a marked function of the game, so his hook for it is never called and it gets no original
extern "C" int patch_civ_powers(has_civ_power_fn has, has_civ_power_fn *has_orig, apply_civ_attribute_fn apply, apply_civ_attribute_fn *apply_orig)
{
    (void)has;
    *has_orig = NULL;
    sHook_civ_powers_apply = apply;
    *apply_orig = civ_powers_apply_original;
    return 1;
}

// serves his cp_hook_apply (dll/engine/civ_powers.c): a power (38 to 60) is reported applied without being applied
bool EECivilizationManager::ApplyUpgrade(unsigned short inUpgrade, long inPlayer)
{
    if (sHook_civ_powers_apply == NULL)
        return sNext_civ_powers_apply(this, inUpgrade, inPlayer);
    return sHook_civ_powers_apply(layer::as<void *>(this), static_cast<int>(inUpgrade), static_cast<int>(inPlayer)) != 0;
}

// over: EEToHitTable::GetAttackFactor
extern "C" { typedef float (*damage_factor_fn)(int attacker_human, int target_human); }
static damage_factor_fn sHook_damage_tables;
extern "C" int patch_damage_tables(damage_factor_fn factor) { sHook_damage_tables = factor; return 1; }
extern "C" float (*sNext_damage_tables)(EEToHitTable*, long, EEUnitClass*, unsigned long, unsigned long) __asm__(EE_MOD_DECORATED("?GetAttackFactor@EEToHitTable@@QEAAMJPEAVEEUnitClass@@KK@Z$next", "_ZN12EEToHitTable15GetAttackFactorElP11EEUnitClassmm$next"));

// EEToHitTable::GetAttackFactor: his patch_damage_tables (damage_factor, damage.c): the game's early outs, then the
// plain table's entry times his factor in place of the game's choice among its three tables
float EEToHitTable::GetAttackFactor(long inKind, EEUnitClass* inClass, unsigned long inPlayer, unsigned long inTargetPlayer)
{
    if (sHook_damage_tables == NULL)
        return sNext_damage_tables(this, inKind, inClass, inPlayer, inTargetPlayer);
    if (!inClass->CanBeAttacked())
        return 0.0f;
    EEPlayer* thePlayer = gWorld.mPlayers[inPlayer];
    EEPlayer* theTarget = gWorld.mPlayers[inTargetPlayer];
    if (thePlayer == NULL || theTarget == NULL)
        return 0.0f;
    int theHuman = thePlayer->IsHuman() && inPlayer != 0;
    int theTargetHuman = theTarget->IsHuman() && inTargetPlayer != 0;
    return gU4E8708[inClass->mFamily][inKind] * sHook_damage_tables(theHuman, theTargetHuman);
}

// over: RTSTile::AddSight
// over: RTSTile::RemoveSight
// RTSTile::AddSight and RTSTile::RemoveSight: his patch_tile_sight (one installer, two hooks, every call of each;
// his hooks replace the two functions and call no original)
extern "C" { typedef void (*tile_sight_hook)(ee_tile *, ee_player *); }
static tile_sight_hook sHook_tile_sight_add;
static tile_sight_hook sHook_tile_sight_sub;
extern "C" int patch_tile_sight(tile_sight_hook add, tile_sight_hook sub) { sHook_tile_sight_add = add; sHook_tile_sight_sub = sub; return 2; }
extern "C" void (*sNext_tile_sight_add)(RTSTile*, EEPlayer*) __asm__(EE_MOD_DECORATED("?AddSight@RTSTile@@QEAAXPEAVEEPlayer@@@Z$next", "_ZN7RTSTile8AddSightEP8EEPlayer$next"));
extern "C" void (*sNext_tile_sight_sub)(RTSTile*, EEPlayer*) __asm__(EE_MOD_DECORATED("?RemoveSight@RTSTile@@QEAAXPEAVEEPlayer@@@Z$next", "_ZN7RTSTile11RemoveSightEP8EEPlayer$next"));

// his hook_sight_add
void RTSTile::AddSight(EEPlayer* inPlayer)
{
    if (sHook_tile_sight_add == NULL) {
        sNext_tile_sight_add(this, inPlayer);
        return;
    }
    sHook_tile_sight_add(layer::as<ee_tile *>(this), layer::as<ee_player *>(inPlayer));
}

// his hook_sight_sub
void RTSTile::RemoveSight(EEPlayer* inPlayer)
{
    if (sHook_tile_sight_sub == NULL) {
        sNext_tile_sight_sub(this, inPlayer);
        return;
    }
    sHook_tile_sight_sub(layer::as<ee_tile *>(this), layer::as<ee_player *>(inPlayer));
}

extern "C" int production_queue_entry(void)
{
    // one int per order: what our unit_get_queue_begin / unit_get_queue_end hand out
    return static_cast<int>(sizeof(int));
}

extern "C" void set_resolution(int w, int h, int force, int flag) {
    gUserInterface->ResizeGameScreen(layer::as<unsigned long>(w), layer::as<unsigned long>(h), force != 0, flag != 0);
}
