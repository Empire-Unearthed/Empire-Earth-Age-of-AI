// THE ATOMIC BOMBERS ([autotest] v_atomic; AT_ON, airstrike.c - OFF: MEASURED below, no gain to show). The player, 2026-12-13: "the ai
// dosnt use atomic bomber at all for now, any ideas? they are height coast and are esialy shot down, and can cause
// severe friendly fire if used stupidly" - the air force left them out (airstrike.c HELD: "not the atomic ones") and
// nothing trained one. One bomb (tests/probes/atomic_blast.eeai, a B-29: 700 gold and 700 iron, 750 hit points) takes
// everything whose middle lies within its type's area of its target's middle - 3 tiles: the enemy's Houses at 0 and 3
// tiles gone, the one at 6 whole; its owner's own House at 3 tiles and Marine at 2 gone too, the Marine at 4 whole (the
// game's 0x61DAE6: every unit there but projectiles, an aircraft in the air too, its owner's own by the type's share,
// anybody else's in full) - and the bomber flies home and is armed again. So not a wing's bomber but one planned
// strike a sortie:
// - THE TARGET (every AT_EVERY, at_scan): what the bomb takes of the enemy's worth it sees (the doctrine's prices,
//   dct_worth: a building 100 more, a citizen 120; what it only damages AD_PARTIAL of the share; no walls, nothing in
//   the air) summed by AT_CELL cell, and in the AT_CANDS cells worth most with their neighbours every unit there tried
//   as the target: the blast's worth round it, and its own side in it - any unit or building of its own or of a
//   player it is not at war with within the blast and AT_SAFE tiles more (a building AT_SAFE_BLD, an aircraft
//   AT_SAFE_AIR): no target.
// - WORTH IT: a bomber it has flies at a blast worth AT_GO_X its price or more (it comes back: the price is no cost of
//   the sortie, but below that the wing's bombs do it cheaper); one is BOUGHT only for a blast worth AT_BUY_X its
//   price, in an Airport's reach, that it would survive now: as many as there are such targets, at most AT_MAX,
//   never kept in stock for none; the wish for one lasts AT_WANT_MS while a target worth a sortie is left. (Three
//   prices, as first planned, no blast is worth: 3.5 tiles hold few buildings - 2026-12-13, 3 games of 4 AIs from the
//   Atomic Age, 60 min, what one AI knew of the others' land a minute: the best blast 850 to 3500 against a B-29's
//   1400, mostly 1500 to 2500; at two prices one was wanted at 3 looks of 180 and none bought - the worth was below
//   it again a minute later. And none is bought for a target behind guns the wing might open: in those games every
//   blast worth a sortie lay in a gun's reach from minute 26 on, the one bomber bought so - at 40 min, 6 bombers in
//   the wing - stood 20 minutes, THE DOOR asked for at 164 looks: the wing found no gain at those guns either.)
//   Its price is saved for as the army's dear units are (savings.c, the pool SV_AIR: held from the soldiers' and the
//   warships' orders), the order the air force's own (priority.c S_ORDER); an Airport asked for when it has none.
// - IT GETS THERE (the bombers' rule, airstrike.c THE DOCTRINE: THE PICTURE's guns and fighters reckoned at the
//   atomic bomber's type, speed and hit points - at_picture - and at a gun's whole fire: the wing's AD_HIT is a gun's
//   fire shared among many bombers, the one bomber takes every shot - 2026-12-13, a B-29 on its run at a House with
//   one gun 3 tiles from it, twice each: an 88mm AA Gun (the game's numbers, stats vs: 60 a shot, every second) 60
//   hit points every second from 7 tiles out (9 with its range improved), the bomber down 3 s after its bomb; a Flak
//   Halftrack (100 a shot every 2 s) 100 every 2 s - AT_HIT 1; and it turns home within 2 tiles of its target, 12 s
//   near it: AT_OVER_S): the
//   damage on the way there, over the target and home x
//   AD_MARGIN with AD_RESERVE of its hit points left must stay below its hit points, a gun assumed where the target's
//   ground wasn't looked at. The way: straight, or round by one of 8 points AT_WP_R tiles off the target where that
//   takes AT_WP_GAIN less damage, within its flight's reach - out by it and home by it. It can't: it waits, and the
//   target is THE DOOR the value wing weighs (airstrike.c dct_wing) - the bombers at the guns first, where that is a
//   gain for them, the atomic bomber through once the picture lets it.
// - THE ESCORT: enemy fighters known at the target's owner - up to AT_ESCORT of its ready air fighters go with it to a
//   point AT_ESCORT_OFF tiles short of the target (airguard.c sw_escort: not over it, the blast takes aircraft too).
// - THE LAST LOOK (every AT_WATCH while one is out): its target gone or taken into a building, the plane after
//   something else than its target (a plane picks its next by itself), its own side within the blast and
//   AT_SAFE_LAST from AT_LAST_D tiles out, the blast no longer worth AT_KEEP_X its price, or its hit points no longer
//   enough for the rest of the sortie (airstrike.c THE WAY HOME's rule) - it turns home with its bomb (EEMReturnToBase)
//   and flies again. Out AT_RUN_MS: home. A game loaded with one in the air and no record of it: home.
// "# atomic:" at each order, drop, turn and loss, and a line a minute: the bombers it has, the best target and what
// keeps a bomber from it, sorties, bombs dropped with the worth they took (the blast's worth before less AT_TALLY_MS
// after), turned home by why, lost (with the bomb), and its own side's units in a blast when the bomb fell - none, if
// the rules hold.
// MEASURED 2026-12-13. The rules, tests/probes/atomic_strike.eeai (an outpost of nine Houses beyond the guns, a
// House of its own 7 tiles off, a second one put 4 tiles off while the bomber flies in): the target picked leaves
// its House out, the bomber turns home with its bomb for the second House 10 tiles out, the next sortie's bomb takes
// the nine Houses (1710 of 1710), none of its own side's units in a blast, the bomber back unhurt both times. What
// comes of it in a game - Continental, 4 AIs from the Atomic Age, air_rich.eeai (3000 of each at 10, 25 and 40 min),
// 60 min, one AI with it, 3 seeds a round: round 1 (the bar at 3 prices) and 2 (2 prices) no bomber; round 3 (1.5
// prices, the wish lasting, bought for a target behind guns too) 1 bomber in 3 games, at 40 min, no sortie in the 20
// minutes left. A blast worth a sortie it could reach unharmed was known between minutes 14 and 28 of 2 of the 3
// games (1450 to 2345: buildings at the edge of a young base) - its money was not there then (savings begun 3 and 4
// times, out of reach or stalled) -, from then on every such blast lay in a gun's reach: an AI rings what it owns
// with anti-air once aircraft fly (8 to 11 guns known of each), one gun is 160 and the bomber 1400. With the others'
// anti-air taken out by a script every 20 s (about 330 units a game) the same: the guns it remembers and the fighters'
// cover keep it out. So no gain to show against AIs, and none bought to lose: what it is for is a player who leaves
// land worth a blast without a gun - on when that is wanted, or when the bombers' wing or the army opens the guns
// (THE DOOR asked at 164 looks of that one game, the wing found no gain there).
#define AT_EVERY 5000
#define AT_WATCH 250
#define AT_N 8
#define AT_MAX 2
#define AT_BUY_X 1.5f
#define AT_WANT_MS 180000
#define AT_GO_X 1.0f
#define AT_KEEP_X 0.5f
#define AT_SAFE 8.0f
#define AT_SAFE_BLD 1.0f
#define AT_SAFE_AIR 10.0f
#define AT_SAFE_LAST 3.0f
#define AT_SAFE_LAST_AIR 6.0f
#define AT_LAST_D 10.0f
#define AT_RUN_MS 300000
#define AT_CELL 4
#define AT_CELLS (600 / AT_CELL + 1)
#define AT_CANDS 12
#define AT_WP_R 18
#define AT_WP_GAIN 0.8f
#define AT_WP_NEAR 5.0f
#define AT_ESCORT 4
#define AT_ESCORT_OFF 9.0f
#define AT_ESCORT_MS 20000
#define AT_TALLY_MS 4000
#define AT_HIT 1.0f      // of a gun's shot a reload what lands on the one bomber: all of it (the wing's AD_HIT shares a gun's fire among many)
#define AT_OVER_S 12.0f  // seconds over its target: the run in, the bomb, its turn within 2 tiles of it
#define AT_TYPES 8
enum { ATS_IDLE, ATS_OUT, ATS_ATTACK, ATS_BACK, ATS_HOME };
enum { ATW_NONE, ATW_WORTH, ATW_FRIENDS, ATW_REACH, ATW_GUNS, ATW_BUSY, ATW_GO, ATW_N };
internal const char *const k_atw[ATW_N] = { "no target seen", "none worth it", "its own side in the blast", "beyond its reach", "the guns on the way", "no bomber ready", "flown" };
enum { ATA_GONE, ATA_OTHER, ATA_FRIENDS, ATA_WORTH, ATA_HP, ATA_LATE, ATA_LOAD, ATA_N };
internal const char *const k_ata[ATA_N] = { "its target gone", "it went after something else", "its own side in the blast", "the blast no longer worth it", "its hit points",
                                            "out too long", "no record of its sortie" };
struct at_bomber {
    int id, tgt, home;                 // its serial, its target's, its Airport's (0 none)
    uint8_t state, out, loaded, wpd;   // ATS_*; seen in the air on this sortie; its bomb aboard at the last look; a way round
    uint32_t t0, drop_t, back_t;       // ordered, the bomb gone, turned for the way round home
    ivec2 from, wp;                    // where the sortie starts, the point of the way round
    float tx, ty, worth, last_w;       // its target's middle at the last look, the blast's worth at the order and at the last look
    float dmg0, past; int hp0, hp_seen;       // the damage its plan expected, how far past its target it went after its bomb, its hit points at the order
};
internal struct at_st {
    uint32_t t, watch_t, log_t;
    struct at_bomber b[AT_N]; int nb;
    int asked; uint32_t asked_t;
    int want_n; uint32_t want_t;         // THE WISH: bombers wanted at the last look that had a target worth buying one for, and when
    int type;                            // the type reckoned with at the last look (-1 none)
    float area, best_w, price; ivec2 best_at; int best_why, ncand;
    unsigned trained, sorties, dropped, back, lost, lost_loaded, escorts, doors, turned[ATA_N], worth_hit, friends_hit, whys[ATW_N];
} g_at[16];
internal struct dct_st g_atd[16];   // THE PICTURE (airstrike.c) reckoned at its atomic bomber
internal struct { ivec2 at; uint32_t t; int want; } g_at_escort[16];   // airguard.c sw_escort
internal short g_at_types[AT_TYPES]; internal int g_at_nt = -1;
struct at_cand { ee_unit *u; int id, owner, friends; float x, y, w; };

internal int at_on(ee_player *pl, unsigned idx) {
    return pl && !is_vanilla(pl) && PV(idx, g_v_atomic, AT_ON) && PV(idx, g_v_air_strike, AS_ON) && (ar_on(pl, idx) || !GAME_AI(idx));
}
internal void at_types(void) {
    if (g_at_nt >= 0) return;
    g_at_nt = 0;
    for (int t = 0; t < G_TYPES_N && g_at_nt < AT_TYPES; t++) {
        ee_unit_type *td = type_data(t);
        if (td && unit_type_get_id(td) == t && unit_type_get_family(td) == KIND_ATOMIC_BOMBER && unit_type_get_class_id(td) == CLS_AIRPLANE) g_at_types[g_at_nt++] = (short)t;
    }
}
internal float at_price(ee_player *pl, int type) {
    int c = 0;
    for (int r = 2; r < 7; r++) c += unit_cost(pl, type, r);
    return (float)c;
}
// THE BLAST round x, y: the enemy's worth it takes; *friends its own side's units in it and the margins beyond (self:
// the bomber, not counted)
internal float at_blast(ee_player *pl, unsigned idx, ee_unit_type *atd, ee_unit_stats *ast, ee_unit *self, float x, float y, float r, float safe, float safe_air, int *friends) {
    float w = 0, most = safe > safe_air ? safe : safe_air;
    int fr = 0;
    for (struct grid_it it = grid_it_box((int)x, (int)y, (int)(r + most) + 2, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *o = td ? unit_get_owner(u) : NULL;
        int oi = o ? player_get_index(o) & 15 : 0;
        if (!oi || u == self || !unit_alive(u) || !unit_on_map(u)) continue;
        int c = unit_type_get_class_id(td), t = unit_type_get_id(td), air = is_air_class(c);
        if (c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO) continue;
        vec3 p = unit_get_pos(u);
        float d2 = (p.x - x) * (p.x - x) + (p.y - y) * (p.y - y);
        if (o == pl || !is_enemy(pl, o)) {   // its own, and whoever it is not at war with
            float s = r + (air ? safe_air : class_is_building(c) ? AT_SAFE_BLD : safe);
            fr += d2 <= s * s;
            continue;
        }
        if (air || d2 > r * r || is_wall(t) || !seen_by(u, pl)) continue;
        int shot = st_shot_t(atd, ast, (int)idx, td, unit_get_stats(u), oi), hp = unit_get_hp(u);
        if (shot <= 0 || hp <= 0) continue;
        float v = is_citizen_type(t) ? 120.0f : dct_worth(pl, t) + (class_is_building(c) ? 100.0f : 0.0f);
        w += shot >= hp ? v : v * AD_PARTIAL * (float)shot / (float)hp;
    }
    *friends = fr;
    return w;
}
// THE TARGET: the units whose blast takes most, the best first (at most max); *seen whether it sees anything to bomb
internal int at_scan(ee_player *pl, unsigned idx, ee_unit_type *atd, ee_unit_stats *ast, float r, float floor_w, struct at_cand *out, int max, int *seen) {
    static float cw[AT_CELLS][AT_CELLS], cn[AT_CELLS][AT_CELLS];
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0, nc = size / AT_CELL + 1, n = 0;
    if (nc > AT_CELLS) nc = AT_CELLS;
    *seen = 0;
    for (int x = 0; x < nc; x++) memset(cw[x], 0, (size_t)nc * sizeof **cw);
    for (int o = 1; o < nplayers(); o++) {
        ee_player *op = player_at(o);
        if (!op || !is_enemy(pl, op)) continue;
        int oi = player_get_index(op) & 15;
        FOR_PLAYER_UNITS(u, op) {
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
            int c = unit_type_get_class_id(td), t = unit_type_get_id(td);
            if (is_air_class(c) || is_wall(t) || c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO) continue;
            ivec2 p = unit_get_tile(u);
            int x = p.x / AT_CELL, y = p.y / AT_CELL, hp = unit_get_hp(u);
            int shot = st_shot_t(atd, ast, (int)idx, td, unit_get_stats(u), oi);
            if (x < 0 || y < 0 || x >= nc || y >= nc || shot <= 0 || hp <= 0) continue;
            float v = is_citizen_type(t) ? 120.0f : dct_worth(pl, t) + (class_is_building(c) ? 100.0f : 0.0f);
            cw[x][y] += shot >= hp ? v : v * AD_PARTIAL * (float)shot / (float)hp;
            *seen = 1;
        }
    }
    if (!*seen) return 0;
    for (int x = 0; x < nc; x++)   // a cell with its neighbours: what a blast in it may reach
        for (int y = 0; y < nc; y++) {
            float s = 0;
            for (int i = x > 0 ? x - 1 : 0; i <= x + 1 && i < nc; i++)
                for (int j = y > 0 ? y - 1 : 0; j <= y + 1 && j < nc; j++) s += cw[i][j];
            cn[x][y] = cw[x][y] > 0 ? s : 0.0f;
        }
    for (int k = 0; k < AT_CANDS && n < max; k++) {
        int bx = -1, by = -1;
        for (int x = 0; x < nc; x++)
            for (int y = 0; y < nc; y++) if (cn[x][y] > 0 && (bx < 0 || cn[x][y] > cn[bx][by])) { bx = x; by = y; }
        if (bx < 0 || cn[bx][by] < floor_w) break;   // nothing left that could be worth it
        cn[bx][by] = 0;
        struct at_cand best = { 0 }, clean = { 0 };   // the cell's best blast, and its best with none of its own side in it
        for (struct grid_it it = grid_it_box(bx * AT_CELL + AT_CELL / 2, by * AT_CELL + AT_CELL / 2, AT_CELL / 2, 1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            ee_player *o = it.td ? unit_get_owner(u) : NULL;
            ivec2 p = unit_get_tile(u);
            if (!o || !is_enemy(pl, o) || p.x / AT_CELL != bx || p.y / AT_CELL != by || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
            int c = unit_type_get_class_id(it.td);
            if (is_air_class(c) || is_wall(unit_type_get_id(it.td)) || c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO) continue;
            vec3 q = unit_get_pos(u);
            int fr = 0;
            float w = at_blast(pl, idx, atd, ast, NULL, q.x, q.y, r, AT_SAFE, AT_SAFE_AIR, &fr);
            struct at_cand e = { u, unit_get_serial(u), player_get_index(o) & 15, fr, q.x, q.y, w };
            if (w > best.w) best = e;
            if (!fr && w > clean.w) clean = e;
        }
        if (clean.u) best = clean;
        if (!best.u) continue;
        int i = n++;   // the most worth first, a clean one before one with its own side in it
        while (i > 0 && ((!best.friends && out[i - 1].friends) || (!best.friends == !out[i - 1].friends && best.w > out[i - 1].w))) { out[i] = out[i - 1]; i--; }
        out[i] = best;
    }
    return n;
}
// THE PICTURE reckoned at type: each gun's fire at it (the game's numbers), the fighters', its speed and hit points
internal struct dct_st *at_picture(ee_player *pl, unsigned idx, int type) {
    struct dct_st *d = &g_dct[idx], *a = &g_atd[idx];
    ee_unit_type *atd = type_data(type), *btd = d->ref >= 0 ? type_data(d->ref) : NULL;
    if (!atd || !btd) return NULL;
    ee_unit_stats *ast = st_rec(pl, type), *bst = st_rec(pl, d->ref);
    *a = *d;
    for (int k = 0; k < a->n; k++) {
        int o = a->t[k].owner, t = a->t[k].type > 0 ? a->t[k].type : d->aatype[o];
        ee_unit_type *td = t > 0 ? type_data(t) : NULL;
        float was = td ? dct_dps(td, o, btd, bst, (int)idx, NULL) : 0.0f;
        if (was > 0) a->t[k].dps *= dct_dps(td, o, atd, ast, (int)idx, NULL) / was;
        a->t[k].dps *= AT_HIT / AD_HIT;
    }
    for (int o = 0; o < 16; o++) {
        ee_unit_type *gtd = d->aatype[o] > 0 ? type_data(d->aatype[o]) : NULL, *ftd = d->ftype[o] > 0 ? type_data(d->ftype[o]) : NULL;
        if (gtd) a->aadps[o] = dct_dps(gtd, o, atd, ast, (int)idx, &a->aar[o]) * (AT_HIT / AD_HIT);
        if (ftd) { a->fsortie[o] = dct_fighter(ftd, o, atd, ast, (int)idx, &a->fdps[o]) * (AT_HIT / AD_HIT); a->fdps[o] *= AT_HIT / AD_HIT; }
    }
    a->ref = (short)type;
    a->speed = ast ? unit_stats_get_speed(ast) : 0.0f;
    if (a->speed < 0.2f) a->speed = 1.0f;
    a->maxhp = (float)unit_type_hp_max(atd, ast);
    a->cost = (int)at_price(pl, type);
    return a;
}
// THE WAY from -> at -> from: its damage straight, or round by a point AT_WP_R off the target (*wp; x -1: straight)
// where that takes AT_WP_GAIN of it or less and the way out stays within reach; -1: no way within reach
internal float at_way(struct dct_st *a, ee_player *pl, ivec2 from, ivec2 at, int owner, float reach, ivec2 *wp) {
    static const signed char k_dir[8][2] = { { 10, 0 }, { 7, 7 }, { 0, 10 }, { -7, 7 }, { -10, 0 }, { -7, -7 }, { 0, -10 }, { 7, -7 } };
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    float direct = sqrtf((float)ivec2_dist2(from, at)), best = -1.0f;
    *wp = iv2(-1, -1);
    if (direct <= reach) best = dct_sortie(a, from, at, from, AT_OVER_S);
    for (int k = 0; k < 8 && best != 0.0f; k++) {
        ivec2 w = iv2(at.x + k_dir[k][0] * AT_WP_R / 10, at.y + k_dir[k][1] * AT_WP_R / 10);
        if (w.x < 2 || w.y < 2 || w.x >= size - 2 || w.y >= size - 2) continue;
        if (sqrtf((float)ivec2_dist2(from, w)) + (float)AT_WP_R > reach) continue;
        struct dct_acc acc;
        memset(&acc, 0, sizeof acc);
        dct_way(a, &acc, from, w, NULL); dct_way(a, &acc, w, at, NULL);
        dct_over(a, &acc, at, AT_OVER_S, NULL);
        dct_way(a, &acc, at, w, NULL); dct_way(a, &acc, w, from, NULL);
        float dmg = dct_total(a, &acc);
        if (best < 0 || dmg < (wp->x < 0 ? best * AT_WP_GAIN : best)) { best = dmg; *wp = w; }
    }
    if (best >= 0 && a->has_aa[owner & 15] && !ah_looked(pl, at)) best += a->aadps[owner & 15] * (2.0f * a->aar[owner & 15] / a->speed + AT_OVER_S);
    return best;
}
// what is left of a sortie: from p to its target (at; x -1: the bomb gone or given up) and home - by the point of its
// way round where it has one (out: not passed yet on the way in)
internal float at_rest(struct dct_st *a, const struct at_bomber *b, ivec2 p, ivec2 at, ivec2 home, int out) {
    struct dct_acc acc;
    memset(&acc, 0, sizeof acc);
    if (at.x >= 0) {
        if (b->wpd && out) { dct_way(a, &acc, p, b->wp, NULL); p = b->wp; }
        dct_way(a, &acc, p, at, NULL);
        dct_over(a, &acc, at, AT_OVER_S, NULL);
        p = at;
    }
    if (b->wpd && (float)ivec2_dist2(p, b->wp) > AT_WP_NEAR * AT_WP_NEAR) { dct_way(a, &acc, p, b->wp, NULL); p = b->wp; }
    dct_way(a, &acc, p, home, NULL);
    return dct_total(a, &acc);
}
// an order to a plane, in its Airport (the game's air order) or in the air
internal int at_order(ee_unit *u, ee_unit *target, ivec2 to) {
    if (as_order(u, target ? goal_attack(u, target) : goal_move((float)to.x + 0.5f, (float)to.y + 0.5f))) return 1;
    return unit_on_map(u) && unit_goal(u, target ? goal_attack(u, target) : goal_move((float)to.x + 0.5f, (float)to.y + 0.5f), 0, 0x1F40);
}
internal int at_ready(ee_unit *u, struct at_bomber *b) {
    ee_unit_type *td = unit_get_type_data(u);
    return b->state == ATS_IDLE && !unit_get_goal(u) && unit_get_ammo(u) > 0 && unit_get_hp(u) * 100 >= unit_type_hp_max(td, unit_get_stats(u)) * AF_READY_PCT;
}
// it turns home with its bomb - round the point of its way where it came by one (d: a picture with its Airports)
internal void at_turn(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *d, struct at_bomber *b, ee_unit *u, int why, uint32_t now) {
    int pk = dct_port(d, u), home = b->home ? b->home : pk >= 0 ? d->port_id[pk] : 0;
    b->state = ATS_HOME; b->tgt = 0; b->out = 1; b->back_t = now;
    if (b->wpd && unit_on_map(u) && (float)ivec2_dist2(unit_get_tile(u), b->wp) > AT_WP_NEAR * AT_WP_NEAR && at_order(u, NULL, b->wp)) { b->state = ATS_BACK; b->back_t = now; }
    else if (home && unit_on_map(u)) as_rebase(pl, b->id, (unsigned)home);
    s->turned[why]++;
    if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber turns home with its bomb at %d,%d - %s (its target at %.0f,%.0f, the blast worth %.0f there)\n", idx, now / 60000.0,
                          unit_get_tile(u).x, unit_get_tile(u).y, k_ata[why], b->tx, b->ty, b->last_w);
}
// THE LAST LOOK: the bombers out
internal void at_watch(ee_player *pl, unsigned idx, struct at_st *s, uint32_t now) {
    struct dct_st *a = s->type >= 0 && g_atd[idx].ref == s->type ? &g_atd[idx] : NULL;
    for (int k = 0; k < s->nb; k++) {
        struct at_bomber *b = &s->b[k];
        ee_unit *u = unit_by_id((unsigned)b->id);
        if (b->state == ATS_IDLE || !unit_same(u, b->id) || !unit_alive(u)) continue;   // (lost: the look's)
        ee_unit_type *atd = unit_get_type_data(u);
        ee_unit_stats *ast = unit_get_stats(u);
        if (!unit_on_map(u)) {   // in its Airport: not off yet, or back
            if (b->out || now - b->t0 >= 30000) {
                if (b->out) {
                    s->back++;
                    if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber back in its Airport after %u s, %d of its %d hit points left (its plan expected %.0f damage, it took %d), %s, %.0f tiles past its target after it\n",
                                          idx, now / 60000.0, (now - b->t0) / 1000, unit_get_hp(u), unit_type_hp_max(atd, ast), b->dmg0, b->hp0 - unit_get_hp(u), b->loaded ? "its bomb aboard" : "its bomb gone", b->past);
                }
                b->state = ATS_IDLE; b->tgt = 0; b->out = 0; b->drop_t = 0;
                cl_end(u, CLW_BOMBERS);
            }
            continue;
        }
        b->out = 1;
        cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY);
        vec3 p = unit_get_pos(u);
        if (!unit_get_ammo(u) && (b->state == ATS_BACK || b->state == ATS_HOME)) {
            float pd = sqrtf((p.x - b->tx) * (p.x - b->tx) + (p.y - b->ty) * (p.y - b->ty));
            if (pd > b->past && pd < 40.0f && unit_get_hp(u) != b->hp_seen) b->past = pd;   // (where it was still shot at)
        }
        b->hp_seen = unit_get_hp(u);
        ivec2 pt = unit_get_tile(u);
        ee_unit *t = b->tgt ? unit_by_id((unsigned)b->tgt) : NULL, *cur = fl_target_of(u);
        int loaded = unit_get_ammo(u) > 0, tok = b->tgt && unit_same(t, b->tgt) && unit_alive(t) && unit_on_map(t);
        if (b->drop_t && now - b->drop_t >= AT_TALLY_MS) {   // what the bomb took: the blast's worth before less what stands
            int fr = 0;
            float left = at_blast(pl, idx, atd, ast, u, b->tx, b->ty, s->area, 0.0f, 0.0f, &fr), took = b->last_w > left ? b->last_w - left : 0.0f;
            s->worth_hit += (unsigned)took; b->drop_t = 0;
            if (g_log) log_locked("# atomic: P%u at %.1f min: the bomb at %.0f,%.0f took %.0f of the %.0f worth in its blast\n", idx, now / 60000.0, b->tx, b->ty, took, b->last_w);
        }
        if (b->state == ATS_OUT || b->state == ATS_ATTACK) {
            if (!loaded) {   // the bomb is gone
                int fr = 0;
                at_blast(pl, idx, atd, ast, u, b->tx, b->ty, s->area, 0.0f, 0.0f, &fr);
                s->dropped++; s->friends_hit += (unsigned)fr;
                b->drop_t = now ? now : 1;
                b->state = b->wpd ? ATS_BACK : ATS_HOME; b->back_t = now;
                if (b->wpd) at_order(u, NULL, b->wp);
                if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber's bomb gone at %.0f,%.0f (the bomber at %d,%d, %d hit points) - the blast worth %.0f at its last look, %d of its own side's units in it%s\n",
                                      idx, now / 60000.0, b->tx, b->ty, pt.x, pt.y, unit_get_hp(u), b->last_w, fr, fr ? " - FRIENDLY FIRE" : "");
                continue;
            }
            int why = -1;
            if (!tok) why = ATA_GONE;
            else if (cur && cur != t) why = ATA_OTHER;
            else if (now - b->t0 >= AT_RUN_MS) why = ATA_LATE;
            if (why < 0) {
                vec3 q = unit_get_pos(t);
                b->tx = q.x; b->ty = q.y;
                float d2 = (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y);
                if (b->state == ATS_OUT && ((float)ivec2_dist2(pt, b->wp) <= AT_WP_NEAR * AT_WP_NEAR || !unit_get_goal(u))) {   // round the point: at its target now
                    if (at_order(u, t, pt)) b->state = ATS_ATTACK;
                } else if (d2 <= AT_LAST_D * AT_LAST_D) {
                    int fr = 0;
                    b->last_w = at_blast(pl, idx, atd, ast, u, q.x, q.y, s->area, AT_SAFE_LAST, AT_SAFE_LAST_AIR, &fr);
                    if (fr) why = ATA_FRIENDS;
                    else if (b->last_w < AT_KEEP_X * s->price) why = ATA_WORTH;
                }
                if (why < 0 && a) {   // THE WAY HOME's rule: what is left of its sortie against its hit points
                    int pk = dct_port(a, u);
                    ivec2 home = pk >= 0 ? a->port[pk] : b->from;
                    float hp = (float)unit_get_hp(u), way_home = at_rest(a, b, pt, iv2(-1, -1), home, 0);
                    float need = at_rest(a, b, pt, unit_get_tile(t), home, b->state == ATS_OUT) * AD_MARGIN_HOME + AD_RESERVE * a->maxhp;
                    if (hp < need && hp >= way_home) why = ATA_HP;   // (it can't make it home either way: its bomb first)
                }
            }
            if (why >= 0) at_turn(pl, idx, s, &g_dct[idx], b, u, why, now);
        } else if (b->state == ATS_BACK) {   // round the point home (with its bomb and after something on the way: home at once)
            if ((float)ivec2_dist2(pt, b->wp) <= AT_WP_NEAR * AT_WP_NEAR || !unit_get_goal(u) || now - b->back_t >= 60000 || (loaded && cur)) {
                int pk = dct_port(&g_dct[idx], u), home = b->home ? b->home : pk >= 0 ? g_dct[idx].port_id[pk] : 0;
                if (home) as_rebase(pl, b->id, (unsigned)home);
                b->state = ATS_HOME;
            }
        } else if (loaded && cur && now - b->back_t >= 3000) { b->wpd = 0; at_turn(pl, idx, s, &g_dct[idx], b, u, ATA_OTHER, now); }   // on its way home with its bomb and after something: home
        b->loaded = (uint8_t)loaded;
    }
}
// BOUGHT: saved for, ordered when the stock holds its price; an Airport asked for when it has none
internal void at_train(ee_player *pl, unsigned idx, struct at_st *s, int type, int have, uint32_t now) {
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) return;
    int building, ap = af_airports(um, &building);
    if (ap + building < 1) {
        if (!GAME_AI(idx) && ut_has(UT(B_AIRPORT))) { g_bd_airport[idx] = now ? now : 1; if (g_bd_airport_n[idx] < 1) g_bd_airport_n[idx] = 1; }
        return;
    }
    if (!ap) return;
    float share = 1.0f;
    for (int r = 2; r < 7; r++) {
        int c = unit_cost(pl, type, r);
        if (c > 0 && (float)player_get_stock(pl, r) / (float)c < share) share = (float)player_get_stock(pl, r) / (float)c;
    }
    if (share < 1.0f) { sv_want(idx, SV_AIR, type, share, base_threatened(idx)); return; }
    int req[4] = { type, 1, 0, 0 };
    unsigned got = 0;
    g_priority_mil = 1;
    hook_train_units(um, req, (uintptr_t)&got);
    g_priority_mil = 0;
    if (!got) { sv_want(idx, SV_AIR, type, 1.0f, base_threatened(idx)); return; }   // (the rows above the order: its price stays held)
    s->trained += got; s->asked += (int)got; s->asked_t = now ? now : 1;
    if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber (type %d) ordered - it has %d, a blast worth %.0f known at %d,%d (its price %.0f)\n", idx, now / 60000.0, type, have,
                          s->best_w, s->best_at.x, s->best_at.y, s->price);
}
internal void atomic_tick(ee_player *pl, uint32_t now) {
    unsigned idx = (unsigned)player_get_index(pl) & 15;
    struct at_st *s = &g_at[idx];
    if (!at_on(pl, idx)) return;
    if (now < s->t) { memset(s, 0, sizeof *s); s->type = -1; }
    if (s->nb && (now < s->watch_t || now - s->watch_t >= AT_WATCH)) { s->watch_t = now; at_watch(pl, idx, s, now); }
    if (s->t && now - s->t < AT_EVERY) return;
    s->t = now ? now : 1;
    at_types();
    struct dct_st *d = &g_dct[idx];
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!g_at_nt || !um || current_epoch(pl) + 1 < 10) return;
    // its atomic bombers: held the game's way, as the wing's; the lost out of the list
    static ee_unit *bomb[AT_N];
    int nb = 0, m = 0, type = -1;
    for (int k = 0; k < g_at_nt; k++) {
        uint8_t *q = type_list(um, g_at_types[k]);
        for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && nb < AT_N; j++) {
            ee_unit *u = deque_at(q, f + j);
            if (u && unit_alive(u) && unit_get_owner(u) == pl) bomb[nb++] = u;
        }
    }
    for (int k = 0; k < s->nb; k++) {
        ee_unit *u = unit_by_id((unsigned)s->b[k].id);
        if (unit_same(u, s->b[k].id) && unit_alive(u) && unit_get_owner(u) == pl) { s->b[m++] = s->b[k]; continue; }
        s->lost++; s->lost_loaded += s->b[k].loaded && s->b[k].state != ATS_IDLE;
        if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber lost%s (its target at %.0f,%.0f; its plan expected %.0f damage of its %d hit points; last shot at %.0f tiles past its target)\n", idx, now / 60000.0,
                              s->b[k].state == ATS_IDLE ? " at home" : s->b[k].loaded ? " with its bomb" : " after its bomb", s->b[k].tx, s->b[k].ty, s->b[k].dmg0, s->b[k].hp0, s->b[k].past);
    }
    s->nb = m;
    for (int i = 0; i < nb; i++) {
        int id = unit_get_serial(bomb[i]), k = 0;
        while (k < s->nb && s->b[k].id != id) k++;
        if (k < s->nb || s->nb >= AT_N) continue;
        if (!unit_get_ai_held(bomb[i])) player_hold_unit(pl, bomb[i]);
        struct at_bomber *b = &s->b[s->nb++];
        memset(b, 0, sizeof *b);
        b->id = id; b->loaded = unit_get_ammo(bomb[i]) > 0;
        if (s->asked > 0) s->asked--;
        if (as_flying(bomb[i]) && unit_get_goal(bomb[i])) { b->t0 = now; at_turn(pl, idx, s, d, b, bomb[i], ATA_LOAD, now); }   // out on an order it has no record of
    }
    if (s->asked && now - s->asked_t >= AF_STRONG_MS) s->asked = 0;   // asked long ago and none came
    // the type reckoned with: its bombers', else the strongest it may train (world.c may_build: its price aside - it is saved for)
    if (nb) type = unit_type_id(bomb[0]);
    for (int k = 0; !nb && k < g_at_nt; k++) {
        int t = g_at_types[k];
        if (may_build(pl, t) && (type < 0 || unit_type_get_attack(type_data(t)) > unit_type_get_attack(type_data(type)))) type = t;
    }
    s->type = type; s->best_w = 0; s->best_why = ATW_NONE; s->ncand = 0;
    if (type < 0 || d->ref < 0) return;   // none to fly or buy; no picture (airstrike.c)
    ee_unit_type *atd = type_data(type);
    ee_unit_stats *ast = st_rec(pl, type);
    struct dct_st *a = at_picture(pl, idx, type);
    if (!a) return;
    s->area = ast && unit_stats_get_area(ast) > 0 ? unit_stats_get_area(ast) : unit_type_get_area(atd);
    s->price = at_price(pl, type);
    static struct at_cand cand[AT_CANDS];
    int seen = 0, nc = s->area > 0 ? at_scan(pl, idx, atd, ast, s->area, AT_KEEP_X * s->price, cand, AT_CANDS, &seen) : 0;
    s->ncand = nc;
    float type_reach = 1.0e9f;
    if (ast && unit_stats_get_flight_ms(ast) > 0 && a->speed > 0 && PV(idx, g_v_as_reach, 1)) type_reach = (float)unit_stats_get_flight_ms(ast) / 1000.0f * a->speed * AS_REACH;
    // each target, the best first: the bomber ready that gets there; else what keeps one from it
    int ready = 0, wanted = 0, still = 0, why_best = seen ? ATW_WORTH : ATW_NONE, door = -1;
    for (int i = 0; i < nb; i++) { int k = 0; while (k < s->nb && s->b[k].id != unit_get_serial(bomb[i])) k++; ready += k < s->nb && at_ready(bomb[i], &s->b[k]); }
    for (int c = 0; c < nc; c++) {
        struct at_cand *g = &cand[c];
        ivec2 at = iv2((int)g->x, (int)g->y);
        int why = ATW_GO, busy = 0;
        if (!c) { s->best_w = g->w; s->best_at = at; }
        for (int k = 0; k < s->nb && !busy; k++)   // one bomb a blast
            busy = s->b[k].state != ATS_IDLE && s->b[k].state != ATS_HOME && (s->b[k].tx - g->x) * (s->b[k].tx - g->x) + (s->b[k].ty - g->y) * (s->b[k].ty - g->y) <= 4.0f * s->area * s->area;
        if (busy) continue;
        if (g->w < AT_GO_X * s->price) why = ATW_WORTH;
        else if (g->friends) why = ATW_FRIENDS;
        ee_unit *go = NULL;
        ivec2 gwp = iv2(-1, -1), gfrom = at;
        float gdmg = 0;
        int in_reach = 0, guns = 0;
        if (why == ATW_GO) {
            for (int i = 0; i < nb; i++) {   // the bombers ready, the first that gets there and home
                int k = 0;
                while (k < s->nb && s->b[k].id != unit_get_serial(bomb[i])) k++;
                if (k >= s->nb || !at_ready(bomb[i], &s->b[k])) continue;
                ivec2 from = dct_start(a, bomb[i]), wp;
                float dmg = at_way(a, pl, from, at, g->owner, as_reach(idx, bomb[i], 0), &wp);
                if (dmg < 0) continue;
                in_reach = 1;
                if (dmg * AD_MARGIN + AD_RESERVE * a->maxhp >= (float)unit_get_hp(bomb[i])) { guns = 1; continue; }
                go = bomb[i]; gwp = wp; gfrom = from; gdmg = dmg;
                break;
            }
            for (int k = 0; !go && !in_reach && k < a->nport; k++) {   // none ready: one bought would fly from an Airport
                ivec2 wp;
                float dmg = at_way(a, pl, a->port[k], at, g->owner, type_reach, &wp);
                if (dmg < 0) continue;
                in_reach = 1;
                guns |= dmg * AD_MARGIN + AD_RESERVE * a->maxhp >= a->maxhp;
                if (!guns) break;
            }
            if (!a->nport && !nb) in_reach = 1;   // no Airport yet: one is asked for with the first bomber
            why = go ? ATW_GO : !in_reach ? ATW_REACH : guns ? ATW_GUNS : ATW_BUSY;
        }
        if (!c || (why_best != ATW_GO && why > why_best)) why_best = why;
        if (why == ATW_GUNS && door < 0) door = c;
        // WORTH IT: one more wanted for it - it gets there now
        if (!g->friends && (why == ATW_BUSY || why == ATW_GO)) { wanted += g->w >= AT_BUY_X * s->price; still++; }
        if (!go) continue;
        int k = 0;
        while (k < s->nb && s->b[k].id != unit_get_serial(go)) k++;
        struct at_bomber *b = &s->b[k];
        if (!cl_take(go, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY)) continue;
        if (!at_order(go, gwp.x >= 0 ? NULL : g->u, gwp)) { cl_end(go, CLW_BOMBERS); continue; }
        int pk = dct_port(a, go);
        b->state = gwp.x >= 0 ? ATS_OUT : ATS_ATTACK; b->wpd = gwp.x >= 0; b->wp = gwp; b->from = gfrom;
        b->tgt = g->id; b->home = pk >= 0 ? a->port_id[pk] : 0; b->t0 = now ? now : 1; b->out = 0; b->drop_t = 0;
        b->tx = g->x; b->ty = g->y; b->worth = b->last_w = g->w; b->loaded = 1;
        b->dmg0 = gdmg; b->past = 0; b->hp0 = b->hp_seen = unit_get_hp(go);
        s->sorties++; ready--;
        int esc = 0;
        if (a->nf[g->owner & 15] > 0) {   // THE ESCORT: short of the target on its way in
            ivec2 f0 = gwp.x >= 0 ? gwp : gfrom;
            float dx = (float)(f0.x - at.x), dy = (float)(f0.y - at.y), l = sqrtf(dx * dx + dy * dy);
            if (l > AT_ESCORT_OFF) {
                g_at_escort[idx].at = iv2(at.x + (int)(dx / l * AT_ESCORT_OFF), at.y + (int)(dy / l * AT_ESCORT_OFF));
                g_at_escort[idx].t = now ? now : 1; g_at_escort[idx].want = esc = AT_ESCORT;
            }
        }
        if (g_log) log_locked("# atomic: P%u at %.1f min: an atomic bomber at type %d of P%d at %.0f,%.0f - the blast (%.1f tiles) worth %.0f, its price %.0f; from %d,%d, %d tiles, %s %d,%d; damage expected %.0f of its %d hit points, "
                              "anti-air known %d%s\n", idx, now / 60000.0, unit_type_id(g->u), g->owner, g->x, g->y, s->area, g->w, s->price, gfrom.x, gfrom.y, (int)sqrtf((float)ivec2_dist2(gfrom, at)),
                              gwp.x >= 0 ? "round by" : "straight at", gwp.x >= 0 ? gwp.x : at.x, gwp.x >= 0 ? gwp.y : at.y, gdmg, unit_get_hp(go), a->n, esc ? ", an escort asked for" : "");
        for (int j = 0; g_log && g_autotest && j < a->n; j++)
            if (ivec2_dist2(a->t[j].at, at) <= 30 * 30)
                log_locked("# atomic:   a gun known: type %d of P%d at %d,%d (%d tiles from the target), reach %.1f, %.1f a second at it\n", a->t[j].type, a->t[j].owner, a->t[j].at.x, a->t[j].at.y,
                           (int)sqrtf((float)ivec2_dist2(a->t[j].at, at)), a->t[j].r, a->t[j].dps);
    }
    s->best_why = why_best; s->whys[why_best]++;
    // THE DOOR: a bomber ready and the guns in its way - the value wing's position
    if (door >= 0 && ready > 0) { g_at_door[idx].at = iv2((int)cand[door].x, (int)cand[door].y); g_at_door[idx].t = now ? now : 1; s->doors++; }
    // BOUGHT: as many as there are targets worth one, at most AT_MAX; THE WISH lasts AT_WANT_MS while a target worth a
    // sortie is left (a blast's worth comes and goes with the units in it: a saving begun at a look and dropped at the
    // next never bought one)
    if (wanted > AT_MAX) wanted = AT_MAX;
    if (wanted) { if (wanted > s->want_n || !s->want_t || now - s->want_t >= AT_WANT_MS) s->want_n = wanted; s->want_t = now ? now : 1; }
    else if (s->want_t && now - s->want_t < AT_WANT_MS && still) wanted = s->want_n < still ? s->want_n : still;
    if (nb + s->asked < wanted && may_build(pl, type)) at_train(pl, idx, s, type, nb, now);
    if (g_log && g_autotest && (!s->log_t || now - s->log_t >= 60000)) {
        s->log_t = now ? now : 1;
        log_locked("# atomic: P%u at %.1f min: %d atomic bombers (%d ready, %d asked for; type %d, its blast %.1f tiles, its price %.0f), wanted %d | the best blast worth %.0f at %d,%d of %d weighed: %s | "
                   "so far %u ordered, %u sorties, %u bombs dropped (worth taken %u), %u back, lost %u (%u with the bomb), its own side's units in a blast %u | turned home %u: %u target gone, %u after something else, "
                   "%u its own side in the blast, %u no longer worth it, %u its hit points, %u out too long, %u no record | the wing asked to open the guns %u looks, escorts %u fighters\n",
                   idx, now / 60000.0, nb, ready, s->asked, type, s->area, s->price, wanted, s->best_w, s->best_at.x, s->best_at.y, nc, k_atw[why_best],
                   s->trained, s->sorties, s->dropped, s->worth_hit, s->back, s->lost, s->lost_loaded, s->friends_hit,
                   s->turned[0] + s->turned[1] + s->turned[2] + s->turned[3] + s->turned[4] + s->turned[5] + s->turned[6], s->turned[ATA_GONE], s->turned[ATA_OTHER], s->turned[ATA_FRIENDS], s->turned[ATA_WORTH],
                   s->turned[ATA_HP], s->turned[ATA_LATE], s->turned[ATA_LOAD], s->doors, s->escorts);
    }
}
internal void atomic_new_game(void) { memset(g_at, 0, sizeof g_at); memset(g_at_escort, 0, sizeof g_at_escort); g_at_nt = -1; }
