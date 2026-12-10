// Age of AI on OpenEE64: the names of his game/api/exe.c that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "ee/EEModData.h"
#include "ee/EEModManager.h"

// the running mods (Mods/EEModManager.cpp), which its header declares for the game's own units: a module reaches a
// variable of the game's through its import (ee/EEModData.h)
extern EE_DATA EEModManager gModManager;

// The start's log line about the build. On retail it named the exe build and checked the spec against the exe.
// OpenEE64 is the game's own code: there is no exe to recognise or check (ageofai_start sets g_exe_build = 0)
extern "C" void api_log(FILE *log)
{
    if (log != NULL)
        fprintf(log, "# build: OpenEE64 (the game's own code: no exe checked against the spec)\n");
}

// Art of Conquest's mod (src/Art of Conquest/Mod/mod.ini's Id)
static const char* const kArtOfConquestID = "unearthed.aoc";

// his build_is: which build's code runs, "ee" or "aoc". On retail the exe tells; on OpenEE64 the game is the 2017
// update's code, and Art of Conquest's rewrites, units and rules are its mod's (its module's overrides of the game's
// functions, its tables): "aoc" while that mod runs, wherever it stands in the load order. The running mods are fixed
// before any module starts (EEModManager::Startup), so the answer is the session's, asked once
extern "C" int build_is(const char *name)
{
    static const bool sArtOfConquest = gModManager.FindActive(kArtOfConquestID) != NULL;
    return strcmp(name, sArtOfConquest ? "aoc" : "ee") == 0;
}
