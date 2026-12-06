// THE SEA START (the player 2026-12-05, after expand.c's LANDFALL had put a nomad start's citizens ashore beside their
// own island: "next make it work if far away from land, the ai has to explore with its boat, and also must explore land
// its find to enure its a viable start"): an AI with no town at all - no Town Center, Capitol or Settlement, standing or
// laid - and citizens aboard a transport of its. Its first town has to stand where it can live: one laid on a rock with
// three trees, its 100 wood spent, can never make another (priority.c THE FIRST TOWN).
//   THE LAND AS SEEN - every look, the map in cells of XP_CELL tiles (explore.c's): per cell its land (the first land
//     tile it has explored there), the trees, the ground (that land's other tiles), the food (a forage bush SST_BUSH, an
//     animal or a fish 1) and the mines it has explored on that land. A place is a cell with the 8 round it of the same
//     land (24 x 24 tiles), its spot the gold mine there, else a stone or iron mine, else a bush, else the cell's own
//     land: build.c lays the Town Center 2 to BD_SEA_R tiles from it. A place with another player's building on a tile
//     it has explored is taken, and so is one whose spot's own cell is (another cell's place may name the same mine). A
//     place lives (sst_viable) at level 0 with SST_TREES trees, SST_FOOD food and a mine of stone or gold; at level 1
//     with half the trees and half the food; at level 2 with SST_TREES_L2 trees and some food (a Town Center with no
//     food in reach trains nobody: one settled on 18 trees and an iron mine after 10 minutes at sea); at level 3 with
//     SST_TREES_MIN trees. Level 1 opens after SST_LEVEL_T at sea, level 2 after twice that, level 3 only when no sea is
//     left to explore; the strictest level with a place comes first, the nearest place of that level.
//   SAILING - the transport (claimed, CLP_TASK) sweeps the sea (sst_sweep): of 16 headings the one whose ray of SST_RAY
//     tiles crosses the most it hasn't explored before a land it knows or the map's edge, the way it holds kept while it
//     is as good; the ray's end its goal - a new one there, when it stops short (land in the dark) or after SST_GOAL_T.
//     No ray into the dark: explore.c's goals on its sea (the explored water beside the dark nearest it). explore.c's
//     goals alone, the nearest to where it set out first, put the dark's edge a few tiles ahead each time: 300 goals in
//     25 minutes round the middle of the sea, some 50 cells of land seen. Each look, a place known on a land with a shore
//     on that sea: one that lives at level 0 has the citizens put off there to settle; else the nearest that lives at a
//     level open, else the nearest land with more of it in the dark (an explored tile of it beside one not explored) not
//     given up, is landed on to be explored (the player 2026-12-06, watching: "it should land on the first land it can
//     find and send all its citezens to explore deep into the land and only return to the ship if its shure the found
//     land is a bust. right now it gives up on abselutly viable islands to ship around for 10 mor eminutes" - before,
//     two scouts 24 tiles round the shore for 2.5 minutes, and only a land with 6 trees or 48 tiles of ground seen). A
//     land seen to its ends from the sea is known: it lives at a level or not, never landed on to look.
//   LANDING - the unload at the shore nearest the place, again every SST_REISSUE; not empty SST_UNLOAD_T after the
//     transport came within SST_CLOSE tiles of the shore, or not there SST_TRIP_T and SST_TRIP_TILE a tile after it set
//     off: that shore given up (none within SST_BAD_R landed on again). The place taken meanwhile: on to another.
//   EXPLORING THE LAND - every citizen ashore explores it (SST_SCOUTS at most; explore.c's goals on their land, each the
//     edge nearest it and none within XP_SPREAD of another's - all of them claimed: the work and the food search leave
//     them alone). A place on it that lives at level 0: settled at once. Nobody with an edge to go to two looks running
//     (the land explored to its ends, as far as it can be walked), or SST_LOOK_MAX gone: the best place of the strictest
//     level open, level 1 at least, is settled; none - the land is given up whole (its places still counted once a
//     level opens) and the citizens board again (the load every SST_REISSUE, SST_LOAD_T at most: those not aboard then
//     stay). Nobody aboard: settled where they are, the best place there at any level.
//   SETTLED - the town held until then (priority.c THE FIRST TOWN refuses every building while it sails, lands, looks
//     or boards) goes up at the place: build.c's first Town Center by its spot, no Town Center or Settlement elsewhere
//     meanwhile (a herd's Settlement laid at its old home across the water took the 100 wood, 4 citizens left for its
//     5). The place taken before its town is laid (two AIs found the same island): the nearest other place on that land
//     at any level, none - aboard again. The sea start ends with a town laid.
// LANDFALL (expand.c) leaves its transport alone. "# seastart:" lines, once a minute at sea what it knows.
// MEASURED 2026-12-06, tests/probes/start_sea.eeai (Small Islands large, 3 AIs, reveal_map=0, seeds 1-3; 5 citizens
// aboard 14-17 tiles from the nearest land, 100 wood): with the whole land explored by all its citizens, 9 of 9 settled
// on a place of level 0 - 8 of them 1.3 to 4.2 minutes after setting out (one land landed on), the ninth 13.5 and 14.5
// (two lands explored to their ends first, 129 to 405 s each). With two scouts 24 tiles round the shore: level 0 or 1,
// 1.3 to 9.7 minutes for 8, 23.6 for the ninth. Before the sea start: the citizens stayed aboard (LANDFALL reaches 10
// tiles). start_boat.eeai (off its own shore, the map unexplored), two scouts: 9 of 9, 0.9 to 8.7 minutes. Continental
// seeds 1-3: never started.
#define SST_EVERY 3000
#define SST_START_T 100
#define SST_GOAL_T 90000
#define SST_RAY 40
#define SST_HEADINGS 16
#define SST_REISSUE 20000
#define SST_UNLOAD_T 60000
#define SST_TRIP_T 60000      // and SST_TRIP_TILE a tile from the transport to the shore
#define SST_TRIP_TILE 2500
#define SST_CLOSE 8
#define SST_LOAD_T 120000
#define SST_SCOUTS XP_OTHERS  // the citizens exploring a land at once (each its goal noted in explore.c's g_xp_other)
#define SST_LOOK_MAX 900000   // a land looked at this long: done (an explorer that never runs out of goals)
#define SST_LANDS 256
#define SST_SHORE_R 24        // the shore found for a place: this far from its spot at most
#define SST_LEVEL_T 300000
#define SST_TREES 20
#define SST_FOOD 6
#define SST_TREES_L2 6
#define SST_TREES_MIN 4
#define SST_ANY 3   // every level
#define SST_BUSH 3
#define SST_BAD 16
#define SST_BAD_R 16          // a shore not landed on: none within this landed on again
enum { SST_NONE, SST_SAIL, SST_LAND, SST_LOOK, SST_BOARD, SST_SETTLED };
// ground: its land's tiles explored; edge: those (and its trees) beside a tile not explored - the land goes on in the dark
struct sst_cell { unsigned land; uint16_t trees; uint8_t food, stone, gold, iron, mine_res, taken, ground, edge; ivec2 at, mine, bush; };
struct sst_place { unsigned land; int trees, food, stone, gold, iron, cell, taken, ground; ivec2 spot; };
internal struct sst_st {
    uint8_t phase, look_first;    // look_first: SST_LAND lands to look at the land (else to settle)
    uint32_t t, t0, start, since, reissue, goal_t, log_t, close_t, sail_log_t, trip;   // t0: THE START's last check; close_t: SST_LAND's transport by the shore since; trip: its time to get there
    ee_unit *ship; int ship_id;
    ivec2 origin, goal, shore, spot;
    unsigned land; int ocean, level, heading, sweep;   // sweep: the goal a sweep's (else explore.c's)
    struct { ee_unit *u; int id; ivec2 g; uint32_t t; } sc[SST_SCOUTS];
    int nbad; struct { unsigned land; ivec2 at; int whole; } bad[SST_BAD];   // given up: a land explored (whole), a shore not landed on
    int nopen; unsigned open[SST_LANDS];   // the lands with an edge (sst_scan): more of them to see
    struct sst_cell *cell; int n, size; ee_map *map;
    unsigned lands, boards, goals; int idle;   // idle: SST_LOOK's looks running with nobody exploring
} g_sst[16];
internal struct sst_place *g_sst_pl;   // the places of the AI whose cells were counted last (sst_scan: each look before its picks)
internal int g_sst_npl;

internal PRINTF_LIKE(3, 4) void sst_say(unsigned idx, uint32_t now, const char *fmt, ...) {
    if (!g_log) return;
    char buf[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    EnterCriticalSection(&g_lock);
    fprintf(g_log, "# seastart: P%u at %.1f min: %s\n", idx, now / 60000.0, buf);
    LeaveCriticalSection(&g_lock);
}
// the land at x, y: its own, else of a tile beside it (a tree's or a mine's tile can't be walked)
internal unsigned sst_land_at(int x, int y, int r) {
    unsigned l = area_id(iv2(x, y), 2);
    for (int d = 1; d <= r && !l; d++)
        for (int dy = -d; dy <= d && !l; dy++)
            for (int dx = -d; dx <= d && !l; dx++) if (dx == -d || dx == d || dy == -d || dy == d) l = area_id(iv2(x + dx, y + dy), 2);
    return l;
}
internal void sst_place_of(const struct sst_st *s, int k, struct sst_place *p);
// THE LAND AS SEEN: the cells anew, and the places round them
internal int sst_scan(struct sst_st *s, ee_player *pl, unsigned idx) {
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    int size = map ? (int)map_get_size(map) : 0;
    if (!tiles || size < XP_CELL) return 0;
    if (map != s->map || size != s->size || !s->cell) {
        free(s->cell);
        s->n = (size + XP_CELL - 1) / XP_CELL; s->size = size; s->map = map;
        s->cell = malloc((size_t)s->n * (size_t)s->n * sizeof *s->cell);
        if (!s->cell) { s->map = NULL; return 0; }
    }
    memset(s->cell, 0, (size_t)s->n * (size_t)s->n * sizeof *s->cell);
    for (int y = 0; y < size; y++)   // the lands first: a tree is counted for the cell's land alone
        for (int x = 0; x < size; x++) {
            struct sst_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
            ee_tile *t = tiles[y * size + x];
            if (c->land || !t || !xp_known(t, idx)) continue;
            unsigned l = area_id(iv2(x, y), 2);
            if (l && !area_id(iv2(x, y), 1)) { c->land = l; c->at = iv2(x, y); }
        }
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            struct sst_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
            ee_tile *t = tiles[y * size + x];
            if (!c->land || !t || !xp_known(t, idx)) continue;
            int mine;
            if (!wk_tile_site(map, size, x, y, 3)) {
                if (!(mine = area_id(iv2(x, y), 2) == c->land)) continue;
                c->ground += c->ground < 255;
            } else if ((mine = wk_tree_on(x, y, c->land)) != 0 && c->trees < 0xFFFF) c->trees++;
            if (mine && c->edge < 255 && xp_edge(tiles, size, idx, x, y)) c->edge++;
        }
    s->nopen = 0;
    for (int k = 0; k < s->n * s->n; k++) {
        if (!s->cell[k].edge) continue;
        int j = 0;
        while (j < s->nopen && s->open[j] != s->cell[k].land) j++;
        if (j == s->nopen && s->nopen < SST_LANDS) s->open[s->nopen++] = s->cell[k].land;
    }
    for (int k = 0; k < g_ter.nsite; k++) {
        int r = g_ter.site[k].res, x = g_ter.site[k].x, y = g_ter.site[k].y;
        if (r != 2 && (r < 4 || r > 6)) continue;
        struct sst_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
        ee_tile *t = x < size && y < size ? tiles[y * size + x] : NULL;
        if (!c->land || !t || !xp_known(t, idx)) continue;
        ee_unit *o = wk_tile_site(map, size, x, y, r);
        if (r == 2 && !o && area_id(iv2(x, y), 1)) { if (c->food < 250) c->food++; continue; }   // a fish (wk_tile_site takes bushes alone)
        if (!o || sst_land_at(x, y, 3) != c->land) continue;
        if (r == 2) { if (c->food < 250 - SST_BUSH) c->food += SST_BUSH; if (!c->bush.x && !c->bush.y) c->bush = iv2(x, y); continue; }
        if (r == 4 && c->stone < 250) c->stone++;
        if (r == 5 && c->gold < 250) c->gold++;
        if (r == 6 && c->iron < 250) c->iron++;
        int rank = r == 5 ? 3 : r == 4 ? 2 : 1;   // the gold first, then the stone
        if (rank > c->mine_res) { c->mine_res = (uint8_t)rank; c->mine = iv2(x, y); }
    }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // the animals: they walk, no site; another's buildings
        ee_unit *u = it.u;
        if (unit_owner_index(u) > 0 && unit_get_owner(u) != pl && class_is_building(unit_type_get_class_id(it.td))) {   // its tile explored
            int x = unit_get_x(u), y = unit_get_y(u);   // (explored_by said no of a Town Center beside which one settled: start_sea.eeai seed 1)
            if (x >= 0 && y >= 0 && x < size && y < size && tiles[y * size + x] && xp_known(tiles[y * size + x], idx)) s->cell[y / XP_CELL * s->n + x / XP_CELL].taken = 1;
            continue;
        }
        if (unit_type_get_resource_type(it.td) != 2 || !unit_moves(u) || unit_get_amount(u) <= 0 || food_fierce(unit_type_get_id(it.td)) ||
            !unit_on_map(u) || !explored_by(u, pl)) continue;
        int x = unit_get_x(u), y = unit_get_y(u);
        if (x < 0 || y < 0 || x >= size || y >= size) continue;
        struct sst_cell *c = &s->cell[y / XP_CELL * s->n + x / XP_CELL];
        if (c->land && area_id(iv2(x, y), 2) == c->land && c->food < 250) c->food++;
    }
    int nc = s->n * s->n;
    if (nc > g_sst_npl) {
        struct sst_place *np = realloc(g_sst_pl, (size_t)nc * sizeof *np);
        if (!np) return 0;
        g_sst_pl = np; g_sst_npl = nc;
    }
    for (int k = 0; k < nc; k++) sst_place_of(s, k, &g_sst_pl[k]);
    return 1;
}
// the place round cell k: it and the 8 round it of its land
internal void sst_place_of(const struct sst_st *s, int k, struct sst_place *p) {
    memset(p, 0, sizeof *p);
    const struct sst_cell *c0 = &s->cell[k];
    p->land = c0->land; p->cell = k;
    int cx = k % s->n, cy = k / s->n, mine = c0->mine_res, bush = c0->bush.x || c0->bush.y;
    p->spot = mine ? c0->mine : bush ? c0->bush : c0->at;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int x = cx + dx, y = cy + dy;
            if (x < 0 || y < 0 || x >= s->n || y >= s->n) continue;
            const struct sst_cell *c = &s->cell[y * s->n + x];
            p->taken |= c->taken;
            if (c->land != p->land) continue;
            p->trees += c->trees; p->food += c->food; p->ground += c->ground; p->stone += c->stone; p->gold += c->gold; p->iron += c->iron;
            if (c->mine_res > mine) { mine = c->mine_res; p->spot = c->mine; }
            else if (!mine && !bush && (c->bush.x || c->bush.y)) { bush = 1; p->spot = c->bush; }
        }
}
// the place's spot taken: the window of its own cell (another cell's place may name the same mine as its spot - one
// taken came back as "the one instead", start_boat.eeai seed 3)
internal int sst_spot_taken(const struct sst_st *s, ivec2 spot) {
    if (spot.x < 0 || spot.y < 0 || spot.x >= s->size || spot.y >= s->size) return 1;
    return g_sst_pl[spot.y / XP_CELL * s->n + spot.x / XP_CELL].taken;
}
internal int sst_viable(const struct sst_place *p, int level) {
    if (p->taken) return 0;
    if (level <= 0) return p->trees >= SST_TREES && p->food >= SST_FOOD && p->stone + p->gold > 0;
    if (level == 1) return p->trees >= SST_TREES / 2 && p->food >= SST_FOOD / 2;
    if (level == 2) return p->trees >= SST_TREES_L2 && p->food > 0;
    return p->trees >= SST_TREES_MIN;
}
internal int sst_bad(const struct sst_st *s, unsigned land, ivec2 p) {   // p on land: the land given up, or a shore by p
    for (int k = 0; k < s->nbad; k++)
        if (s->bad[k].land == land && (s->bad[k].whole || ivec2_dist2(s->bad[k].at, p) <= SST_BAD_R * SST_BAD_R)) return 1;
    return 0;
}
internal int sst_open(const struct sst_st *s, unsigned land) {
    for (int k = 0; k < s->nopen; k++) if (s->open[k] == land) return 1;
    return 0;
}
// worth landing on to look at: a land with more of it in the dark, not given up (one explored to its ends is known: it
// lives at a level or not - the 3 tiles of a rock seen whole from the sea not landed on)
internal int sst_lookable(const struct sst_st *s, const struct sst_place *p) {
    return !p->taken && !sst_bad(s, p->land, p->spot) && sst_open(s, p->land);
}
// a place: of the strictest level up to `level` with one (*lv), the nearest to `from`; only on `land` (0: any) within
// rmax of `around` (0: anywhere); with a shore on the sea `ocean` (0: none asked - *shore not set). look: else a land not
// given up worth looking at (sst_lookable; *lv -1). 1 found
internal int sst_pick(struct sst_st *s, ivec2 from, int level, unsigned land, ivec2 around, int rmax, int ocean, int look,
                      struct sst_place *out, ivec2 *shore, int *lv) {
    static uint8_t tried[65536];
    int nc = s->n * s->n;
    if (!s->cell || nc > 65536 || nc > g_sst_npl) return 0;
    for (int l = 0; l <= level + (look ? 1 : 0); l++) {
        int as_look = l > level;
        memset(tried, 0, (size_t)nc);
        for (int round = 0; round < 24; round++) {   // the nearest first, a shore on the sea asked of it
            int best = -1, bd = 0;
            for (int k = 0; k < nc; k++) {
                const struct sst_place *p = &g_sst_pl[k];
                if (tried[k] || !p->land || (land && p->land != land)) continue;
                if ((as_look ? !sst_lookable(s, p) : !sst_viable(p, l)) || sst_spot_taken(s, p->spot)) { tried[k] = 1; continue; }
                if (rmax > 0 && ivec2_dist2(p->spot, around) > rmax * rmax) { tried[k] = 1; continue; }
                int d = ivec2_dist2(p->spot, from);
                if (best < 0 || d < bd) { best = k; bd = d; }
            }
            if (best < 0) break;
            tried[best] = 1;
            struct sst_place bp = g_sst_pl[best];
            ivec2 o, w;
            if (ocean && !ex_shore(bp.land, ocean, bp.spot, SST_SHORE_R, &o, &w)) continue;
            if (ocean) *shore = o;
            *out = bp; *lv = as_look ? -1 : l;
            return 1;
        }
    }
    return 0;
}
internal int sst_level(const struct sst_st *s, uint32_t now) {
    int l = (int)((now - s->start) / SST_LEVEL_T);
    if (l > 2) l = 2;
    return l > s->level ? l : s->level;   // s->level: SST_ANY once the sea is explored
}
// what it knows, once a minute at sea: the places of each level (the cells' - neighbours count the same ground again),
// the lands it may land on to look at, the lands given up, the explored cells
internal void sst_census(struct sst_st *s, unsigned idx, uint32_t now, ivec2 at, int ocean) {
    int lv[4] = { 0 }, looks = 0, known = 0, taken = 0;
    for (int k = 0; k < s->n * s->n; k++) {
        const struct sst_place *p = &g_sst_pl[k];
        if (!p->land) continue;
        known++; taken += p->taken;
        for (int l = 0; l < 4; l++) if (sst_viable(p, l)) { lv[l]++; break; }
        looks += sst_lookable(s, p);
    }
    sst_say(idx, now, "at sea at %d,%d (sea %d), %u goals, level %d open: cells with land %d (%d taken), places of level 0 %d, 1 %d, 2 %d, 3 %d, "
            "to look at %d, lands and shores given up %d; goal %d,%d", at.x, at.y, ocean, s->goals, sst_level(s, now), known, taken, lv[0], lv[1], lv[2], lv[3], looks, s->nbad,
            s->goal.x, s->goal.y);
}
// THE SWEEP (see above): 1 and *out the goal
internal int sst_sweep(struct sst_st *s, unsigned idx, ivec2 at, ivec2 *out) {
    ee_tile **tiles = map_tile_table();
    int size = s->size, best = -1, bscore = 0;
    if (!tiles || size <= 2) return 0;
    for (int h = 0; h < SST_HEADINGS; h++) {
        float a = (float)h * 6.2831853f / SST_HEADINGS, dx = cosf(a), dy = sinf(a);
        int dark = 0;
        ivec2 end = at;
        for (int d = 2; d <= SST_RAY; d += 2) {
            int x = at.x + (int)lroundf(dx * (float)d), y = at.y + (int)lroundf(dy * (float)d);
            if (x < 1 || y < 1 || x >= size - 1 || y >= size - 1) break;
            ee_tile *t = tiles[y * size + x];
            ivec2 q = iv2(x, y);
            if (!t || (!area_id(q, 1) && !area_id(q, 2))) break;   // the map's edge (its corners: nothing that can be walked or sailed)
            if (xp_known(t, idx)) { if (!area_id(q, 1)) break; }  // a land it knows
            else dark++;
            end = q;
        }
        int turn = abs(h - s->heading) % SST_HEADINGS;
        if (turn > SST_HEADINGS / 2) turn = SST_HEADINGS - turn;
        int score = dark * 8 - turn;
        if (dark >= 3 && ivec2_dist2(end, at) >= 36 && (best < 0 || score > bscore)) { best = h; bscore = score; *out = end; }
    }
    if (best < 0) return 0;
    s->heading = best;
    return 1;
}
internal int sst_alive(ee_unit *u, int id, ee_player *pl) { return u && unit_get_serial(u) == id && unit_alive(u) && unit_get_owner(u) == pl; }
// its transport with the most citizens aboard (on the map, nothing else's: a landing's, the ferry's, a rescue's)
internal ee_unit *sst_find_ship(ee_player *pl) {
    ee_unit *best = NULL;
    int bn = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *sh = it.u;
        if (unit_get_owner(sh) != pl || !unit_alive(sh) || !unit_on_map(sh) || !is_transport(unit_type_get_id(it.td)) ||
            landing_has_unit(pl, sh) || expand_ship(sh)) continue;
        int n = ex_cargo_citizens(sh);
        if (n > bn) { bn = n; best = sh; }
    }
    return best;
}
// the citizens of its on the land (0: any), on the map, into list (max)
internal int sst_crew(ee_player *pl, unsigned land, ee_unit **list, int max) {
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && n < max; ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !is_citizen_type(unit_type_get_id(it.td))) continue;
        if (land && sst_land_at(unit_get_x(u), unit_get_y(u), 1) != land) continue;
        list[n++] = u;
    }
    return n;
}
internal void sst_free_crew(struct sst_st *s, ee_player *pl) {   // the crew's claims ended (on the land it landed on)
    ee_unit *crew[64];
    int n = sst_crew(pl, s->land, crew, 64);
    for (int k = 0; k < n; k++) cl_end(crew[k], CLW_EXPLORE);
    for (int k = 0; k < SST_SCOUTS; k++) s->sc[k].u = NULL;
    memset(g_xp_other[(unsigned)(s - g_sst) & 15], 0, sizeof g_xp_other[0]);
}
internal void sst_end(ee_player *pl, unsigned idx, struct sst_st *s, uint32_t now, const char *why) {
    sst_say(idx, now, "over (%s) after %.1f min: %u lands looked at, %u boardings, %u goals at sea", why, (now - s->start) / 60000.0, s->lands, s->boards, s->goals);
    sst_free_crew(s, pl);
    if (s->ship && sst_alive(s->ship, s->ship_id, pl)) cl_end(s->ship, CLW_EXPLORE);
    struct sst_cell *cell = s->cell;
    int n = s->n, size = s->size;
    ee_map *map = s->map;
    memset(s, 0, sizeof *s);
    s->cell = cell; s->n = n; s->size = size; s->map = map;
    s->t = now ? now : 1;
}
internal void sst_settle(ee_player *pl, unsigned idx, struct sst_st *s, uint32_t now, const struct sst_place *p, int lv, const char *how) {
    sst_free_crew(s, pl);
    s->phase = SST_SETTLED; s->since = now ? now : 1; s->spot = p->spot; s->land = p->land;
    sst_say(idx, now, "settled (%s): the place at %d,%d, level %d - %d trees, food %d, stone %d, gold %d, iron %d", how, p->spot.x, p->spot.y, lv,
            p->trees, p->food, p->stone, p->gold, p->iron);
}
internal void sst_land(unsigned idx, struct sst_st *s, uint32_t now, const struct sst_place *p, ivec2 shore, int lv, ivec2 at) {
    s->phase = SST_LAND; s->since = now ? now : 1; s->reissue = 0; s->close_t = 0;
    s->trip = SST_TRIP_T + SST_TRIP_TILE * (uint32_t)sqrtf((float)ivec2_dist2(at, shore));
    s->land = p->land; s->spot = p->spot; s->shore = shore; s->look_first = lv != 0;   // a place of level 0 alone settled as seen from the sea
    s->goal = iv2(-1, -1);
    if (lv != 0) s->lands++;
    sst_say(idx, now, "landing at %d,%d (%u s allowed) - %s the place at %d,%d, level %d (%d trees, food %d, stone %d, gold %d, iron %d, %d tiles of ground seen)",
            shore.x, shore.y, s->trip / 1000, lv != 0 ? "to explore the land of" : "to settle", p->spot.x, p->spot.y, lv, p->trees, p->food, p->stone, p->gold,
            p->iron, p->ground);
}
internal void sst_give_up(struct sst_st *s, int whole) {   // s->land, or its shore s->shore
    int k = s->nbad < SST_BAD ? s->nbad++ : 0;
    s->bad[k].land = s->land; s->bad[k].at = s->shore; s->bad[k].whole = whole;
}
internal void sst_tick(ee_player *pl, unsigned idx, uint32_t now) {
    struct sst_st *s = &g_sst[idx & 15];
    idx &= 15;
    if (now < s->t || now < s->t0) { free(s->cell); memset(s, 0, sizeof *s); }   // a new game
    // THE START: citizens aboard, no town - asked every SST_START_T, not at the looks' pace: build.c's look (every 5 s)
    // must not come first, its first Town Center by the mine nearest it knows (start_sea.eeai, 2 of 9 AIs: one laid at
    // their old home's mine, out of sight, before the sea start's first look)
    if (!s->phase) {
        if (s->t0 && now - s->t0 < SST_START_T) return;
        s->t0 = now ? now : 1;
        if (towns_laid(pl, 1) > 0) return;
        ee_unit *sh = sst_find_ship(pl);
        if (!sh || !g_xp[idx].left) return;
        s->phase = SST_SAIL; s->start = s->since = now ? now : 1; s->ship = sh; s->ship_id = unit_get_serial(sh);
        s->origin = unit_get_tile(sh); s->goal = iv2(-1, -1); s->t = 0;
        sst_say(idx, now, "no town, %d citizens aboard the transport at %d,%d: a place to settle sought", ex_cargo_citizens(sh), s->origin.x, s->origin.y);
    }
    if (s->t && now - s->t < SST_EVERY) return;
    s->t = now ? now : 1;
    if (towns_laid(pl, 1) > 0) {   // a town stands or is laid
        sst_end(pl, idx, s, now, s->phase == SST_SETTLED ? "its town laid" : "a town laid meanwhile");
        return;
    }
    if (s->phase == SST_SETTLED) {
        if (now - s->since >= 120000 && (!s->log_t || now - s->log_t >= 60000)) {
            s->log_t = now ? now : 1;
            sst_say(idx, now, "settled at %d,%d %.1f min ago, no town laid yet (wood %d)", s->spot.x, s->spot.y, (now - s->since) / 60000.0, player_get_stock(pl, 3));
        }
        if (!sst_scan(s, pl, idx) || s->spot.x < 0 || s->spot.y < 0 || s->spot.x >= s->size || s->spot.y >= s->size) return;
        if (!sst_spot_taken(s, s->spot)) return;
        struct sst_place p;   // THE PLACE TAKEN: another on that land, else aboard again
        ivec2 o;
        int lv;
        if (sst_pick(s, s->spot, SST_ANY, s->land, iv2(0, 0), 0, 0, 0, &p, &o, &lv)) {
            sst_say(idx, now, "the place at %d,%d taken by another - the one at %d,%d instead", s->spot.x, s->spot.y, p.spot.x, p.spot.y);
            s->spot = p.spot;
            return;
        }
        if (!sst_alive(s->ship, s->ship_id, pl)) return;
        sst_give_up(s, 1);
        sst_say(idx, now, "the place at %d,%d taken by another, no other on its land - aboard again", s->spot.x, s->spot.y);
        s->phase = SST_BOARD; s->since = now ? now : 1; s->reissue = 0;
        ee_unit *crew[64];   // ITS CLAIMS again: sst_settle ended them
        for (int k = 0, n = sst_crew(pl, s->land, crew, 64); k < n; k++) cl_take(crew[k], CLP_TASK, CLW_EXPLORE, SST_EVERY * 3);
        return;
    }
    if (!sst_alive(s->ship, s->ship_id, pl)) {   // the transport lost: another with citizens aboard, else those ashore settle
        ee_unit *sh = sst_find_ship(pl);
        if (sh) { s->ship = sh; s->ship_id = unit_get_serial(sh); }
        else {
            struct sst_place p;
            ivec2 o;
            int lv;
            ee_unit *crew[1];
            if (sst_crew(pl, 0, crew, 1) && sst_scan(s, pl, idx) && sst_pick(s, unit_get_tile(crew[0]), SST_ANY, sst_land_at(unit_get_x(crew[0]), unit_get_y(crew[0]), 1), iv2(0, 0), 0, 0, 0, &p, &o, &lv))
                sst_settle(pl, idx, s, now, &p, lv, "its transport lost");
            else sst_end(pl, idx, s, now, "its transport lost");
            return;
        }
    }
    ee_unit *sh = s->ship;
    if (!cl_take(sh, CLP_TASK, CLW_EXPLORE, SST_EVERY * 3)) return;   // the player's order, a storm: its turn later
    if (!sst_scan(s, pl, idx)) return;
    ivec2 at = unit_get_tile(sh);
    int ocean = (int)area_id(at, 1);
    if (!ocean) ocean = (int)ocean_near(at, 2, NULL);
    struct xp_st *e = &g_xp[idx];
    ee_tile **tiles = map_tile_table();
    if (s->phase == SST_SAIL) {
        if (ex_cargo_citizens(sh) <= 0 && unit_on_map(sh)) {   // nobody aboard any more (unloaded by another hand): those ashore settle
            struct sst_place p;
            ivec2 o;
            int lv;
            if (sst_pick(s, at, SST_ANY, 0, iv2(0, 0), 0, 0, 0, &p, &o, &lv)) sst_settle(pl, idx, s, now, &p, lv, "nobody aboard");
            else sst_end(pl, idx, s, now, "nobody aboard");
            return;
        }
        struct sst_place p;
        ivec2 shore;
        int lv, level = sst_level(s, now);
        if (ocean && sst_pick(s, at, level, 0, iv2(0, 0), 0, ocean, 1, &p, &shore, &lv)) {
            sst_land(idx, s, now, &p, shore, lv, at);
            unit_goal(sh, ld_unload(sh, shore), 0, 0x1F40);
            s->reissue = now ? now : 1;
            return;
        }
        if (!s->sail_log_t || now - s->sail_log_t >= 60000) { s->sail_log_t = now ? now : 1; sst_census(s, idx, now, at, ocean); }
        // THE SEA: the next goal - this one reached, stopped short of (a sweep's), no longer at the dark's edge
        // (explore.c's), or given up
        if (s->goal.x >= 0) {
            int edge = !s->sweep && tiles && e->map == game_map() && xp_edge(tiles, e->size, idx, s->goal.x, s->goal.y);
            if ((!s->sweep && !edge) || ivec2_dist2(at, s->goal) <= (s->sweep ? 16 : 9) || (s->sweep && !unit_get_goal(sh) && now - s->goal_t >= SST_EVERY))
                s->goal = iv2(-1, -1);
            else if (now - s->goal_t >= SST_GOAL_T) { if (!s->sweep) xp_bad(e, s->goal, now); s->goal = iv2(-1, -1); }
        }
        if (s->goal.x < 0) {
            ivec2 g;
            int sweep = sst_sweep(s, idx, at, &g);
            if (sweep || (ocean && xp_goal_on(idx, pl, at, at, 0, -1, sh, 1, (unsigned)ocean, &g))) {
                s->goal = g; s->goal_t = now ? now : 1; s->goals++; s->sweep = sweep;
                unit_goal(sh, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40);
            } else if (s->level < SST_ANY) {   // the sea explored (as far as it goes): every level open
                s->level = SST_ANY;
                sst_say(idx, now, "nothing left to explore on its sea (%d) - any land with %d trees will do", ocean, SST_TREES_MIN);
            } else if (!s->log_t || now - s->log_t >= 60000) {
                s->log_t = now ? now : 1;
                sst_say(idx, now, "the sea explored, no land with %d trees seen - the transport waits at %d,%d", SST_TREES_MIN, at.x, at.y);
            }
        } else if (!unit_get_goal(sh)) unit_goal(sh, goal_move((float)s->goal.x + 0.5f, (float)s->goal.y + 0.5f), 0, 0x1F40);
        return;
    }
    if (s->phase == SST_LAND) {
        if (ex_cargo(sh) <= 0) {   // all ashore
            struct sst_place p;
            ivec2 o;
            int lv;
            if (!s->look_first && sst_pick(s, s->spot, 0, s->land, iv2(0, 0), 0, 0, 0, &p, &o, &lv)) sst_settle(pl, idx, s, now, &p, lv, "seen from the sea");
            else {
                s->phase = SST_LOOK; s->since = now ? now : 1; s->log_t = 0; s->idle = 0;
                sst_say(idx, now, "ashore at %d,%d: the land explored", s->shore.x, s->shore.y);
            }
            return;
        }
        int cell = s->spot.y / XP_CELL * s->n + s->spot.x / XP_CELL;
        if (cell >= 0 && cell < s->n * s->n && g_sst_pl[cell].taken) {   // THE PLACE TAKEN meanwhile: on to another
            s->phase = SST_SAIL; s->since = now ? now : 1;
            sst_say(idx, now, "the place at %d,%d taken by another before it landed - on", s->spot.x, s->spot.y);
            return;
        }
        if (ivec2_dist2(at, s->shore) > SST_CLOSE * SST_CLOSE) s->close_t = 0;
        else if (!s->close_t) s->close_t = now ? now : 1;
        if ((s->close_t && now - s->close_t >= SST_UNLOAD_T) || (!s->close_t && now - s->since >= s->trip)) {
            sst_give_up(s, 0);
            sst_say(idx, now, "not unloaded at %d,%d (%.0f s by the shore, %.0f s since it set off) - that shore given up", s->shore.x, s->shore.y,
                    s->close_t ? (now - s->close_t) / 1000.0 : 0.0, (now - s->since) / 1000.0);
            s->phase = SST_SAIL; s->since = now ? now : 1;
            return;
        }
        ee_goal *cur = unit_get_goal(sh);
        if ((!cur || !goal_is_unload(cur)) && (!s->reissue || now - s->reissue >= SST_REISSUE)) {
            s->reissue = now ? now : 1;
            unit_goal(sh, ld_unload(sh, s->shore), 0, 0x1F40);
        }
        return;
    }
    if (s->phase == SST_LOOK) {
        ee_unit *crew[64];
        int n = sst_crew(pl, s->land, crew, 64);
        if (!n) {   // nobody ashore (back aboard, lost): on
            s->phase = SST_SAIL; s->since = now ? now : 1;
            return;
        }
        for (int k = 0; k < n; k++) cl_take(crew[k], CLP_TASK, CLW_EXPLORE, SST_EVERY * 3);
        // EVERY CITIZEN ASHORE EXPLORES (SST_SCOUTS at most), the edge nearest it, none within XP_SPREAD of another's
        int going = 0;
        for (int j = 0; j < SST_SCOUTS; j++) {
            if (s->sc[j].u && (!sst_alive(s->sc[j].u, s->sc[j].id, pl) || !unit_on_map(s->sc[j].u))) s->sc[j].u = NULL;
            if (!s->sc[j].u) {   // a citizen ashore that explores nothing yet
                for (int k = 0; k < n && !s->sc[j].u; k++) {
                    int has = 0;
                    for (int i = 0; i < SST_SCOUTS && !has; i++) has = s->sc[i].u == crew[k];
                    if (!has) { s->sc[j].u = crew[k]; s->sc[j].id = unit_get_serial(crew[k]); s->sc[j].g = iv2(-1, -1); }
                }
                if (!s->sc[j].u) continue;
            }
            ee_unit *u = s->sc[j].u;
            ivec2 p = unit_get_tile(u), g = s->sc[j].g;
            int edge = g.x >= 0 && tiles && e->map == game_map() && xp_edge(tiles, e->size, idx, g.x, g.y);
            if (g.x >= 0 && edge && ivec2_dist2(p, g) > 4 && now - s->sc[j].t < XP_GIVE_UP) {
                if (!unit_get_goal(u)) unit_goal(u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40);
                g_xp_other[idx][j].who = u; g_xp_other[idx][j].g = g; g_xp_other[idx][j].t = now;
                going++;
                continue;
            }
            if (g.x >= 0 && edge && now - s->sc[j].t >= XP_GIVE_UP) xp_bad(e, g, now);
            s->sc[j].g = iv2(-1, -1);
            if (xp_goal_on(idx, pl, p, p, 0, -1, u, 2, s->land, &g)) {
                s->sc[j].g = g; s->sc[j].t = now ? now : 1;
                g_xp_other[idx][j].who = u; g_xp_other[idx][j].g = g; g_xp_other[idx][j].t = now;
                unit_goal(u, goal_move((float)g.x + 0.5f, (float)g.y + 0.5f), 0, 0x1F40);
                going++;
            }
        }
        struct sst_place p;
        ivec2 o;
        int lv;
        if (sst_pick(s, s->shore, 0, s->land, iv2(0, 0), 0, 0, 0, &p, &o, &lv)) { sst_settle(pl, idx, s, now, &p, lv, "found exploring the land"); return; }
        if (!s->log_t || now - s->log_t >= 60000) {
            s->log_t = now ? now : 1;
            int lv1 = sst_pick(s, s->shore, 1, s->land, iv2(0, 0), 0, 0, 0, &p, &o, &lv);
            sst_say(idx, now, "exploring the land of %d,%d: %d of %d citizens out, %s", s->shore.x, s->shore.y, going, n, lv1 ? "a place of level 1 found" : "no place to live yet");
        }
        // EXPLORED: nobody has an edge to go to, two looks running (or SST_LOOK_MAX): the best place of the strictest level
        // open settled, level 1 at least - the whole land known, a place that lives is no reason to sail on
        if (going && now - s->since < SST_LOOK_MAX) { s->idle = 0; return; }
        if (going == 0 && !s->idle++ && now - s->since < SST_LOOK_MAX) return;
        int level = sst_level(s, now);
        if (sst_pick(s, s->shore, level > 1 ? level : 1, s->land, iv2(0, 0), 0, 0, 0, &p, &o, &lv)) { sst_settle(pl, idx, s, now, &p, lv, "the land explored"); return; }
        sst_give_up(s, 1);
        sst_free_crew(s, pl);
        int edges = 0;   // its tiles beside the dark still (none walked to: a cliff, a wall, danger)
        for (int k = 0; k < s->n * s->n; k++) if (s->cell[k].land == s->land) edges += s->cell[k].edge;
        sst_say(idx, now, "the land of %d,%d explored in %.0f s (%d tiles of it beside the dark left): no place to live (level %d open) - aboard again",
                s->shore.x, s->shore.y, (now - s->since) / 1000.0, edges, level > 1 ? level : 1);
        s->phase = SST_BOARD; s->since = now ? now : 1; s->reissue = 0;
        return;
    }
    if (s->phase == SST_BOARD) {
        ee_unit *crew[16];
        int n = sst_crew(pl, s->land, crew, 16), aboard = ex_cargo_citizens(sh);
        if (!n || now - s->since >= SST_LOAD_T) {
            if (!aboard) {   // nobody came aboard: they stay - the best place on their land
                struct sst_place p;
                ivec2 o;
                int lv;
                if (n && sst_pick(s, s->shore, SST_ANY, s->land, iv2(0, 0), 0, 0, 0, &p, &o, &lv)) sst_settle(pl, idx, s, now, &p, lv, "nobody boarded");
                else { s->phase = SST_SAIL; s->since = now ? now : 1; }
                return;
            }
            s->boards++;
            s->phase = SST_SAIL; s->since = now ? now : 1; s->goal = iv2(-1, -1);
            sst_say(idx, now, "%d aboard (%d left ashore) - on", aboard, n);
            return;
        }
        if (s->reissue && now - s->reissue < SST_REISSUE) return;
        s->reissue = now ? now : 1;
        ee_goal *g = goal_load(sh, crew, n);
        if (!g || unit_get_goal(sh) != g) return;   // as the rescue: a load goal the transport didn't keep is deleted - no parts from it
        for (int k = 0; k < n; k++) { cl_take(crew[k], CLP_TASK, CLW_EXPLORE, SST_REISSUE + SST_EVERY); unit_goal(crew[k], goal_load_part(g), 0, 0x1F40); }
    }
}
// priority.c THE FIRST TOWN: no town laid while it sails, lands, looks at a land or boards
internal int sst_hold(unsigned idx) { int ph = g_sst[idx & 15].phase; return ph >= SST_SAIL && ph <= SST_BOARD; }
// build.c: the place it settled on (1 and *p), none 0
internal int sst_spot(unsigned idx, ivec2 *p) {
    if (g_sst[idx & 15].phase != SST_SETTLED) return 0;
    *p = g_sst[idx & 15].spot;
    return 1;
}
// expand.c LANDFALL: its transport is the sea start's
internal int sst_ship(unsigned idx, ee_unit *u) { int ph = g_sst[idx & 15].phase; return ph >= SST_SAIL && ph <= SST_BOARD && g_sst[idx & 15].ship == u; }
internal void sea_start_tick(ee_player *pl, uint32_t now) {
    if (!pl || is_vanilla(pl)) return;
    sst_tick(pl, (unsigned)player_get_index(pl) & 15, now);
}
internal void sea_start_new_game(void) {
    for (int i = 0; i < 16; i++) free(g_sst[i].cell);
    memset(g_sst, 0, sizeof g_sst);
    free(g_sst_pl); g_sst_pl = NULL; g_sst_npl = 0;
}
