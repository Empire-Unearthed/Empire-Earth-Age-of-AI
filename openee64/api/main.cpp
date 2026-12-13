// Age of AI on OpenEE64: the module's start (ee/EEModNative.h). The game calls EEModMain once as the mods start, on
// its main thread, before its own data is loaded; it hands the mod's folder to the C side (dll/eeaimod.c
// ageofai_start), whose install() sets the mod up as the retail DLL's does: its settings from ageofai\ageofai.ini in
// the mod's folder, and its hooks through the installers, which here store the hook for the layer's overrides of the
// game's functions (api/gen/*.cpp, api/*.cpp). docs/openee64.md
#include <windows.h>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "lle/LowLevelEngine.h"
#include "ee/EEModManager.h"
#include "ee/EEModNative.h"
#include "ee/EEModProperties.h"
#include "platform/PlatString.h"
#if !defined(_WIN32)
#include "platform/PlatPath.h"
#endif

extern "C" int ageofai_start(const char* inModDirectory);   // dll/eeaimod.c

#if !defined(_WIN32)
// his base/os.h's file functions on Linux and macOS: a path of his (the game's form: a volume, backslashes, any letter
// case) as the native path it names, by the game's own mapping (OpenEE64's exported PlatPathToNative: the volume's
// directory, '/', each existing part found in any case). Its length, 0 when it does not fit or names nothing
extern "C" int os_host_native_path(const char* inPath, char* outNative, int inCapacity)
{
    if (inPath == NULL || outNative == NULL || inCapacity <= 0)
        return 0;
    uint32_t theLength = PlatPathToNative(inPath, outNative, static_cast<uint32_t>(inCapacity));
    return theLength > 0 && theLength < static_cast<uint32_t>(inCapacity) ? static_cast<int>(theLength) : 0;
}
#endif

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

// the game's synced files (mod.ini's Sync; ee/EEModSync.h: the host's in a game with other players, this PC's own
// else), as his dll/eeaimod.c game_synced_personalities mounts them at every game's start: how many, -1 none (no game
// made since the last, the mod has no Sync)
extern "C" long ageofai_synced_count(void)
{
    if (layer::gModHost == NULL || layer::gMod == NULL)
        return -1;
    return layer::gModHost->mCountSyncedFiles(*layer::gMod);
}

// the inIndex-th one's path below the mod's folder ('/' between its parts) into outPath -> its length, 0 past the last
// or when it does not fit
extern "C" int ageofai_synced_name(long inIndex, char* outPath, int inSize)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inIndex < 0 || inSize <= 0)
        return 0;
    unsigned long theLength = layer::gModHost->mGetSyncedFileName(*layer::gMod, static_cast<unsigned long>(inIndex),
                                                                    outPath, static_cast<unsigned long>(inSize));
    return theLength > 0 && theLength < static_cast<unsigned long>(inSize) ? static_cast<int>(theLength) : 0;
}

// the inIndex-th one's bytes, at most inSize of them into outData (NULL: none) -> its size, -1 past the last
extern "C" long ageofai_synced_read(long inIndex, void* outData, long inSize)
{
    unsigned long theSize = 0;
    if (layer::gModHost == NULL || layer::gMod == NULL || inIndex < 0
        || !layer::gModHost->mReadSyncedFile(*layer::gMod, static_cast<unsigned long>(inIndex), outData,
                                             static_cast<unsigned long>(inSize > 0 ? inSize : 0), &theSize))
        return -1;
    return static_cast<long>(theSize);
}

// his safe point (dll/test/control.c safe_point, retail's pass of the simulation loop) as a handler of the game's
// tick_end (ee/EEModEvents.h: after each tick's flush, on the simulation's thread, under the world's write lock) ->
// 1 when the host took it. The host takes it only while EEModMain runs: his install() asks then
extern "C" int ageofai_on_tick_end(void (*inFunction)(void))
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inFunction == NULL)
        return 0;
    return layer::gModHost->mOn(*layer::gMod, "tick_end", reinterpret_cast<EEModFunction>(inFunction)) ? 1 : 0;
}

// his saved state (dll/persist.c: the bytes retail writes beside a save as .ageofai) in the saved game itself
// (ee/EEModSavedState.h): his writer gives the bytes in memory of his own (malloc; NULL: none), his reader takes the
// save's (NULL and 0 when it holds none). 1 when the host took the two, asked as tick_end is
extern "C" {
typedef uint8_t* (*ageofai_save_state_fn)(size_t* outSize);
typedef void (*ageofai_load_state_fn)(const uint8_t* inState, size_t inSize);
}
static ageofai_save_state_fn sSaveState;
static ageofai_load_state_fn sLoadState;
static void WriteState(std::vector<unsigned char>& outState)
{
    size_t theSize = 0;
    uint8_t* theBytes = sSaveState(&theSize);
    if (theBytes != NULL)
        outState.assign(theBytes, theBytes + theSize);
    free(theBytes);
}
static void ReadState(const unsigned char* inState, unsigned long inSize)
{
    sLoadState(inState, inState != NULL ? static_cast<size_t>(inSize) : 0);
}
extern "C" int ageofai_keep_saved_state(ageofai_save_state_fn inSave, ageofai_load_state_fn inLoad)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inSave == NULL || inLoad == NULL)
        return 0;
    sSaveState = inSave;
    sLoadState = inLoad;
    return layer::gModHost->mKeepSavedState(*layer::gMod, &WriteState, &ReadState) ? 1 : 0;
}

// whether the scenario editor is open (no game runs: a save there is its scenario's, which keeps no AI's state)
extern "C" int ageofai_in_scenario_editor(void)
{
    return EEModIsInScenarioEditor() ? 1 : 0;
}

// THE DIPLOMACY SCREEN'S GLUE (diplomacy_glue.h): a whole-number property of each player declared for the mod (its
// field, -1 refused - logged by the host), read and written in a simulation handler; a text for the Lua screen's
// ee.ui.on_text (any thread); a handler of frame_shown (the graphics thread, the game paused or not). The
// declarations and the handler only while EEModMain runs, as the host takes them
extern "C" long ageofai_declare_player_whole(const char* inName)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inName == NULL)
        return -1;
    return layer::gModHost->mDeclareProperty(*layer::gMod, kModPropertyPlayer, inName, kModPropertyWhole, 0.0);
}

extern "C" double ageofai_property_get(long inField, long inOwner)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inField < 0)
        return 0.0;
    return layer::gModHost->mGetProperty(*layer::gMod, inField, inOwner);
}

extern "C" int ageofai_property_set(long inField, long inOwner, double inValue)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inField < 0)
        return 0;
    return layer::gModHost->mSetProperty(*layer::gMod, inField, inOwner, inValue) ? 1 : 0;
}

// (his texts are the game's code page, as its names and his words are; a script's are UTF-8)
extern "C" void ageofai_post_text(const char* inKey, const char* inText, long inLength)
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inKey == NULL)
        return;
    std::string theText = PlatTextToUTF8(std::string(inText != NULL && inLength > 0 ? inText : "",
                                                     inText != NULL && inLength > 0 ? static_cast<size_t>(inLength) : 0)
                                             .c_str());
    layer::gModHost->mPostText(*layer::gMod, inKey, theText.c_str(), static_cast<unsigned long>(theText.size()));
}

extern "C" int ageofai_on_frame_shown(void (*inFunction)(float))
{
    if (layer::gModHost == NULL || layer::gMod == NULL || inFunction == NULL)
        return 0;
    return layer::gModHost->mOn(*layer::gMod, "frame_shown", reinterpret_cast<EEModFunction>(inFunction)) ? 1 : 0;
}

extern "C" void ageofai_diplomacy_start(void);   // diplomacy_glue.h

EE_MOD_EXPORT long EEModMain(const EEModHost* inHost, const EEMod& inMod)
{
    layer::gModHost = inHost;
    layer::gMod = &inMod;
#if !defined(_WIN32)
    // Linux and macOS: the folder as the native path it names, which his file functions take as it is (a native
    // absolute path maps to itself); the game's form only where it names nothing the mapping knows
    std::string theDirectory(4096, '\0');
    int theLength = os_host_native_path(inMod.mDirectory.c_str(), &theDirectory[0],
                                        static_cast<int>(theDirectory.size()));
    theDirectory.resize(theLength > 0 ? static_cast<size_t>(theLength) : 0);
    long theResult = ageofai_start(theLength > 0 ? theDirectory.c_str() : inMod.mDirectory.c_str());
#else
    long theResult = ageofai_start(inMod.mDirectory.c_str());
#endif
    if (theResult == 0)
        ageofai_diplomacy_start();
    return theResult;
}
