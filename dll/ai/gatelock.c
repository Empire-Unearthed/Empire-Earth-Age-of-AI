// LOCKED GATES (the player 2026-12-03: "the ai should consider locking gates towards enemies if it dosnt want to go
// through, elsewise its own melee units always let the enemy units in"). A gate swings open for any unit of its side
// that comes within its reach, and while it stands open it lets everyone through (EEComplexUnit::lets_pass: only the
// closed state asks who it is) - a town's own melee soldiers, walking at the enemy before the wall, held it open for him.
// The game's lock (the player's button) keeps it shut for its own side too. Once every GL_EVERY each AI looks at each of
// its finished gates:
//   OUTSIDE   - the side of the gate with fewer of its buildings within GL_HOME tiles (level: the side away from its
//               base point). Where its walls close - the ground on the gate's two sides are two regions of the reach
//               map, its gates aside - outside is all that isn't the inner region: an enemy that walks round the wall
//               stays outside. Else it is the half of the ground before the gate's line.
//   LOCKED    - with an enemy land soldier it sees outside, within GL_SEE tiles of the gate, unless it wants to go
//               through: one of its soldiers inside has an order that ends outside (a move there, an attack on a unit
//               there), and its own and its allies' land soldiers within GL_SEE - not those that fire over a wall, they
//               stay behind it (wallposts.c) - are worth (unit_power) GL_GO times the
//               enemy's it sees there (a locked gate opens again from GL_OUT times) - on either side of the gate, both:
//               counting those outside alone opened and shut it as they walked round the wall. Strength alone opened
//               it (the player 2026-12-04: "fix ... the gates opening too early"): the archers behind the wall thinned
//               the attackers, the idle spearmen inside outweighed the rest, and the gate stood open to the next.
//               A locked gate's enemy is the most it saw there in the last GL_PEAK: they drop out of its sight and come
//               back (it opened for 2 of 13 seen, tests/probes/wall_posts.eeai); with none in sight it stays locked
//               GL_GONE after the last, but for one coming in.
//   COMING IN - not locked while one of its side outside, on its way in (a move order that ends inside; a citizen within
//               GL_CITIZEN tiles), is nearer to the gate than the nearest enemy by GL_LEAD tiles: it is let in first. An
//               ally's unit inside with a move order that ends outside holds it open too - its player wants to go out.
//   OPENED    - GL_CALM after the last look that wanted it shut; at once to go through or for one coming in.
// The gates it locked are remembered (g_gate_lock, kept over a load: persist.c): only those are unlocked again - a
// scenario's own locks stay. To the AI's plans such a gate is open (gate_opens_for): it opens whenever the AI wants it
// to, and its walls would be taken down as shutting its own in, its lands taken for cut off. The movement meets the lock
// as it is. "# gate locks:" lines: each gate locked and opened.
#define GL_EVERY 1000
#define GL_SEE 16
#define GL_HOME 20
#define GL_GO 1.2f
#define GL_OUT 1.5f
#define GL_LEAD 4.0f
#define GL_CITIZEN 8
#define GL_CALM 6000
#define GL_PEAK 45000
#define GL_GONE 20000
internal struct { uint32_t t, want[GATE_LOCKS], peak_t[GATE_LOCKS], seen_t[GATE_LOCKS]; float peak[GATE_LOCKS]; unsigned locked, opened; } g_gtl[16];   // want: the last look that wanted g_gate_lock's shut
// its middle piece, the two beside it; the middle of its tile, the way out. A gate's five pieces hang together (chain,
// +0x1CC: the next, chained, +0x1D0: the one before) in the order the one end, the other end, the two beside the middle,
// the middle - the last of the chain (0x602AF1; its orders set it and the two before it, 0x6031B9)
struct gl_gate { ee_unit *m, *a, *b; float x, y, nx, ny; int in; };   // in: the inner region (the reach map's, gates aside), -1 its walls don't close

internal int wp_over(ee_unit *u);   // wallposts.c: it fires over a wall
internal struct { float own, foe; int nown, nfoe; } g_gl_look;   // the last look's strengths and soldiers, for the log
internal int gl_gate_of(ee_unit *u, struct gl_gate *g) {   // u the middle one of a finished gate's five pieces
    ee_unit_type *td = unit_get_type_data(u);
    if (!td || unit_type_get_class_id(td) != CLS_GATE || unit_get_hp(u) <= 0) return 0;
    ee_unit *a = unit_get_chained(u), *b = a ? unit_get_chained(a) : NULL, *ph = unit_get_physics(u);
    if (unit_get_chain(u) || !b || !unit_get_chained(b) || !unit_get_chained(unit_get_chained(b)) || !ph || !unit_get_finished(ph)) return 0;
    g->m = u; g->a = a; g->b = b;
    g->x = (float)unit_get_x(u) + 0.5f; g->y = (float)unit_get_y(u) + 0.5f;
    float ax = (float)(unit_get_x(a) - unit_get_x(b)), ay = (float)(unit_get_y(a) - unit_get_y(b)), l = sqrtf(ax * ax + ay * ay);
    if (l < 0.5f) return 0;
    g->nx = -ay / l; g->ny = ax / l;
    return 1;
}
internal float gl_side(const struct gl_gate *g, float x, float y) { return (x - g->x) * g->nx + (y - g->y) * g->ny; }   // how far outside (nx, ny), below 0 inside
internal int gl_region(float x, float y) {   // the reach map's region, the gates in none
    int i = rm_node_near((int)x, (int)y);
    return i < 0 ? -1 : g_reach.region[i];
}
internal int gl_out(const struct gl_gate *g, float x, float y) {   // outside the gate
    int r = g->in >= 0 ? gl_region(x, y) : -1;
    return r >= 0 ? r != g->in : gl_side(g, x, y) > 0;
}
internal void gl_outward(ee_player *pl, struct gl_gate *g) {   // nx, ny turned to the outside
    int in = 0, out = 0;
    for (struct grid_it it = grid_it_box((int)g->x, (int)g->y, GL_HOME, 1); grid_it_next(&it); ) {
        int c = unit_type_get_class_id(it.td), x = unit_get_x(it.u), y = unit_get_y(it.u);
        if ((c != CLS_BUILDING && c != CLS_FORTRESS) || unit_get_owner(it.u) != pl || unit_get_hp(it.u) <= 0 || unit_type_get_is_wall(it.td)) continue;
        if (abs(x - (int)g->x) > GL_HOME || abs(y - (int)g->y) > GL_HOME) continue;
        float s = gl_side(g, (float)x + 0.5f, (float)y + 0.5f);
        if (s > 1.0f) out++; else if (s < -1.0f) in++;
    }
    void *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int away = bm && build_mgr_get_base_x(bm) != -10000 && gl_side(g, (float)build_mgr_get_base_x(bm), (float)build_mgr_get_base_y(bm)) > 0;
    if (out > in || (out == in && away)) { g->nx = -g->nx; g->ny = -g->ny; }
    int r = gl_region(g->x + g->nx * 3.0f, g->y + g->ny * 3.0f);
    g->in = gl_region(g->x - g->nx * 3.0f, g->y - g->ny * 3.0f);
    if (r < 0 || r == g->in) g->in = -1;
}
// does it want the gate shut: 1 yes, 0 no enemy there, -1 no - to go through, or for one coming in
internal int gl_wants(ee_player *pl, const struct gl_gate *g, int idx, int k, uint32_t now, const char **why) {   // k: its place among the locks, -1 not locked
    float foe = 0, own = 0, near_foe = 1e9f, near_in = 1e9f;
    int gx = (int)g->x, gy = (int)g->y, ally_out = 0, own_out = 0;
    g_gl_look.nown = g_gl_look.nfoe = 0;
    for (struct grid_it it = grid_it_box(gx, gy, GL_SEE, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        int c = unit_type_get_class_id(it.td), x = unit_get_x(u), y = unit_get_y(u), cit = is_citizen_type(unit_type_get_id(it.td));
        if ((c != CLS_LAND && c != CLS_LAND_MILITARY_HERO && !cit) || unit_get_hp(u) <= 0) continue;
        if (abs(x - gx) > GL_SEE || abs(y - gy) > GL_SEE) continue;
        ee_player *o = unit_get_owner(u);
        if (!o || player_get_index(o) <= 0) continue;
        int soldier = !cit && unit_type_get_attack(it.td) > 0;
        float ux = (float)x + 0.5f, uy = (float)y + 0.5f, d = sqrtf((ux - g->x) * (ux - g->x) + (uy - g->y) * (uy - g->y));
        int out = gl_out(g, ux, uy);
        if (is_enemy(pl, o)) {
            if (!soldier || !seen_by(u, pl)) continue;
            foe += unit_power(u); g_gl_look.nfoe++;
            if (out && d < near_foe) near_foe = d;
            continue;
        }
        if (soldier && !wp_over(u)) { own += unit_power(u); g_gl_look.nown++; }   // what fires over a wall stays behind it (wallposts.c)
        ee_goal *goal = unit_get_goal(u);
        int walks = goal && goal_is_location(goal);
        ee_unit *tu = goal && goal_is_attack(goal) ? goal_get_target(goal) : NULL;
        int to = walks ? gl_out(g, goal_get_dest_x(goal), goal_get_dest_y(goal)) : out;
        if (out && d < near_in && (!to || (cit && d <= GL_CITIZEN && !(goal && goal_is_attack(goal))))) near_in = d;
        if (!out && o != pl && to) ally_out = 1;
        if (!out && o == pl && soldier && (walks ? to : tu && unit_get_hp(tu) > 0 && gl_out(g, (float)unit_get_x(tu) + 0.5f, (float)unit_get_y(tu) + 0.5f))) own_out = 1;
    }
    g_gl_look.own = own; g_gl_look.foe = foe;
    if (near_foe > 1e8f) {   // none outside: a locked gate stays so a while, but for one coming in
        if (k < 0 || now < g_gtl[idx].seen_t[k] || now - g_gtl[idx].seen_t[k] >= GL_GONE) return 0;
        *why = "for one coming in";
        return near_in < 1e8f ? -1 : 1;
    }
    if (k >= 0) g_gtl[idx].seen_t[k] = now;
    *why = "to go through";
    if (k >= 0) {
        if (foe >= g_gtl[idx].peak[k] || now < g_gtl[idx].peak_t[k] || now - g_gtl[idx].peak_t[k] >= GL_PEAK) { g_gtl[idx].peak[k] = foe; g_gtl[idx].peak_t[k] = now; }
        foe = g_gtl[idx].peak[k];
    }
    if (own_out && own >= foe * (k >= 0 ? GL_OUT : GL_GO)) return -1;
    *why = "for an ally going out";
    if (ally_out) return -1;
    *why = "for one coming in";
    if (near_in + GL_LEAD <= near_foe) return -1;
    return 1;
}
internal void gl_set(const struct gl_gate *g, int on) {   // the lock button's: the middle piece and the two beside it (EEMLockUnlock::vf10)
    unit_set_gate_locked(g->m, (uint8_t)on); unit_set_gate_locked(g->a, (uint8_t)on); unit_set_gate_locked(g->b, (uint8_t)on);
}
internal void gate_lock_tick(ee_player *pl, unsigned idx, uint32_t now) {
    if (idx >= 16 || (g_gtl[idx].t && now >= g_gtl[idx].t && now - g_gtl[idx].t < GL_EVERY)) return;
    g_gtl[idx].t = now ? now : 1;
    uint8_t stands[GATE_LOCKS] = { 0 };
    int count = 0;
    for (ee_unit *u = player_get_units(pl); u && count < 65536; u = unit_get_next(u), count++) {
        struct gl_gate g;
        if (!gl_gate_of(u, &g)) continue;
        int k = gate_lock_find(idx, unit_get_serial(u)), shut = unit_get_gate_locked(u);
        if (k >= 0 && !shut) { g_gate_lock[idx][k] = 0; k = -1; }   // unlocked by another hand (a trigger, a player it was handed to)
        if (k < 0 && shut) continue;   // not its lock
        gl_outward(pl, &g);
        const char *why = "the enemy is gone";
        int want = gl_wants(pl, &g, (int)idx, k, now, &why);
        if (k < 0 && want == 1) {
            for (k = 0; k < GATE_LOCKS && g_gate_lock[idx][k]; k++) ;
            if (k == GATE_LOCKS) continue;
            g_gate_lock[idx][k] = unit_get_serial(u);
            g_gtl[idx].want[k] = g_gtl[idx].peak_t[k] = g_gtl[idx].seen_t[k] = now;
            g_gtl[idx].peak[k] = g_gl_look.foe;
            gl_set(&g, 1);
            g_gtl[idx].locked++;
            if (g_log) fprintf(g_log, "# gate locks: P%u at %.1f min locks its gate at %d,%d (the way out %.1f,%.1f); locked %u, opened %u so far\n", idx, now / 60000.0, (int)g.x, (int)g.y, g.nx, g.ny, g_gtl[idx].locked, g_gtl[idx].opened);
        } else if (k >= 0 && want == 1) g_gtl[idx].want[k] = now;
        else if (k >= 0 && (want < 0 || now < g_gtl[idx].want[k] || now - g_gtl[idx].want[k] >= GL_CALM)) {
            g_gate_lock[idx][k] = 0;
            gl_set(&g, 0);
            g_gtl[idx].opened++;
            if (g_log) fprintf(g_log, "# gate locks: P%u at %.1f min opens its gate at %d,%d: %s (%d soldiers worth %.0f against %d worth %.0f)\n", idx, now / 60000.0, (int)g.x, (int)g.y, why, g_gl_look.nown, g_gl_look.own, g_gl_look.nfoe, g_gl_look.foe);
            continue;
        }
        if (k >= 0) stands[k] = 1;
    }
    for (int k = 0; k < GATE_LOCKS; k++) if (!stands[k]) g_gate_lock[idx][k] = 0;   // a gate that is gone
}
internal void gate_lock_new_game(void) { memset(g_gtl, 0, sizeof g_gtl); memset(g_gate_lock, 0, sizeof g_gate_lock); }   // a save's g_gate_lock read after it
