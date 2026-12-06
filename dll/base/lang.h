// THE C THE CODE IS WRITTEN IN: words for what C says unclearly (included before every part - eeaimod.c)

// internal: a function or variable at file level that only this DLL sees (C's static there: internal linkage - the
// DLL is one translation unit, so it is every part's, but no other module's). C gives static a second meaning
// inside a function - a variable that keeps its value between calls - and there it stays static. The build holds
// the line (scripts/build/style.py): static at file level, internal inside a function are refused.
#define internal static

// a function that takes a printf format: the compiler checks its calls' arguments against the format, as it does
// printf's (a %s given an int would crash, a %d given a float prints garbage - varargs pass it as a double)
#define PRINTF_LIKE(fmt, args) __attribute__((format(printf, fmt, args)))

// X86_THUNK(text): the body of a naked thunk, the x86 code a patched place in the game's code calls into (it reads
// the game's registers). OpenEE64's build (EE_MOD_NATIVE: 64-bit, no patched code) installs no thunk - their
// installers are left out there (docs/openee64.md) - so its body is a trap that no call reaches: ud2 on x86, brk on
// arm64 (Apple Silicon; a naked function holds only asm, so not __builtin_trap).
#if defined(EE_MOD_NATIVE) && defined(__aarch64__)
#define X86_THUNK(...) __asm__("brk #0")
#elif defined(EE_MOD_NATIVE)
#define X86_THUNK(...) __asm__("ud2")
#else
#define X86_THUNK(...) __asm__ volatile (__VA_ARGS__)
#endif
