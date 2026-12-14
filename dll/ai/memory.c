// THE AI'S MEMORY (the player 2026-12-13: "i think opinion isnt enough anymore, a single value that gets added and
// substracted. how about a log? events get added, and fade out over time with their importance?"). An AI's opinion of
// a player (g_opinion[ai][j], -100..100: its decisions and its texts read it) is made of what happened between them:
// every change an event of a kind (op_event), booked into the pair's totals by kind (g_mem.part: the reasons, the
// diplomacy screen's "Why:" and the pipe's diplo why) and into one log of the last MEM_N events (g_mem.e: when, who,
// how much). Being allied, at war, fighting a common enemy adds points every minute (diplo_tick).
// FADING ([ai_base] opinion_fades = 1): the opinion is what is left - each kind's total fades every minute to half in
// its fade, an event counts its points times its weight: both from the personality's memory record (mod/computer.eeai
// memory = { war = { weight = 100%, fade = 40 * (150% - forgiveness) }, ... }: by its traits). No points for a stance
// then (being allied, at war, against a common enemy: the player 2026-12-13, only deeds count): what the other did -
// its kills of the AI's enemies (help) and of the AI's own (losses), each minute. The clamp at +-100 only on the sum.
// New kinds then: an ally attacked, a tribute each minute broken off, help and losses. Off: as before the memory -
// each event adds its points at once, clamped (what the clamp cut off: OP_LIMIT), the stances' points every minute,
// only a negative opinion fades (forgiveness, OP_FORGIVEN). The threats' kinds (made, given in to, left empty) count
// either way since 2026-12-14: an AI gives in to a threat now (ai/treaty.c A THREAT'S WEIGHT), and that must cost
// the threatener something whichever memory plays.
// Included by eeaimod.c before diplo.c.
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
    OP_SURRENDER,       // it capitulated to the AI
    OP_BETRAYED_OTHER,  // it broke an alliance with another (reputation; n: whom)
    OP_LORD_BETRAYED,   // its lord turned on it (the AI was its vassal)
    OP_LEFT_ALLIANCE,   // it left their alliance (ai/treaty.c tr_leave: neutral, no war)
    OP_ALLIED_TIME,     // each minute: allied (without fading only)
    OP_WAR_TIME,        // ... at war (without fading only)
    OP_COMMON_ENEMY,    // ... at war with the AI's strongest enemy too (without fading only)
    OP_FORGIVEN,        // ... a negative opinion forgiven (without fading only)
    OP_ATTACKED_ALLY,   // it began a war on the AI's ally (fading only; n: whom)
    OP_THREATENED,      // it threatened the AI
    OP_GAVE_IN,         // the AI gave in to its threat
    OP_EMPTY_THREAT,    // it didn't carry out its threat
    OP_BROKEN_TRIBUTE,  // its tribute each minute ended: it hadn't got it (fading only)
    OP_HELP,            // each minute: its kills of the AI's enemies (fading only; n: units)
    OP_LOSSES,          // each minute: the AI's losses to it (fading only; n: units, a building 3)
    OP_LIMIT,           // what the clamp at +-100 cut off (without fading only)
    OP_KINDS
};
#define OP_NEW OP_ATTACKED_ALLY   // the kinds from here on count with fading only - but the threats' (op_event)
internal const char *const k_op_word[OP_KINDS] = {
    "mem_start", "mem_peace", "mem_alliance", "mem_war", "mem_betrayal", "mem_tribute", "mem_deal", "mem_refused",
    "mem_spared", "mem_surrender", "mem_betrayed_other", "mem_lord_betrayed", "mem_left_alliance", "mem_allied_time", "mem_war_time",
    "mem_common_enemy", "mem_forgiven", "mem_attacked_ally", "mem_threatened", "mem_gave_in", "mem_empty_threat",
    "mem_broken_tribute", "mem_help", "mem_losses", ""
};
// the memory record's members (mod/computer.eeai memory = { ... }); "": none (not a kind of the fading memory)
internal const char *const k_op_key[OP_KINDS] = {
    "first_impression", "peace", "alliance", "war", "betrayal", "tribute", "treaty", "refused", "spared", "surrender",
    "betrayed_other", "lord_betrayed", "left_alliance", "", "", "", "", "attacked_ally", "threatened",
    "gave_in", "empty_threat", "broken_tribute", "help", "losses", ""
};
#define MEM_N 1024
// saved with the game (a save from before it: the totals 0 - the difference to the opinion is "earlier", mem_why)
internal struct {
    float part[16][16][OP_KINDS];   // [ai][j]: the points of each kind left in g_opinion[ai][j] (their sum, clamped)
    struct { uint32_t t; float pts; int32_t n; uint8_t kind, ai, j, pad; } e[MEM_N];   // the log (a ring)
    uint32_t next;
    uint32_t kseen[16][16][16];     // [ai][j][e]: j's kills of e's (units, a building 3) at ai's last minute (help, losses)
} g_mem;
internal float g_opinion[16][16];
// [ai]: its memory record worked out - each kind's weight and what is left of it after a minute (not saved: again at
// the next use, then once a minute)
internal struct { uint32_t t; float w[OP_KINDS], keep[OP_KINDS]; } g_mem_par[16];

internal int op_fades(void) { return g_set_ai[1].opinion_fades; }
internal void mem_reset(void) {
    memset(&g_mem, 0, sizeof g_mem);
    memset(g_opinion, 0, sizeof g_opinion);
    memset(g_mem_par, 0, sizeof g_mem_par);
}
// AI ai's memory record, worked out at most once a minute: weight and fade (minutes to half; 0 never) by kind - a
// member the record hasn't got, or a mistake in it (told in the log): weight 1, fade 30
internal void mem_params(int ai) {
    uint32_t now = game_time();
    if (g_mem_par[ai].t && now >= g_mem_par[ai].t && now - g_mem_par[ai].t < 60000) return;
    g_mem_par[ai].t = now ? now : 1;
    ee_player *pl = player_at(ai);
    for (int k = 0; k < OP_KINDS; k++) {
        double w = 1, fade = 30;
        char e[64];
        if (pl && k_op_key[k][0]) {
            snprintf(e, sizeof e, "memory.%s.weight", k_op_key[k]);
            persona_number(pl, e, &w);
            snprintf(e, sizeof e, "memory.%s.fade", k_op_key[k]);
            persona_number(pl, e, &fade);
        }
        g_mem_par[ai].w[k] = (float)(w < 0 ? 0 : w);
        // half left after fade minutes: x (1 - ln 2 / fade) a minute (arithmetic only: every PC the same)
        g_mem_par[ai].keep[k] = fade <= 0 ? 1.0f : fade < 1 ? 0.3069f : 1.0f - 0.693147f / (float)fade;
    }
}
// the opinion as the sum of what is left, clamped (fading)
internal void op_sum(int ai, int j) {
    float s = 0;
    for (int k = 0; k < OP_KINDS; k++) s += g_mem.part[ai][j][k];
    g_opinion[ai][j] = s < -100 ? -100 : s > 100 ? 100 : s;
}
// ai's opinion of j changed by d, clamped as ever; the clamp's cut booked (without fading)
internal float op_apply(int ai, int j, float d) {
    float was = g_opinion[ai][j], v = was + d;
    g_opinion[ai][j] = v < -100 ? -100 : v > 100 ? 100 : v;
    float got = g_opinion[ai][j] - was;
    if (v < -100 || v > 100) g_mem.part[ai][j][OP_LIMIT] += got - d;   // (only a clamp: not the floats' rounding)
    return got;
}
internal void mem_log(int kind, int ai, int j, float pts, int n) {
    uint32_t i = g_mem.next++ % MEM_N, now = game_time();
    g_mem.e[i].t = now ? now : 1;
    g_mem.e[i].pts = pts;
    g_mem.e[i].n = n;
    g_mem.e[i].kind = (uint8_t)kind, g_mem.e[i].ai = (uint8_t)ai, g_mem.e[i].j = (uint8_t)j;
}
// AN EVENT: AI ai's opinion of j changes by d (n: its size - a tribute's resources); fading: d times the kind's weight
internal void op_event(int kind, int ai, int j, float d, int n) {
    if (ai < 1 || ai > 15 || j < 0 || j > 15) return;
    float got;
    if (op_fades()) {
        mem_params(ai);
        got = d * g_mem_par[ai].w[kind];
        g_mem.part[ai][j][kind] += got;
        op_sum(ai, j);
    } else {
        if (kind >= OP_NEW && kind != OP_THREATENED && kind != OP_GAVE_IN && kind != OP_EMPTY_THREAT) return;   // (not before the fading memory)
        got = op_apply(ai, j, d);
        g_mem.part[ai][j][kind] += d;
    }
    mem_log(kind, ai, j, got, n);
}
// the first look: the opinion set, its totals begun anew
internal void op_start(int ai, int j, float v) {
    g_opinion[ai][j] = v;
    memset(g_mem.part[ai][j], 0, sizeof g_mem.part[ai][j]);
    g_mem.part[ai][j][OP_START] = v;
}
// the minute's drift without fading: its parts (OP_ALLIED_TIME .. OP_FORGIVEN) and their sum d, added at once
internal void op_drift(int ai, int j, const float *parts, float d) {
    op_apply(ai, j, d);
    for (int k = 0; k < 4; k++) g_mem.part[ai][j][OP_ALLIED_TIME + k] += parts[k];
}
// THE MINUTE with fading: every kind's total fades, then this minute's deeds come (help, losses: each times its
// weight; of a point or more logged, n their units)
internal void op_minute(int ai, int j, float help, float loss, int help_n, int loss_n) {
    mem_params(ai);
    float *p = g_mem.part[ai][j];
    for (int k = 0; k < OP_KINDS; k++) p[k] *= g_mem_par[ai].keep[k];
    for (int q = 0; q < 2; q++) {
        int kind = q ? OP_LOSSES : OP_HELP;
        float got = (q ? loss : help) * g_mem_par[ai].w[kind];
        if (!got) continue;
        p[kind] += got;
        if (got >= 1 || got <= -1) mem_log(kind, ai, j, got, q ? loss_n : help_n);
    }
    op_sum(ai, j);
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
    rest = g_opinion[ai][j] - (sum < -100 ? -100 : sum > 100 ? 100 : sum);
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
