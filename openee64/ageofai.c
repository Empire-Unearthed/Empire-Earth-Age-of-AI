// Age of AI on OpenEE64: the mod's one C translation unit, as the retail build's dll/eeaimod.c, which it includes
// whole (module.build's Include = ../dll). EE_MOD_NATIVE is set by OpenEE64's native module step: eeaimod.c and
// dll/game/api/api.c take the OpenEE64 side where it differs (docs/openee64.md).
#include <windows.h>

// The Windows SDK's rpcndr.h (through windows.h) makes "small" a char: mingw's, his compiler's, does not, and his code
// names variables so
#undef small

// 64-bit Windows: his diagnostics (the crash handler, the watch, the hold profile) read a thread's registers by their
// 32-bit names, and two window slots that hold a pointer by theirs; here the same registers and slots by their x64
// names. (Linux and macOS have neither: those files wait on his base/os.h, docs/openee64.md.)
#if defined(_WIN64)
#define Eip Rip
#define Esp Rsp
#define Ebp Rbp
#define Eax Rax
#define Ebx Rbx
#define Ecx Rcx
#define Edx Rdx
#define Esi Rsi
#define Edi Rdi
#define GCL_HBRBACKGROUND GCLP_HBRBACKGROUND
#define GWL_WNDPROC GWLP_WNDPROC
#endif

#include "eeaimod.c"

// His API's functions that nothing here gives a body yet: each logs its first call and returns zeros
// (scripts/build/gen_openee64.py, docs/openee64.md "Without a body")
#include "api/gen/missing.h"


// The diplomacy screen's glue to the Lua screen (diplomacy.lua): its mailbox of treaties into treaty.c, its texts out
// of his talk and treaties (docs/openee64.md "The diplomacy screen")
#include "diplomacy_glue.h"

// The income shares taken at the tick's end, from the game's statistics of what each player gathered (retail takes them
// in the stock add's hooks by the call's return address; docs/openee64.md "Income shares")
#include "shares_glue.h"
