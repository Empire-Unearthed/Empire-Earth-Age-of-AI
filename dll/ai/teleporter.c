// THE TELEPORTER (Art of Conquest's Space Age building, type 787; the player 2026-12-08: "make the teleporter usable").
// What the game gives (docs/engine-notes.md "The Teleporter"): a building of the Fortress's class, one a player, that
// takes 15 of room in land units (a soldier on foot 1, a tank or a Cyber 2) and puts them out at any tile its player
// has explored, however far, on another land or planet too - for its full power of 100, of which an unload takes the
// share of its room that left (a full load all of it: 250 s until the next). The game's computer player never builds
// or uses one. Played while the game's computer player is off, each TELE_EVERY an AI:
//   BUILT     - one, by its base point, once the game offers it (the Space Age) and it has a use for it: a territory
//               it holds a jump's worth (TELE_FAR) from its base, or soldiers wanted on another land. Its price is
//               saved for (SAVED FOR below) - and still comes late: build.c's buildings go first.
//   A MARCH SAVED (stations.c ORDERS asks, tele_takes) - a soldier (siege, anti-air too) the stations send to its
//               station's place TELE_FAR tiles away or more, not in a push (a push goes together), that stands within
//               TELE_WALK of the Teleporter walks into it instead, and those that go to the same place within TELE_GATHER
//               of the first with it: put out there together.
//   ACROSS    - soldiers wanted on another land (stations.c THE FERRY SERVICE's table: a land short of its share, one
//               under attack first) and spare ones on the Teleporter's own land near it (sn_ferry_pick, as the ferry
//               takes them): up to its room of them go over, TELE_MIN at least but to a land under attack. They are the
//               Teleporter's until they are out (tele_has: the stations, the ferry and the work leave them alone, as a
//               ferry's passengers) and claimed as a carried unit (claims.c).
// A place it jumps to is one of its own stations (a territory it holds): never ground it has not seen - the game
// hands a computer player the whole map explored, the unload's test would pass anywhere.
// Those not aboard TELE_BOARD after the first stay behind; the unload waits for the full power, is given again while
// units are still inside (a place the game can't put them on; the population limit - inside they don't count, coming
// out they must fit), and after TELE_STUCK they are let out beside it. Units found inside with no trip (a loaded game)
// go to the land that wants soldiers most, else beside it.
// PLAYED 2026-12-08 (AoC, huge maps, 4 AIs, 60 min from the Space Age, seed 1): building it themselves 1 AI of 12 had
// one (minute 56; the others had a use from minute 25 on and never the wood: Temples, granaries, fields, Airports
// first). Given one at the start: on Large Planets and Small Islands 44 units in 22 trips to other lands (3 of 4
// AIs) and 13 in 11 (2 of 4), on Continental 34 in 22 trips of marches saved (all 4; 31 to 110 tiles) - nobody
// stayed behind, none let out beside it. Loads are small (1 to 5): few soldiers stand within TELE_WALK of it. Not measured against a
// game without it: off.
// OPEN: the population limit - units inside don't count; an AI at its limit that trains meanwhile keeps them inside
// until others die (the unload is given again). On the mod's own map generator a land is many continent numbers
// (docs/engine-notes.md): the game lets few in there.
// [ai_base] teleporter, [autotest] v_teleporter for the variant players. "# teleporter:" its lines; pipe `teleporter`.
#define TELE_TYPE UT(B_TELEPORTER)
#define TELE_EVERY 5000
#define TELE_FAR 60          // a march of this many tiles (straight) or more is worth a jump
#define TELE_SAVE 300000     // its price held from the other spenders this long, then as long not
#define TELE_WALK 30         // a passenger stands this near it at most
#define TELE_READY 70        // boarding opens from this much power (full by the time they are in: 2 every 5 s)
#define TELE_GATHER 20000    // boarding stays open this long after the first passenger
#define TELE_BOARD 90000     // who is not inside this long after the first stays behind
#define TELE_SAME 12         // one trip's places lie this near each other
#define TELE_MIN 3           // ACROSS: soldiers at least, but to a land under attack
#define TELE_AGAIN 10000     // the unload given again this often while units are inside
#define TELE_STUCK 60000     // nobody put out this long: beside it instead
#define TELE_PASS 15
internal int g_tele_on, g_v_tele = -1;   // [ai_base] teleporter, [autotest] v_teleporter
#define TELE_ON(idx) PV(idx, g_v_tele, g_tele_on)
// phase: 0 none, 1 boarding open (A MARCH SAVED: more may join), 2 boarding closed, 3 the unload given
internal struct tele_st {
    uint32_t t, t0, out_t, out_first, site_t, log_t, why_t, save_t;
    ee_unit *tp; int tid, phase, npass, hot, across, home, held0;
    ivec2 dest;
    struct ex_unit pass[TELE_PASS];
    unsigned laid, trips, moved, over, left, stuck;
} g_tele[16];
internal void teleporter_new_game(void) { memset(g_tele, 0, sizeof g_tele); }
internal void teleporter_install(const char *autotest_ini) {
    g_tele_on = g_set_ai[1].teleporter;
    if (autotest_ini) g_v_tele = ini_int("autotest", "v_teleporter", -1, autotest_ini);
}
internal int tele_is(ee_unit *u) { return ut_has(TELE_TYPE) && unit_type_id(u) == TELE_TYPE; }   // bunker.c: no shelter, no reserve
internal ee_unit *tele_unit(const struct tele_st *t) {   // its finished Teleporter as the last look found it
    ee_unit *u = t->tp;
    return unit_same(u, t->tid) && unit_alive(u) && unit_on_map(u) && unit_is_built(u) ? u : NULL;
}
// a passenger of its Teleporter, walking to it or inside (expand.c expand_has: nobody else's meanwhile)
internal int tele_has(unsigned idx, ee_unit *u) {
    const struct tele_st *t = &g_tele[idx & 15];
    for (int k = 0; k < t->npass; k++) if (ex_is(&t->pass[k], u)) return 1;
    return 0;
}
// the room left: its capacity less what is inside and what walks to it
internal int tele_room(const struct tele_st *t, ee_unit *tp) {
    ee_unit_type *td = unit_get_type_data(tp);
    int room = td ? unit_type_get_transport_capacity(td) : 0, n = unit_inside_n(tp);
    for (int i = 0; i < n; i++) room -= unit_transport_size(unit_inside_get(tp, i));
    for (int k = 0; k < t->npass; k++) if (unit_same(t->pass[k].u, t->pass[k].id) && unit_on_map(t->pass[k].u)) room -= unit_transport_size(t->pass[k].u);
    return room;
}
// may u go in, by the game's own test (EEUCLandTransport's, the Fortress's: the unit on the map, on the land the
// building stands on by the game's continent ids, its type's flag "may enter fortresses")
internal int tele_carries(ee_unit *tp, ee_unit *u) { return unit_type_can_carry(unit_get_type_data(tp), tp, u) != 0; }
internal void tele_add(struct tele_st *t, ee_unit *u) { t->pass[t->npass].u = u; t->pass[t->npass++].id = unit_get_serial(u); }
internal void tele_let_go(ee_player *pl, struct tele_st *t) {   // its passengers the others' again
    for (int k = 0; k < t->npass; k++) if (ex_alive(&t->pass[k], pl)) cl_end(t->pass[k].u, CLW_TELEPORT);
    t->npass = 0; t->phase = 0;
}
// A MARCH SAVED: stations.c is about to send u to d (urgent: enemies there) - 1: the Teleporter takes it
internal int tele_takes(unsigned idx, ee_unit *u, ivec2 d, int urgent, uint32_t now) {
    struct tele_st *t = &g_tele[idx & 15];
    ee_unit *tp = TELE_ON(idx) ? tele_unit(t) : NULL;
    if (!tp || t->phase > 1 || t->npass >= TELE_PASS) return 0;
    ivec2 p = unit_get_tile(u), q = unit_get_tile(tp);
    if (ivec2_dist2(p, d) < TELE_FAR * TELE_FAR || ivec2_dist2(p, q) > TELE_WALK * TELE_WALK || area_id(p, 2) != bk_land_of(q)) return 0;
    if (t->phase ? ivec2_dist2(t->dest, d) > TELE_SAME * TELE_SAME : unit_get_power(tp) < TELE_READY || unit_inside_n(tp) > 0) return 0;
    if (!tele_carries(tp, u) || unit_transport_size(u) > tele_room(t, tp)) return 0;
    if (!cl_take(u, CLP_CARRY, CLW_TELEPORT, TELE_BOARD + 30000)) return 0;
    if (!t->phase) { t->phase = 1; t->t0 = now ? now : 1; t->dest = d; t->hot = 0; t->across = 0; t->home = 0; }
    t->hot |= urgent != 0;
    tele_add(t, u);
    return 1;
}
// ACROSS: the land (of pool's lands) that wants soldiers most, another than `own` - one under attack first, then the
// largest gap; -1 none
internal int tele_land(unsigned idx, int pool, unsigned own, uint32_t now) {
    const struct sn_lands *L = &g_snl[idx & 15][pool];
    int b = -1;
    if (!L->t || now < L->t || now - L->t > 3 * SN_EVERY) return -1;   // the stations' last looks
    for (int k = 0; k < L->n; k++) {
        const struct sn_land *l = &L->l[k];
        if (l->land == own || l->gap <= 0) continue;
        if (b < 0 || l->hot > L->l[b].hot || (l->hot == L->l[b].hot && l->gap > L->l[b].gap)) b = k;
    }
    return b;
}
internal int tele_across(ee_player *pl, unsigned idx, struct tele_st *t, ee_unit *tp, uint32_t now) {
    static ee_unit *cand[96];
    ivec2 q = unit_get_tile(tp);
    unsigned own = bk_land_of(q);
    for (int pool = 0; own && pool < SNP_N; pool++) {
        int b = tele_land(idx, pool, own, now);
        if (b < 0) continue;
        const struct sn_land *l = &g_snl[idx & 15][pool].l[b];
        int n = sn_ferry_pick(pl, pool, own, q, cand, 96), room = tele_room(t, tp), got = 0, ok[TELE_PASS];
        for (int i = 0; i < n && got < TELE_PASS && got < l->gap && room > 0; i++) {   // nearest first
            if (ivec2_dist2(unit_get_tile(cand[i]), q) > TELE_WALK * TELE_WALK) break;
            int sz = unit_transport_size(cand[i]);
            if (sz > room || !tele_carries(tp, cand[i]) || !cl_may(cand[i], CLP_CARRY, CLW_TELEPORT)) continue;
            ok[got++] = i; room -= sz;
        }
        if (!got || (got < TELE_MIN && !l->hot)) continue;
        t->npass = 0;
        for (int j = 0; j < got; j++) if (cl_take(cand[ok[j]], CLP_CARRY, CLW_TELEPORT, TELE_BOARD + 30000)) tele_add(t, cand[ok[j]]);
        if (!t->npass) continue;
        t->phase = 2; t->t0 = now ? now : 1; t->dest = l->at; t->hot = l->hot; t->across = 1; t->home = 0;
        if (g_log) log_locked("# teleporter: P%u at %.1f min: %d %s to land %u at %d,%d (short of %d%s), power %d\n", idx, now / 60000.0, t->npass,
                              pool == SNP_MAIN ? "soldiers" : pool == SNP_SIEGE ? "siege weapons" : "anti-air units", l->land, l->at.x, l->at.y, l->gap, l->hot ? ", under attack" : "", unit_get_power(tp));
        return 1;
    }
    return 0;
}
// the tile beside it its units are let out at when nothing else is left: 3 out on a side on its land
internal ivec2 tele_beside(ee_unit *tp, unsigned turn) {
    static const int dir[8][2] = { { 0, 3 }, { 3, 0 }, { 0, -3 }, { -3, 0 }, { 3, 3 }, { -3, 3 }, { 3, -3 }, { -3, -3 } };
    ivec2 q = unit_get_tile(tp);
    for (unsigned k = 0; k < 8; k++) { ivec2 p = iv2(q.x + dir[(turn + k) & 7][0], q.y + dir[(turn + k) & 7][1]); if (area_id(p, 2)) return p; }
    return q;
}
internal int tele_unload(ee_unit *tp, ivec2 at) {
    ee_goal *g = goal_unload(tp, at.x, at.y, 1);
    return g ? unit_goal(tp, g, 0, 0x1F40) : 0;
}
// BUILT: a use for one - a territory it holds a jump's worth from its base, or soldiers wanted on another land than
// the base's
internal int tele_use(unsigned idx, ivec2 base) {
    const struct tv_st *s = &g_tv[idx & 15];
    const struct sn_lands *L = &g_snl[idx & 15][SNP_MAIN];
    unsigned own = bk_land_of(base);
    int n = s->n < PR_T ? s->n : PR_T;
    for (int k = 0; k < L->n; k++) if (L->l[k].land != own && L->l[k].want > 0) return 1;
    for (int r = 0; r < n && r < g_ter.n; r++)
        if (s->t[r].role != TVR_NONE && !g_ter.t[r].water && ivec2_dist2(g_ter.t[r].c, base) >= TELE_FAR * TELE_FAR) return 1;
    return 0;
}
// SAVED FOR (build.c): the AIs spend what comes in - in 7 games of an hour none ever held the 1000 wood at once. While
// it has a use for one and can't pay it, its price is held from the other spenders (priority.c's row "research", as
// the Airport's) for TELE_SAVE, then TELE_SAVE without (an income that never gets there must not hold the rest for good)
internal int tele_saving(unsigned idx, uint32_t now) {
    const struct tele_st *t = &g_tele[idx & 15];
    return TELE_ON(idx) && t->save_t && now >= t->save_t && now - t->save_t < TELE_SAVE;
}
internal void tele_build(ee_player *pl, unsigned idx, struct tele_st *t, uint32_t now) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!build_mgr_has_base(bm) || !prio_buildable(pl, TELE_TYPE)) return;
    ivec2 base = build_mgr_get_base(bm), at;
    const char *why = NULL;
    if (!tele_use(idx, base)) why = "no use for one yet (every territory of its near its base, no soldiers wanted on another land)";
    else if (!bd_pays(pl, TELE_TYPE, g_bd_com[idx])) {
        why = "not its price";
        if (workforce(pl) >= g_min_workforce && (!t->save_t || now < t->save_t || now - t->save_t >= 2 * TELE_SAVE)) t->save_t = now ? now : 1;
        if (tele_saving(idx, now)) why = "not its price - saved for";
    }
    else if (prio_refuses(pl, TELE_TYPE)) why = "the priority list saves for something else";
    else if (raiders_near(pl, base, 12)) why = "enemies at its base";
    else if (!bd_spot(pl, idx, TELE_TYPE, base, 4, 24, &at)) why = "no place by its base";
    else {
        ee_unit *b = lay_foundation(pl, TELE_TYPE, at.x, at.y);
        int sent = b ? bk_builders(pl, b, 3) : 0;
        if (b) { t->laid++; t->site_t = now ? now : 1; }
        if (g_log) log_locked("# teleporter: P%u at %.1f min: foundation at %d,%d %s, %d builders\n", idx, now / 60000.0, at.x, at.y, b ? "laid" : "refused", sent);
        return;
    }
    if (g_log && (!t->why_t || now < t->why_t || now - t->why_t >= 300000)) { t->why_t = now ? now : 1; log_locked("# teleporter: P%u at %.1f min: none laid - %s\n", idx, now / 60000.0, why); }
}
internal void teleporter_tick(ee_player *pl, uint32_t now, int builds) {
    unsigned idx = pl ? (unsigned)player_get_index(pl) & 15 : 0;
    struct tele_st *t = &g_tele[idx];
    if (!pl || GAME_AI(idx) || !ut_has(TELE_TYPE)) return;
    if (now < t->t) memset(t, 0, sizeof *t);
    if (t->t && now - t->t < TELE_EVERY) return;
    t->t = now ? now : 1;
    if (!TELE_ON(idx)) return;
    ee_unit *tp = NULL, *site = NULL;
    FOR_PLAYER_UNITS(u, pl) {
        if (!tele_is(u) || !unit_alive(u) || !unit_on_map(u)) continue;
        if (unit_is_built(u)) tp = u; else site = u;
    }
    if (!tp) {
        if (t->npass) tele_let_go(pl, t);
        t->tp = NULL; t->phase = 0;
        if (!site) { if (builds) tele_build(pl, idx, t, now); }
        else if (builds && (!t->site_t || now < t->site_t || now - t->site_t >= 60000)) { t->site_t = now ? now : 1; bk_builders(pl, site, 3); }   // its builders again (as the Fortress's)
        return;
    }
    t->tp = tp; t->tid = unit_get_serial(tp);
    int held = unit_inside_n(tp), power = unit_get_power(tp), nw = 0, need = 0;
    ee_unit *walk[TELE_PASS];
    for (int k = 0; k < t->npass; ) {   // its passengers: the dead out of the list, those still outside
        ee_unit *u = t->pass[k].u;
        if (!ex_alive(&t->pass[k], pl)) { t->pass[k] = t->pass[--t->npass]; continue; }
        if (unit_on_map(u)) {
            if (t->phase < 3 && now - t->t0 >= TELE_BOARD) { cl_end(u, CLW_TELEPORT); t->left++; t->pass[k] = t->pass[--t->npass]; continue; }   // stays behind
            if (t->phase < 3) { walk[nw++] = u; need |= bk_walking_into(u) != tp; cl_take(u, CLP_CARRY, CLW_TELEPORT, TELE_BOARD + 30000); }
        }
        k++;
    }
    if (t->phase == 0) {
        if (held > 0) {   // found inside, no trip of its (a loaded game): to the land that wants soldiers most, else out beside it
            int b = tele_land(idx, SNP_MAIN, bk_land_of(unit_get_tile(tp)), now);
            t->home = b < 0; t->dest = b < 0 ? tele_beside(tp, 0) : g_snl[idx][SNP_MAIN].l[b].at;
            t->phase = 2; t->t0 = now ? now : 1; t->hot = 0; t->across = b >= 0;
            if (g_log) log_locked("# teleporter: P%u at %.1f min: %d units inside and no trip - to %d,%d (%s)\n", idx, now / 60000.0, held, t->dest.x, t->dest.y, b < 0 ? "beside it" : "the land short of soldiers");
        } else if (power >= TELE_READY && !raiders_near(pl, unit_get_tile(tp), 8) && tele_across(pl, idx, t, tp, now)) {   // ACROSS
            for (int k = 0; k < t->npass; k++) walk[nw++] = t->pass[k].u;
            need = 1;
        }
    }
    if (t->phase == 1 && (now - t->t0 >= TELE_GATHER || tele_room(t, tp) <= 0)) {
        t->phase = 2;
        if (g_log) log_locked("# teleporter: P%u at %.1f min: %d units to %d,%d (a march of %d tiles saved%s), power %d\n", idx, now / 60000.0, t->npass, t->dest.x, t->dest.y,
                              (int)sqrtf((float)ivec2_dist2(unit_get_tile(tp), t->dest)), t->hot ? ", enemies there" : "", power);
    }
    if ((t->phase == 1 || t->phase == 2) && nw && need) {   // one load order for all still outside (a new one ends the last)
        ee_goal *g = goal_load(tp, walk, nw);
        for (int j = 0; g && j < nw; j++) unit_goal(walk[j], goal_load_part(g), 0, 0x1F40);
    }
    if (t->phase == 2 && !nw) {
        if (!held) { t->npass = 0; t->phase = 0; }   // nobody came
        else if (power >= 100 && tele_unload(tp, t->dest)) { t->phase = 3; t->out_t = t->out_first = now ? now : 1; t->held0 = held; }
    } else if (t->phase == 3) {
        if (!held) {
            t->trips++; t->moved += (unsigned)t->held0; t->over += t->across ? (unsigned)t->held0 : 0;
            if (g_log) log_locked("# teleporter: P%u at %.1f min: %d units put out at %d,%d%s (%u trips, %u units so far, %u of them to another land; %u stayed behind)\n", idx, now / 60000.0, t->held0,
                                  t->dest.x, t->dest.y, t->home ? " - beside it, the place refused" : "", t->trips, t->moved, t->over, t->left);
            tele_let_go(pl, t);
        } else if (now - t->out_t >= TELE_AGAIN && power >= 100) {
            if (!t->home && now - t->out_first >= TELE_STUCK) {   // nobody out there so long: beside it
                t->home = 1; t->stuck++;
                if (g_log) log_locked("# teleporter: P%u at %.1f min: %d units still inside %d s after the unload at %d,%d - let out beside it\n", idx, now / 60000.0, held, TELE_STUCK / 1000, t->dest.x, t->dest.y);
                t->dest = tele_beside(tp, t->stuck);
            } else if (t->home) t->dest = tele_beside(tp, ++t->stuck);   // the next side
            t->out_t = now ? now : 1;
            tele_unload(tp, t->dest);
        }
    }
    if (g_log && (!t->log_t || now < t->log_t || now - t->log_t >= 300000)) {
        t->log_t = now ? now : 1;
        log_locked("# teleporter: P%u at %.1f min: at %d,%d, power %d, %d inside, %d passengers (phase %d); %u trips, %u units, %u to another land, %u stayed behind, %u let out beside it\n", idx, now / 60000.0,
                   unit_get_x(tp), unit_get_y(tp), power, held, t->npass, t->phase, t->trips, t->moved, t->over, t->left, t->stuck);
    }
}
// pipe `teleporter P [load R | unload X Y]`: P's Teleporter - where, its power, who is inside; load: its land units
// within R tiles walk in (those it can carry, nearest first, up to its room); unload: the unload order at X,Y
struct tele_scan { ee_player *pl; ee_unit *tp; ivec2 q; int r, n, seen; ee_unit *u[64]; int d[64]; };
internal void tele_scan_unit(ee_unit *u, void *ctx) {
    struct tele_scan *c = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    if (unit_get_owner(u) != c->pl || !unit_alive(u) || !unit_on_map(u) || u == c->tp || !td || class_is_building(unit_type_get_class_id(td))) return;
    int d = ivec2_dist2(unit_get_tile(u), c->q);
    if (d > c->r * c->r) return;
    c->seen++;
    if (!tele_carries(c->tp, u)) return;
    int j = c->n < 64 ? c->n++ : 63;
    if (j == 63 && d >= c->d[63]) return;
    while (j > 0 && c->d[j - 1] > d) { c->u[j] = c->u[j - 1]; c->d[j] = c->d[j - 1]; j--; }
    c->u[j] = u; c->d[j] = d;
}
internal void cmd_teleporter(char *out, const char *args) {
    int p = 0, a = 0, b = 0;
    char verb[16] = "";
    if (sscanf(args, "%d %15s %d %d", &p, verb, &a, &b) < 1 || p <= 0 || p >= 16 || !game_player(p)) { REPLY("error: teleporter P [load R | unload X Y]\n"); return; }
    ee_player *pl = game_player(p);
    ee_unit *tp = NULL, *site = NULL;
    FOR_PLAYER_UNITS(u, pl) { if (tele_is(u) && unit_alive(u) && unit_on_map(u)) { if (unit_is_built(u)) tp = u; else site = u; } }
    if (!ut_has(TELE_TYPE)) { REPLY("ok: this game's data has no Teleporter\n"); return; }
    if (!tp) { REPLY("ok: P%d has no finished Teleporter%s\n", p, site ? " (one going up)" : ""); return; }
    const struct tele_st *t = &g_tele[p & 15];
    int n = unit_inside_n(tp);
    REPLY("ok: P%d's Teleporter at %d,%d: power %d, %d inside (room %d left), the AI's trip: phase %d, %d passengers to %d,%d; %u trips, %u units;", p, unit_get_x(tp), unit_get_y(tp),
          unit_get_power(tp), n, tele_room(t, tp), t->phase, t->npass, t->dest.x, t->dest.y, t->trips, t->moved);
    for (int i = 0; i < n; i++) REPLY(" %d", unit_type_id(unit_inside_get(tp, i)));
    if (!strcmp(verb, "load")) {
        struct tele_scan c = { .pl = pl, .tp = tp, .q = unit_get_tile(tp), .r = a > 0 ? a : 10 };
        grid_each(tele_scan_unit, &c);
        ee_unit *in[64];
        int room = tele_room(t, tp), k = 0;
        for (int i = 0; i < c.n; i++) { int sz = unit_transport_size(c.u[i]); if (sz <= room) { in[k++] = c.u[i]; room -= sz; } }
        ee_goal *g = k ? goal_load(tp, in, k) : NULL;
        for (int j = 0; g && j < k; j++) unit_goal(in[j], goal_load_part(g), 0, 0x1F40);
        REPLY(" | load: %d of %d units it can carry (%d of its within %d) sent in", g ? k : 0, c.n, c.seen, c.r);
    } else if (!strcmp(verb, "unload")) REPLY(" | unload at %d,%d: %s", a, b, tele_unload(tp, iv2(a, b)) ? "ordered" : "refused");
    REPLY("\n");
}
