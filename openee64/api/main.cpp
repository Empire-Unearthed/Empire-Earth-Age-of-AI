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
// made since the last, the mod has no Sync). An OpenEE64 without them (its public releases up to 2026-12-06 have
// no ee/EEModSync.h): none, ever - the mod reads its personalities from its own folder, as before a game's set
#if __has_include("ee/EEModSync.h")
#define AGEOFAI_SYNCED_FILES 1
#else
#define AGEOFAI_SYNCED_FILES 0
#endif
extern "C" long ageofai_synced_count(void)
{
#if AGEOFAI_SYNCED_FILES
    if (layer::gModHost == NULL || layer::gMod == NULL)
        return -1;
    return layer::gModHost->mCountSyncedFiles(*layer::gMod);
#else
    return -1;
#endif
}

// the inIndex-th one's path below the mod's folder ('/' between its parts) into outPath -> its length, 0 past the last
// or when it does not fit
extern "C" int ageofai_synced_name(long inIndex, char* outPath, int inSize)
{
#if AGEOFAI_SYNCED_FILES
    if (layer::gModHost == NULL || layer::gMod == NULL || inIndex < 0 || inSize <= 0)
        return 0;
    unsigned long theLength = layer::gModHost->mGetSyncedFileName(*layer::gMod, static_cast<unsigned long>(inIndex),
                                                                    outPath, static_cast<unsigned long>(inSize));
    return theLength > 0 && theLength < static_cast<unsigned long>(inSize) ? static_cast<int>(theLength) : 0;
#else
    (void)inIndex; (void)outPath; (void)inSize;
    return 0;
#endif
}

// the inIndex-th one's bytes, at most inSize of them into outData (NULL: none) -> its size, -1 past the last
extern "C" long ageofai_synced_read(long inIndex, void* outData, long inSize)
{
#if AGEOFAI_SYNCED_FILES
    unsigned long theSize = 0;
    if (layer::gModHost == NULL || layer::gMod == NULL || inIndex < 0
        || !layer::gModHost->mReadSyncedFile(*layer::gMod, static_cast<unsigned long>(inIndex), outData,
                                             static_cast<unsigned long>(inSize > 0 ? inSize : 0), &theSize))
        return -1;
    return static_cast<long>(theSize);
#else
    (void)inIndex; (void)outData; (void)inSize;
    return -1;
#endif
}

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
    return ageofai_start(theLength > 0 ? theDirectory.c_str() : inMod.mDirectory.c_str());
#else
    return ageofai_start(inMod.mDirectory.c_str());
#endif
}
