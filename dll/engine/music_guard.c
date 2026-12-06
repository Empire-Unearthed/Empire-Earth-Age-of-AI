// THE MUSIC THREAD'S FREED SEGMENT STATE: the engine's music thread (Low-Level Engine.dll SEConductor::EventHandler)
// takes DirectMusic's notifications; on a segment's (a piece started, ended, looped) it QueryInterface's the message's
// punkUser for its IDirectMusicSegmentState, asks that for its segment (GetSegment, to find the piece's score id for
// the game's music callback) and releases it. A test game (2026-11-30, minute 8, the 2017 update; once in 3,546 logs of
// a week) crashed there: the state was freed - its first dword a heap address, not a function table - and GetSegment
// jumped into the heap (c0000096 called from LLE+0x580C1). The engine's own calls on the conductor all hold its lock
// and its references are balanced (it even leaks the segment GetSegment AddRef's): the state was freed under the
// pending notification inside DirectMusic (dmime.dll) or by the game's music side - not known which.
// Both calls go through a check now: an object's function table and the slot called must lie in a loaded module's
// image (a COM object's always do, freed memory's don't). A bad one: no GetSegment (the piece unnamed: the callback
// gets -1, as for a piece the engine doesn't know) and no Release (it is freed already), and a notice. It narrows the
// race, it can't close it: the state may still go between the check and the call.
#ifdef _WIN32
internal volatile LONG g_music_bad;
internal int music_com_ok(void *obj, int slot) {
    HMODULE m;
    const DWORD f = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
    if (!mem_readable(obj, 4)) return 0;
    void **vt = *(void ***)obj;
    return mem_readable(vt + slot, 4) && GetModuleHandleExA(f, (LPCSTR)(void *)vt, &m)
        && GetModuleHandleExA(f, (LPCSTR)vt[slot], &m);
}
internal void music_bad(void *obj, const char *what) {
    LONG n = InterlockedIncrement(&g_music_bad);
    notice("music", "the music's segment state %p was freed (its table %p) - its %s left out (%ld so far)", obj,
           mem_readable(obj, 4) ? *(void **)obj : NULL, what, (long)n);
}
__attribute__((used)) long __cdecl music_get_segment(void *state, void **seg) {
    static volatile LONG first;
    if (!InterlockedExchange(&first, 1) && g_log)
        fprintf(g_log, "# music guard: the first segment notification checked - its state %s\n", music_com_ok(state, 4) ? "whole" : "freed");
    if (music_com_ok(state, 4)) return ((long (__stdcall *)(void *, void **))(*(void ***)state)[4])(state, seg);
    music_bad(state, "GetSegment");
    return (long)0x80004003;   // E_POINTER; *seg stays the handler's 0: the piece unnamed
}
__attribute__((used)) void __cdecl music_release(void *state) {
    if (music_com_ok(state, 2)) ((unsigned long (__stdcall *)(void *))(*(void ***)state)[2])(state);
    else music_bad(state, "Release");
}
// in place of `push edx; push eax; call [ecx+0x10]` (eax the state, edx where its segment goes) and of
// `mov ecx,[eax]; push eax; call [ecx+8]` (eax the state): the C functions keep ebx, esi, edi as the handler needs
__attribute__((naked, used)) void music_get_segment_thunk(void) {
    X86_THUNK("pushl %edx\n\t"
            "pushl %eax\n\t"
            "call _music_get_segment\n\t"
            "addl $8, %esp\n\t"
            "ret");
}
__attribute__((naked, used)) void music_release_thunk(void) {
    X86_THUNK("pushl %eax\n\t"
            "call _music_release\n\t"
            "addl $4, %esp\n\t"
            "ret");
}
internal void music_guard_install(void) {
    if (!patch_music_guard((void *)music_get_segment_thunk, (void *)music_release_thunk) && g_log)
        fprintf(g_log, "# music guard: the music thread's segment lookup not as expected - not guarded\n");
}
#else
// Linux and macOS have no Low-Level Engine.dll music thread, no DirectMusic and no loaded module to check a table by
internal void music_guard_install(void) {}
#endif
