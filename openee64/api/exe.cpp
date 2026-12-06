// Age of AI on OpenEE64: the names of his game/api/exe.c that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <stdio.h>

// The start's log line about the build. On retail it named the exe build and checked the spec against the exe.
// OpenEE64 is the game's own code: there is no exe to recognise or check (ageofai_start sets g_exe_build = 0)
extern "C" void api_log(FILE *log)
{
    if (log != NULL)
        fprintf(log, "# build: OpenEE64 (the game's own code: no exe checked against the spec)\n");
}
