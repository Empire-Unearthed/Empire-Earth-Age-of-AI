// Age of AI on OpenEE64: the module's start (ee/EEModNative.h). The game calls EEModMain once as the mods start, on
// its main thread, before its own data is loaded; it hands the mod's folder to the C side (dll/eeaimod.c
// ageofai_start), whose install() sets the mod up as the retail DLL's does: its settings from ageofai\ageofai.ini in
// the mod's folder, and its hooks through the installers, which here store the hook for the layer's overrides of the
// game's functions (api/gen/*.cpp, api/*.cpp). docs/openee64.md
#include <windows.h>
#include <string>

#include "lle/LowLevelEngine.h"
#include "ee/EEModManager.h"
#include "ee/EEModNative.h"

extern "C" int ageofai_start(const char* inModDirectory);   // dll/eeaimod.c

// the host and the mod, for a registration his install() asks for (api/messages.cpp mod_msg_install): the host takes
// one only while EEModMain runs, and the game keeps the mod for the session
namespace layer {
const EEModHost* gModHost;
const EEMod* gMod;
}

// his settings' key on the Mods page (dll/settings/settings.c g_set_mod): its value as the page keeps it (the player's,
// else config.ini's default) into out; 0 when the page has no such key or the value does not fit
extern "C" int ageofai_mod_setting(const char* inKey, char* outText, int inSize)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inSize <= 0)
        return 0;
    unsigned long theLength = layer::gModHost->mGetSetting(*layer::gMod, inKey, outText, static_cast<unsigned long>(inSize));
    return theLength > 0 && theLength < static_cast<unsigned long>(inSize) ? 1 : 0;
}

EE_MOD_EXPORT long EEModMain(const EEModHost* inHost, const EEMod& inMod)
{
    layer::gModHost = inHost;
    layer::gMod = &inMod;
    return ageofai_start(inMod.mDirectory.c_str());
}
