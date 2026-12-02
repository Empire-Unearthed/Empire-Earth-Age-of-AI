// THE SAME MOD AND SETTINGS ON EVERY PC OF A MULTIPLAYER GAME (the player 2026-12-02: "thats desperatly needed anyways,
// so much shit that could cause a desync"). The game is lockstep: every PC simulates every unit and every AI, so what
// of the mod changes the simulation must be alike on every PC, or the game falls apart. Each PC's ageofai.ini is its
// own; what must be alike: the mod's build (its DLL file's bytes), the personalities (their files' bytes - every AI
// runs on every PC) and every key that isn't [local] (rows.h SETTING_LOCAL: the picture, the camera, the sound, the
// editor's tools, the interface, where files are; a [vanilla] key must be alike even there) - the AI's ([ai_base] and
// the difficulties'), [general]'s, the fixes'. They can't be swapped for one game: nearly all of them are read once at
// the program's start (a part's copy of its keys in its install, a hook installed or not), so the host's values sent
// at its Start would have changed few of them.
// Each PC in a multiplayer lobby sends its fingerprint of them to every PC (mps_lobby_tick: the lobby screen's
// refresh, a test's lobby step - again every 5 s, for whoever joins later): the hashes of the build, the personalities
// and the keys, and a byte per key (its values' hash: the keys that differ named). The host's Start (mapgen.c
// hook_lobby_check) is refused while another human's PC hasn't sent one - a PC without the mod, or with
// vanilla_compatible on - or its differs: the game's error box names the PC and what differs, and nobody's game starts.
// The Age of AI map options are the host's alone (mapgen.c's own message at its Start), [random_map] is left out here.
// Not with vanilla_compatible (the mod changes nothing of the game then; a PC without the mod knows no such message).
#define MPS_FORMAT 1
#define MPS_KEYS 400               // the per-key bytes a fingerprint holds
internal uint8_t g_mps_row[SETTING_N];   // 1: a key that must be alike (mps_install)
internal int g_mps_keys;           // how many
struct mps_fp {
    uint8_t format, spare;
    uint16_t keys;                 // the per-key bytes that follow (this build's g_mps_keys)
    uint32_t dll, persona, values; // FNV-1a of the DLL file, the personalities' files, the keys' values
    uint8_t key[MPS_KEYS];         // a byte of each key's values' hash, in rows.h's order
};
internal uint32_t (*g_mps_persona_hash)(void);   // the personalities' files (the wiring sets it: voice/persona.c)
internal struct {
    int on, lobby;                 // installed; in a multiplayer lobby since its activation
    DWORD sent;                    // this PC's fingerprint last sent (GetTickCount, 0 never this lobby)
    uint32_t dll;                  // the DLL file's hash (once)
    struct { int got; struct mps_fp fp; } pc[17];   // the fingerprints seen this lobby by sender slot (16: the host's, 0xFE); got 2 unreadable
    char refused[1200];            // the host's last refusal (its box's text)
} g_mps;

internal uint32_t mps_fnv(uint32_t h, const void *p, size_t n) {
    const uint8_t *b = p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
// a row's bytes in struct settings / settings_ai (rows.h kinds: settings.c SET_FIELD_*); a text's up to its end
internal int mps_size(const struct setting_row *r, const uint8_t *at) {
    switch (r->kind) {
    case SETK_STR: return (int)strnlen((const char *)at, (size_t)r->a);
    case SETK_STR_P: return 16 * r->a;   // (each slot's text is zero-filled after its end: settings.c reads them so)
    case SETK_FLAGS: return r->a * (int)sizeof(int);
    default: return 4;
    }
}
internal uint32_t mps_dll_hash(void) {
    HMODULE self = NULL;
    char path[MAX_PATH];
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(uintptr_t)mps_dll_hash, &self)
        || !GetModuleFileNameA(self, path, sizeof path)) return 0;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    uint32_t h = 2166136261u;
    static uint8_t buf[65536];
    DWORD got;
    while (ReadFile(f, buf, sizeof buf, &got, NULL) && got) h = mps_fnv(h, buf, got);
    CloseHandle(f);
    return h;
}
internal void mps_fp_make(struct mps_fp *fp) {
    memset(fp, 0, sizeof *fp);
    fp->format = MPS_FORMAT;
    if (!g_mps.dll) g_mps.dll = mps_dll_hash();
    fp->dll = g_mps.dll;
    fp->persona = g_mps_persona_hash ? g_mps_persona_hash() : 0;
    uint32_t all = 2166136261u;
    int k = 0;
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        if (!g_mps_row[i]) continue;
        uint32_t h = 2166136261u;
        for (int d = 0; d < (r->ai ? 3 : 1); d++) {   // (an [ai_base] key: every difficulty's)
            const uint8_t *at = (r->ai ? (const uint8_t *)&g_set_ai[d] : (const uint8_t *)&g_set) + r->off;
            h = mps_fnv(h, at, (size_t)mps_size(r, at));
        }
        all = mps_fnv(all, &h, 4);
        if (k < MPS_KEYS) fp->key[k] = (uint8_t)(h ^ h >> 8 ^ h >> 16 ^ h >> 24);
        k++;
    }
    fp->keys = (uint16_t)(k < MPS_KEYS ? k : MPS_KEYS);
    fp->values = all;
}

// IN A MULTIPLAYER LOBBY: this PC's fingerprint to every PC - now and every 5 s (the host keeps the latest by sender)
internal void mps_lobby_tick(void) {
    if (!g_mps.on || !g_mps.lobby || !game_server()) return;
    if (game_time()) { g_mps.lobby = 0; return; }   // (the game runs: the lobby is over - nothing more in its turns)
    DWORD now = GetTickCount();
    if (g_mps.sent && now - g_mps.sent < 5000) return;
    struct mps_fp fp;
    mps_fp_make(&fp);
    if (!mod_msg_send(MOD_MSG_FINGERPRINT, &fp, (int)sizeof fp)) return;
    if (!g_mps.sent && g_log) log_locked("# mp settings: this PC's fingerprint sent (dll %08X, personalities %08X, %d keys %08X)\n", fp.dll, fp.persona, fp.keys, fp.values);
    g_mps.sent = now ? now : 1;
}
internal void mps_fp_seen(int from, const uint8_t *data, int n) {
    int at = from == 0xFE ? 16 : from & 15;
    if (n != (int)sizeof(struct mps_fp) || data[0] != MPS_FORMAT) {
        if (g_log && g_mps.pc[at].got != 2) log_locked("# mp settings: a fingerprint not readable (from slot %d, %d bytes, format %d) - another build's\n", from, n, n > 0 ? data[0] : -1);
        g_mps.pc[at].got = 2;
        return;
    }
    if (!g_mps.pc[at].got && g_log) log_locked("# mp settings: the fingerprint of slot %d came\n", from);
    memcpy(&g_mps.pc[at].fp, data, sizeof(struct mps_fp));
    g_mps.pc[at].got = 1;
}
// a lobby set up (single player, host, joined): what came in an earlier one is not this one's
internal void mps_lobby_begin(int multiplayer) {
    g_mps.lobby = multiplayer;
    g_mps.sent = 0;
    memset(g_mps.pc, 0, sizeof g_mps.pc);
}

// THE HOST'S START: every other human's PC has sent a fingerprint like the host's own -> 1, else 0 and the box's text in
// g_mps.refused. humans: the lobby's
internal int mps_check(int humans) {
    struct mps_fp me;
    mps_fp_make(&me);
    int seen = 0, at = 0, cap = (int)sizeof g_mps.refused;
    char *o = g_mps.refused;
    o[0] = 0;
    for (int s = 0; s < 16 && at < cap - 80; s++) {
        if (!g_mps.pc[s].got) continue;
        seen++;
        const struct mps_fp *fp = &g_mps.pc[s].fp;
        if (g_mps.pc[s].got == 2 || fp->dll != me.dll || fp->keys != me.keys) { at += snprintf(o + at, (size_t)(cap - at), "\n%s %d: %s", word("mp_pc"), seen, word("mp_other_build")); continue; }
        if (fp->persona != me.persona) at += snprintf(o + at, (size_t)(cap - at), "\n%s %d: %s", word("mp_pc"), seen, word("mp_other_personalities"));
        if (fp->values == me.values) continue;
        at += snprintf(o + at, (size_t)(cap - at), "\n%s %d: %s", word("mp_pc"), seen, word("mp_other_settings"));
        int named = 0;
        for (int i = 0, k = 0; i < SETTING_N && at < cap - 40; i++) {
            if (!g_mps_row[i]) continue;
            if (k < me.keys && fp->key[k] != me.key[k]) at += snprintf(o + at, (size_t)(cap - at), "%s%s", named++ ? ", " : " ", k_settings[i].key);
            k++;
        }
    }
    if (seen < humans - 1 && at < cap - 80)
        at += snprintf(o + at, (size_t)(cap - at), "\n%s (%d / %d)", word("mp_no_fingerprint"), seen, humans - 1);
    if (g_log) log_locked("# mp settings: the host's Start - %d of %d other PCs' fingerprints%s%s\n", seen, humans - 1,
                          o[0] ? ", refused:" : ", all alike", o);
    return !o[0];
}
internal void *g_mps_box_vt[UI_ACTION_SLOTS];
internal void __thiscall mps_box_exec(void *action) {
    (void)action;
    static char text[1400];
    snprintf(text, sizeof text, "%s%s", word("mp_start_refused"), g_mps.refused);
    __attribute__((aligned(8))) uint8_t w[32];   // (as mp_block.c's box: a wstring's 16 bytes are too few)
    wstring_init_text(w, text);
    error_box(ui_manager(), w, 1, 0, NULL, 1);
    wstring_free(w);
}
// the Start button's check passed on a multiplayer game's host (mapgen.c hook_lobby_check): 0 refused, the box queued
internal int mps_host_start(int humans) {
    if (!g_mps.on || mps_check(humans)) return 1;
    ui_action_queue_own(g_mps_box_vt, (void *)mps_box_exec);
    return 0;
}
// the host's last Start refused here (a test's lobby presses it again: test/netgame.c)
internal int mps_refused(void) { return g_mps.refused[0] != 0; }

internal void mps_install(void) {
    for (int i = 0; i < SETTING_N; i++) g_mps_row[i] = lstrcmpA(k_settings[i].sec, "random_map") != 0;   // (the map options: mapgen.c's)
#define MPS_LOCAL(key) g_mps_row[SETTING_##key] = 0;
    SETTING_LOCAL(MPS_LOCAL)
#undef MPS_LOCAL
    g_mps_keys = 0;
    for (int i = 0; i < SETTING_N; i++) g_mps_keys += g_mps_row[i];
    if (g_set.vanilla_compatible) { if (g_log) fprintf(g_log, "# mp settings: off (vanilla_compatible)\n"); return; }
    mod_msg_on(MOD_MSG_FINGERPRINT, mps_fp_seen);
    g_mps.on = 1;
    if (g_log) fprintf(g_log, "# mp settings: %d keys must be alike on every PC of a multiplayer game%s\n", g_mps_keys,
                       g_mps_keys > MPS_KEYS ? " - MORE than a fingerprint names (MPS_KEYS)" : "");
}
