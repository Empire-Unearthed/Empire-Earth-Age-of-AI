// THE AI'S MEMORY (the player 2026-12-13: "i think opinion isnt enough anymore, a single value that gets added and
// substracted. how about a log? events get added, and fade out over time with their importance?"). An AI's opinion of
// a player (g_opinion[ai][j], -100..100: its decisions and its texts read it) is made of what happened between them:
// every change an event of a kind (op_event), booked into the pair's totals by kind (g_mem.part: the reasons, the
// diplomacy screen's "Why:" and the pipe's diplo why) and into one log of the last MEM_N events (g_mem.e: when, who,
// how much). The minute's drift (diplo_tick) is booked by its parts into the totals only: allied, at war, a common
// enemy, a negative opinion forgiven.
// STEP 1 (now): the number is what it was before the memory - each event adds its points at once, the clamp at
// +-100 as ever (what it cut off: OP_LIMIT), nothing fades but by the forgiveness. Next the opinion worked out from
// the log, each kind fading by its weight and the personality's traits. Included by eeaimod.c before diplo.c.
enum {
    OP_START,           // the first look: allied 20, at war -10
    OP_PEACE,           // peace made with it
    OP_ALLIANCE,        // an alliance made with it
    OP_WAR,             // it declared war
    OP_BETRAYAL,        // it declared war after their alliance had held (two minutes)
    OP_TRIBUTE,         // its tribute (n: the resources)
    OP_DEAL,            // a treaty made with it
    OP_REFUSED,         // it refused the AI's proposal or standing offer
    OP_SPARED,          // it accepted the AI's capitulation
    OP_SURRENDER,       // it capitulated to the AI (n: the tribute's worth in points)
    OP_BETRAYED_OTHER,  // it broke an alliance with another (reputation)
    OP_LORD_BETRAYED,   // its lord turned on it (the AI was its vassal)
    OP_ALLIED_TIME,     // the minute's drift: allied
    OP_WAR_TIME,        // ... at war
    OP_COMMON_ENEMY,    // ... at war with the AI's strongest enemy too
    OP_FORGIVEN,        // ... a negative opinion forgiven (its forgiveness)
    OP_LIMIT,           // what the clamp at +-100 cut off
    OP_KINDS
};
internal const char *const k_op_word[OP_KINDS] = {
    "mem_start", "mem_peace", "mem_alliance", "mem_war", "mem_betrayal", "mem_tribute", "mem_deal", "mem_refused",
    "mem_spared", "mem_surrender", "mem_betrayed_other", "mem_lord_betrayed", "mem_allied_time", "mem_war_time",
    "mem_common_enemy", "mem_forgiven", ""
};
#define MEM_N 1024
// saved with the game (a save from before it: the totals 0 - the difference to the opinion is "earlier", mem_why)
internal struct {
    float part[16][16][OP_KINDS];   // [ai][j]: the points of each kind in g_opinion[ai][j] (their sum)
    struct { uint32_t t; float pts; int32_t n; uint8_t kind, ai, j, pad; } e[MEM_N];   // the log (a ring)
    uint32_t next;
} g_mem;
internal float g_opinion[16][16];

internal void mem_reset(void) {
    memset(&g_mem, 0, sizeof g_mem);
    memset(g_opinion, 0, sizeof g_opinion);
}
// ai's opinion of j changed by d, clamped as ever; the change booked as kind
internal float op_apply(int ai, int j, float d) {
    float was = g_opinion[ai][j], v = was + d;
    g_opinion[ai][j] = v < -100 ? -100 : v > 100 ? 100 : v;
    float got = g_opinion[ai][j] - was;
    if (v < -100 || v > 100) g_mem.part[ai][j][OP_LIMIT] += got - d;   // (only a clamp: not the floats' rounding)
    return got;
}
// AN EVENT: AI ai's opinion of j changes by d (n: its size - a tribute's resources)
internal void op_event(int kind, int ai, int j, float d, int n) {
    float got = op_apply(ai, j, d);
    g_mem.part[ai][j][kind] += d;
    uint32_t i = g_mem.next++ % MEM_N, now = game_time();
    g_mem.e[i].t = now ? now : 1;
    g_mem.e[i].pts = got;
    g_mem.e[i].n = n;
    g_mem.e[i].kind = (uint8_t)kind, g_mem.e[i].ai = (uint8_t)ai, g_mem.e[i].j = (uint8_t)j;
}
// the first look: the opinion set, its totals begun anew
internal void op_start(int ai, int j, float v) {
    g_opinion[ai][j] = v;
    memset(g_mem.part[ai][j], 0, sizeof g_mem.part[ai][j]);
    g_mem.part[ai][j][OP_START] = v;
}
// the minute's drift: its parts (OP_ALLIED_TIME .. OP_FORGIVEN) and their sum d, added at once as before
internal void op_drift(int ai, int j, const float *parts, float d) {
    op_apply(ai, j, d);
    for (int k = 0; k < 4; k++) g_mem.part[ai][j][OP_ALLIED_TIME + k] += parts[k];
}
// WHY: ai's opinion of j in its largest reasons, "Alliance +20, time allied +12, tribute +6" - those of at least a
// point, at most max, largest first; the rest of the number not booked by kind (a save from before the memory, the
// clamp, the floats' sums) as "earlier" when it is a point or more. "" none
internal void mem_why(char *out, int cap, int ai, int j, int max) {
    out[0] = 0;
    if (ai < 1 || ai > 15 || j < 1 || j > 15) return;
    const float *p = g_mem.part[ai][j];
    float sum = 0, rest;
    int used[OP_KINDS + 1] = { 0 }, o = 0;
    for (int k = 0; k < OP_KINDS; k++) sum += p[k];
    rest = g_opinion[ai][j] - sum;
    for (int shown = 0; shown < max; shown++) {
        int best = -1;
        float bv = 0;
        for (int k = 0; k <= OP_KINDS; k++) {
            float v = k == OP_KINDS ? rest : k == OP_LIMIT ? 0 : p[k];
            if (!used[k] && fabsf(v) >= 0.5f && fabsf(v) > fabsf(bv)) best = k, bv = v;
        }
        if (best < 0 || o >= cap - 8) break;
        used[best] = 1;
        o += snprintf(out + o, (size_t)(cap - o), "%s%s %+d", o ? ", " : "", word(best == OP_KINDS ? "mem_earlier" : k_op_word[best]),
                      (int)(bv < 0 ? bv - 0.5f : bv + 0.5f));
    }
}
