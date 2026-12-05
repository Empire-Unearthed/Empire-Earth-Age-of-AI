// Age of AI on OpenEE64: the names of his game/api/zone.c (and gen/zone.c) that are written by hand - those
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
#include "lle/USingleton.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEAEManager.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEAEMorale.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEUnitCollector.h"
#include "ee/EEAreaUtilities.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPBuildManager.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEAIRandom.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EEAIKindIDs.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" void **zone_get_sites_begin(const ee_zone *o)
{
    return layer::as<void **>(layer::obj<EECPResourceCenter>(o)->mUnits.data());
}

extern "C" void **zone_get_sites_end(const ee_zone *o)
{
    std::vector<EEUnit*>& theUnits = layer::obj<EECPResourceCenter>(o)->mUnits;
    return layer::as<void **>(theUnits.data() + theUnits.size());
}
