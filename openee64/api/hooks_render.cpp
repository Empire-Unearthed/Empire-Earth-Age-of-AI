// Age of AI on OpenEE64: of his game/api/hooks.c (and gen/hooks.c), the override of the render list's fill, apart
// from hooks.cpp: it needs the render object's own unit's headers, which clash with that file's (docs/openee64.md).
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GEPolygonArray.h"
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GELight.h"
#include "lle/GEBitmap.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"
#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderLists.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEDoppelganger.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEUICSelectUnits.h"
#include "ee/EESEUICTriggerSelectUnits.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEMusicManager.h"
#include "ee/EEPhysics.h"
#include "ee/EEMouse.h"
#include "ee/EEAreaEffectKindIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EERenderObject::FillUnit
// EERenderObject::FillUnit: his patch_draw_record_fill
// his draw record (float *record) is the EERenderUnit's address: his code reads its GETransformation, the 16 floats
// it starts with (+0x00), and passes the rest on - an address, not a run of numbers past them
extern "C" { typedef void (*draw_record_fill_hook)(void *, ee_unit *, float *, void *, void *); }
static draw_record_fill_hook sHook_draw_record_fill;
extern "C" int patch_draw_record_fill(draw_record_fill_hook h) { sHook_draw_record_fill = h; return 1; }
extern "C" void (*sNext_draw_record_fill)(EERenderObject*, EEUnit*, EERenderUnit*, EERenderUnitMap&, EERenderFrameInfo&) __asm__(EE_MOD_DECORATED("?FillUnit@EERenderObject@@QEAAXPEAVEEUnit@@PEAUEERenderUnit@@AEAV?$EERenderList@UEERenderUnit@@@@AEAUEERenderFrameInfo@@@Z$next", "_ZN14EERenderObject8FillUnitEP6EEUnitP12EERenderUnitR12EERenderListIS2_ER17EERenderFrameInfo$next"));
void EERenderObject::FillUnit(EEUnit* inUnit, EERenderUnit* outUnit, EERenderUnitMap& ioMap, EERenderFrameInfo& ioInfo)
{
    if (sHook_draw_record_fill == NULL) {
        sNext_draw_record_fill(this, inUnit, outUnit, ioMap, ioInfo);
        return;
    }
    sHook_draw_record_fill(layer::as<void *>(this), layer::as<ee_unit *>(inUnit), reinterpret_cast<float *>(outUnit),
                           layer::give<void *>(ioMap), layer::give<void *>(ioInfo));
}
extern "C" void draw_record_fill(void *collection, ee_unit *u, float *record, void *p3, void *p4)
{
    sNext_draw_record_fill(layer::obj<EERenderObject>(collection), layer::arg(u),
                           reinterpret_cast<EERenderUnit*>(record), layer::arg(p3), layer::arg(p4));
}
