// CHARACTERS AND CASE: what a letter is, and texts compared without their case, alike on every PC. The retail DLL
// asks the C runtime (<ctype.h>, _stricmp) and Windows (lstrcmpiA); OpenEE64's builds (EE_MOD_NATIVE: Windows,
// Linux and macOS alike) answer here, from fixed rules instead of a library's locale - a personality's names, a
// file's order and a setting's key must read the same on every system of a multiplayer game.
// The retail DLL's runtime (the UCRT, its own copy of the C library's state: the game's setlocale is MSVCRT's) runs
// in the "C" locale - nothing calls setlocale on it - so its character classes and _stricmp know ASCII only; the
// x_ classes and fold_icmp_ascii are exactly that. lstrcmpiA (os_strcmpi) folds the letters of the user's code
// page too (an umlaut's capital is its small letter): fold_icmp is that for Windows-1252, the code page of the
// game's languages, byte by byte (not Windows' word order: a hyphen or an apostrophe weighs as its byte).

#ifdef EE_MOD_NATIVE

// the script lexer's character classes: ASCII, as the "C" locale has them (a byte above 0x7F is none of them)
internal inline int x_isdigit(int c) { return (unsigned)c - '0' < 10u; }
internal inline int x_isupper(int c) { return (unsigned)c - 'A' < 26u; }
internal inline int x_islower(int c) { return (unsigned)c - 'a' < 26u; }
internal inline int x_isalpha(int c) { return x_isupper(c) || x_islower(c); }
internal inline int x_isalnum(int c) { return x_isalpha(c) || x_isdigit(c); }
internal inline int x_isxdigit(int c) { return x_isdigit(c) || (unsigned)c - 'a' < 6u || (unsigned)c - 'A' < 6u; }
internal inline int x_isspace(int c) { return c == ' ' || (unsigned)c - '\t' < 5u; }   // \t \n \v \f \r
internal inline int x_ispunct(int c) { return (unsigned)c - 0x21u < 0x5Eu && !x_isalnum(c); }   // ! to ~
internal inline int x_tolower(int c) { return x_isupper(c) ? c + 32 : c; }
internal inline int x_toupper(int c) { return x_islower(c) ? c - 32 : c; }

// Windows-1252's case pairs: A-Z, 0xC0-0xDE with 0xE0-0xFE (0xD7 and 0xF7, the multiplication and division signs,
// are none), 0x8A/0x9A, 0x8C/0x9C, 0x8E/0x9E and 0x9F/0xFF; every other byte is itself
internal inline unsigned fold_lower(unsigned c) {
    if (c - 'A' < 26u || (c - 0xC0u < 0x1Fu && c != 0xD7u)) return c + 32u;
    if (c == 0x8Au || c == 0x8Cu || c == 0x8Eu) return c + 16u;
    return c == 0x9Fu ? 0xFFu : c;
}
internal inline unsigned fold_upper(unsigned c) {
    if (c - 'a' < 26u || (c - 0xE0u < 0x1Fu && c != 0xF7u)) return c - 32u;
    if (c == 0x9Au || c == 0x9Cu || c == 0x9Eu) return c - 16u;
    return c == 0xFFu ? 0x9Fu : c;
}
// a NULL text before every other, as lstrcmpiA has it; -1, 0 or 1
internal inline int fold_null(const char *a, const char *b) { return a == b ? 0 : !a ? -1 : 1; }
// two texts compared with Windows-1252's letters folded to small ones, byte by byte unsigned (os_strcmpi)
internal inline int fold_icmp(const char *a, const char *b) {
    if (!a || !b) return fold_null(a, b);
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (;; x++, y++) {
        unsigned p = fold_lower(*x), q = fold_lower(*y);
        if (p != q) return p < q ? -1 : 1;
        if (!p) return 0;
    }
}
// the same with ASCII's letters folded only, at most n bytes: the "C" locale's _stricmp, _strnicmp
internal inline int fold_nicmp_ascii(const char *a, const char *b, size_t n) {
    if (!a || !b) return fold_null(a, b);
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (; n; x++, y++, n--) {
        unsigned p = (unsigned)x_tolower(*x), q = (unsigned)x_tolower(*y);
        if (p != q) return p < q ? -1 : 1;
        if (!p) return 0;
    }
    return 0;
}
internal inline int fold_icmp_ascii(const char *a, const char *b) { return fold_nicmp_ascii(a, b, (size_t)-1); }
// one total order of names, the same on every file system: Windows-1252's letters folded to capitals (NTFS lists a
// folder by its names in capitals, so an ASCII name sorts where Windows puts it), two names alike so then by their
// bytes (a case-sensitive file system may hold both)
internal inline int fold_order(const char *a, const char *b) {
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    for (;; x++, y++) {
        unsigned p = fold_upper(*x), q = fold_upper(*y);
        if (p != q) return p < q ? -1 : 1;
        if (!p) break;
    }
    int c = strcmp(a, b);
    return c < 0 ? -1 : c > 0;
}

#else

#define x_isdigit(c) isdigit(c)
#define x_isupper(c) isupper(c)
#define x_islower(c) islower(c)
#define x_isalpha(c) isalpha(c)
#define x_isalnum(c) isalnum(c)
#define x_isxdigit(c) isxdigit(c)
#define x_isspace(c) isspace(c)
#define x_ispunct(c) ispunct(c)
#define x_tolower(c) tolower(c)
#define x_toupper(c) toupper(c)

#endif
