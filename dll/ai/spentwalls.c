// SPENT WALLS (the player 2026-12-02, of a 235-minute save - stubs and lone pieces of wall all over two AIs' land, a
// knot where two plans' lines met, a stretch under an enemy's towers shot to pieces and laid again: "the keep inner wall
// is meant for finished usefull devenses, scaterd attempts of a wall arent only ugly but also take space that could be
// used better elsewise"). Once every SW_EVERY (defence_tick) an AI's own wall pieces, finished or not, that lie on no
// plan of its - a town or coast ring's line (ringfit.c, defence.c ENCLOSE), the border being walled (territories.c
// BORDER WALLS), a site fort's square, a town's fort square or its front wall (towns.c) - are taken in stretches (their
// pieces touching, diagonals too, as the wall closes); a stretch that closes nothing is taken down once it has closed
// nothing for SW_WAIT. Closes: the ground its builders walk (reachmap.c rm_tile_ok - buildings, cliffs, water, other
// walls and gates shut it) round the stretch, within SW_PAD tiles of it, falls apart into two parts of SW_POCKET tiles
// or more (or reaching the box's edge: more beyond it) - a gap a border wall left on purpose (THE GAP) shut for this.
// So a closed ring outgrown stays as an inner wall (the player's choice of 2026-11-13), and a wall from a cliff to the
// sea; a U, a stub, a lone piece, a branch off a line or old pieces beside it go. A finished piece is shown dying, as
// clearing.c takes buildings down; one not finished is taken up (refunded).
// UNDER ENEMY TOWERS (the same look, every defence tick): a piece not finished within the reach of an enemy tower it
// knows (attack.c route_covered: the tower's range + 2) is taken up. The rings order no new piece there (encl_lay), but
// a run ordered before the tower stood or was seen kept its builders walking into the fire, and the pieces it finished
// were shot down; the line waits until the tower is gone.
// Not in a scenario (econ.c g_scen_game): the walls its maker placed are on no plan of the AI's.
// "# spent walls:" lines: each stretch taken down, the pieces taken up under towers.
#define SW_EVERY 60000
#define SW_WAIT 180000
#define SW_PAD 10
#define SW_POCKET 9
#define SW_PIECES 4096   // an AI's pieces looked at, at most
#define SW_STRETCH 256   // a longer stretch is kept (a whole old line: not one look's guess)
#define SW_BOX 192
#define SW_MARK 1024     // pieces of stretches that close nothing, remembered from look to look
struct sw_piece { int16_t x, y; uint32_t serial; ee_unit *u; uint8_t keep, done, finished; };
internal struct {
    struct sw_piece p[SW_PIECES]; int n;
    int st[SW_PIECES], nst;          // the stretch being looked at: its pieces
    uint8_t walk[SW_BOX * SW_BOX];   // the box round it: 1 walkable, 0 shut; its regions' marks while flooded
    uint16_t reg[SW_BOX * SW_BOX];
    int16_t q[SW_BOX * SW_BOX][2];
} g_sww;   // one look's work, the sim thread's
internal struct {
    struct { uint32_t serial, first; } mark[SW_MARK]; int nmark;
    uint32_t t;
    unsigned stretches, pieces, under_towers;   // so far: stretches taken down, their pieces, pieces taken up under towers
} g_sw[16];
internal int sw_on_run(int ax, int ay, int bx, int by, int x, int y) {   // x, y on the straight run a-b (8 directions)
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    for (int j = 0; j <= len; j++) if (ax + ux * j == x && ay + uy * j == y) return 1;
    return 0;
}
internal int sw_on_square(int fx, int fy, int x, int y) {   // on a fort's square (defence.c SITE FORTS: its corners SF_R out)
    int dx = abs(x - fx), dy = abs(y - fy);
    return (dx > dy ? dx : dy) == SF_R;
}
// KEPT OVER A LOAD (persist.c block g_sw_keep): the plans the game's save doesn't hold and the mod forgets on a load -
// the site forts' and the towns' fort squares (their walls a U: they close nothing), the towns' front walls, the gaps a
// border wall left - remembered as they were seen, a fort or front wall until no piece of its stands any more
#define SW_FORTS 48
#define SW_RUNS 32
#define SW_HOLES 64
internal struct sw_keep {
    struct { int16_t x, y; } fort[SW_FORTS], hole[SW_HOLES];
    struct { int16_t ax, ay, bx, by; } run[SW_RUNS];
    int nfort, nrun, nhole;
} g_sw_keep[16];
internal void sw_keep_fort(struct sw_keep *k, int x, int y) {
    for (int i = 0; i < k->nfort; i++) if (k->fort[i].x == x && k->fort[i].y == y) return;
    if (k->nfort < SW_FORTS) { k->fort[k->nfort].x = (int16_t)x; k->fort[k->nfort++].y = (int16_t)y; }
}
internal void sw_keep_run(struct sw_keep *k, const int16_t *w) {
    for (int i = 0; i < k->nrun; i++) if (k->run[i].ax == w[0] && k->run[i].ay == w[1] && k->run[i].bx == w[2] && k->run[i].by == w[3]) return;
    if (k->nrun < SW_RUNS) { k->run[k->nrun].ax = w[0]; k->run[k->nrun].ay = w[1]; k->run[k->nrun].bx = w[2]; k->run[k->nrun++].by = w[3]; }
}
internal int sw_square_stands(int fx, int fy);
internal int sw_run_stands(int ax, int ay, int bx, int by);
// this look's plans into g_sw_keep, and those whose walls are all gone out (g_sww.p sorted)
internal void sw_remember(unsigned idx) {
    struct sw_keep *k = &g_sw_keep[idx];
    int j = 0;
    for (int i = 0; i < k->nfort; i++) if (sw_square_stands(k->fort[i].x, k->fort[i].y)) k->fort[j++] = k->fort[i];
    k->nfort = j; j = 0;
    for (int i = 0; i < k->nrun; i++) if (sw_run_stands(k->run[i].ax, k->run[i].ay, k->run[i].bx, k->run[i].by)) k->run[j++] = k->run[i];
    k->nrun = j;
    for (int i = 0; i < g_sf_n[idx]; i++) sw_keep_fort(k, g_sf[idx][i].x, g_sf[idx][i].y);
    for (int i = 0; i < g_tn[idx].n; i++) {
        const struct tn_town *t = &g_tn[idx].town[i];
        if (!t->state) continue;
        if (t->fort_set) sw_keep_fort(k, t->fort.x, t->fort.y);
        if (t->wall[0] || t->wall[1]) sw_keep_run(k, t->wall);
    }
    for (int i = 0; i < g_bwl[idx].nhole; i++) {
        int x = g_bwl[idx].hole[i].x, y = g_bwl[idx].hole[i].y, have = 0;
        for (int h = 0; h < k->nhole && !have; h++) have = k->hole[h].x == x && k->hole[h].y == y;
        if (!have && k->nhole < SW_HOLES) { k->hole[k->nhole].x = (int16_t)x; k->hole[k->nhole++].y = (int16_t)y; }
    }
}
internal int sw_planned(ee_player *pl, unsigned idx, int x, int y) {   // a tile of one of its plans' walls
    if (fit_on_line(idx, x, y)) return 1;
    for (int r = 0; r < RING_N; r++) if (g_encs[idx][r].pl == pl && encl_ring_has(&g_encs[idx][r], x, y)) return 1;
    if (g_bwl[idx].on && g_bwl_ring[idx].pl == pl && encl_ring_has(&g_bwl_ring[idx], x, y)) return 1;
    const struct sw_keep *k = &g_sw_keep[idx];
    for (int i = 0; i < k->nfort; i++) if (sw_on_square(k->fort[i].x, k->fort[i].y, x, y)) return 1;
    for (int i = 0; i < k->nrun; i++) if (sw_on_run(k->run[i].ax, k->run[i].ay, k->run[i].bx, k->run[i].by, x, y)) return 1;
    return 0;
}
internal int sw_hole(unsigned idx, int x, int y) {   // a gap a border wall left on purpose (territories.c THE GAP)
    for (int k = 0; k < g_sw_keep[idx].nhole; k++) if (g_sw_keep[idx].hole[k].x == x && g_sw_keep[idx].hole[k].y == y) return 1;
    return 0;
}
internal int sw_cmp(const void *a, const void *b) {
    const struct sw_piece *p = a, *q = b;
    return p->y != q->y ? p->y - q->y : p->x - q->x;
}
internal int sw_find(int x, int y) {   // the piece on x, y (g_sww.p sorted), -1 none
    int lo = 0, hi = g_sww.n - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        const struct sw_piece *p = &g_sww.p[m];
        if (p->y == y && p->x == x) return m;
        if (p->y < y || (p->y == y && p->x < x)) lo = m + 1; else hi = m - 1;
    }
    return -1;
}
internal int sw_square_stands(int fx, int fy) {   // a piece of its own on the fort's square
    for (int d = -SF_R; d <= SF_R; d++)
        if (sw_find(fx + d, fy - SF_R) >= 0 || sw_find(fx + d, fy + SF_R) >= 0 || sw_find(fx - SF_R, fy + d) >= 0 || sw_find(fx + SF_R, fy + d) >= 0) return 1;
    return 0;
}
internal int sw_run_stands(int ax, int ay, int bx, int by) {   // a piece of its own on the run
    int dx = bx - ax, dy = by - ay, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), ux = dx > 0 ? 1 : dx < 0 ? -1 : 0, uy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    for (int j = 0; j <= len; j++) if (sw_find(ax + ux * j, ay + uy * j) >= 0) return 1;
    return 0;
}
// the stretch g_sww.st closes something (above): 1 yes - also when it can't be judged (too big, off the map)
internal int sw_closes(ee_map *map, int n, unsigned idx) {
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
    for (int k = 0; k < g_sww.nst; k++) {
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        if (p->x < x0) x0 = p->x;
        if (p->x > x1) x1 = p->x;
        if (p->y < y0) y0 = p->y;
        if (p->y > y1) y1 = p->y;
    }
    x0 -= SW_PAD; y0 -= SW_PAD; x1 += SW_PAD; y1 += SW_PAD;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= n) x1 = n - 1;
    if (y1 >= n) y1 = n - 1;
    int w = x1 - x0 + 1, h = y1 - y0 + 1;
    if (w > SW_BOX || h > SW_BOX || w < 1 || h < 1) return 1;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            g_sww.walk[y * SW_BOX + x] = (uint8_t)(rm_tile_ok(map, n, x0 + x, y0 + y) == 1 && !sw_hole(idx, x0 + x, y0 + y));
            g_sww.reg[y * SW_BOX + x] = 0;
        }
    for (int k = 0; k < g_sww.nst; k++) { const struct sw_piece *p = &g_sww.p[g_sww.st[k]]; g_sww.walk[(p->y - y0) * SW_BOX + p->x - x0] = 0; }   // a piece not finished yet: shut too
    static const int8_t nx4[4] = { 1, -1, 0, 0 }, ny4[4] = { 0, 0, 1, -1 };
    int regions = 0, big = 0;
    for (int k = 0; k < g_sww.nst && big < 2; k++) {   // the ground beside each piece: a region each, flooded once
        const struct sw_piece *p = &g_sww.p[g_sww.st[k]];
        for (int d = 0; d < 4 && big < 2; d++) {
            int sx = p->x + nx4[d] - x0, sy = p->y + ny4[d] - y0;
            if (sx < 0 || sy < 0 || sx >= w || sy >= h || !g_sww.walk[sy * SW_BOX + sx] || g_sww.reg[sy * SW_BOX + sx]) continue;
            int head = 0, tail = 0, size = 0, edge = 0;
            regions++;
            g_sww.reg[sy * SW_BOX + sx] = (uint16_t)regions;
            g_sww.q[tail][0] = (int16_t)sx; g_sww.q[tail++][1] = (int16_t)sy;
            while (head < tail) {
                int cx = g_sww.q[head][0], cy = g_sww.q[head][1];
                head++; size++;
                if (cx == 0 || cy == 0 || cx == w - 1 || cy == h - 1) edge = 1;
                for (int e = 0; e < 4; e++) {
                    int ax = cx + nx4[e], ay = cy + ny4[e];
                    if (ax < 0 || ay < 0 || ax >= w || ay >= h || !g_sww.walk[ay * SW_BOX + ax] || g_sww.reg[ay * SW_BOX + ax]) continue;
                    g_sww.reg[ay * SW_BOX + ax] = (uint16_t)regions;
                    g_sww.q[tail][0] = (int16_t)ax; g_sww.q[tail++][1] = (int16_t)ay;
                }
            }
            if (size >= SW_POCKET || edge) big++;
        }
    }
    return big >= 2;
}
internal uint32_t sw_first(unsigned idx, uint32_t serial, uint32_t now) {   // since when the piece has closed nothing (now: new)
    for (int k = 0; k < g_sw[idx].nmark; k++) if (g_sw[idx].mark[k].serial == serial) return g_sw[idx].mark[k].first;
    return now;
}
internal void spent_walls_tick(ee_player *pl, unsigned idx, uint32_t now) {
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0;
    if (!n || idx >= 16) return;
    int all = !g_scen_game && (!g_sw[idx].t || now < g_sw[idx].t || now - g_sw[idx].t >= SW_EVERY);   // the stretches' look (not in a scenario: its maker's walls are on no plan); the towers' every tick
    g_sww.n = 0;
    int count = 0, under = 0;
    static ee_unit *fire[256];   // UNDER ENEMY TOWERS: taken up once the list is walked
    for (ee_unit *u = player_get_units(pl); u && count < 65536 && g_sww.n < SW_PIECES; u = unit_get_next(u), count++) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || unit_get_hp(u) <= 0 || !is_wall(unit_type_get_id(td)) || ut_role(unit_type_get_id(td), UTR_GATE)) continue;   // a gate stays
        ee_unit *bs = unit_get_physics(u);
        int x = unit_get_x(u), y = unit_get_y(u), fin = bs && unit_get_finished(bs);
        if (!fin && route_covered(pl, -10000, 0, x, y)) {   // UNDER ENEMY TOWERS
            if (under < 256) fire[under++] = u;
            continue;
        }
        if (!all) continue;
        struct sw_piece *p = &g_sww.p[g_sww.n++];
        p->x = (int16_t)x; p->y = (int16_t)y; p->u = u; p->serial = (uint32_t)unit_get_serial(u);
        p->done = 0; p->finished = (uint8_t)fin;
    }
    for (int k = 0; k < under; k++) unit_destroy(fire[k], 0, 0, 0);
    if (under) {
        g_sw[idx].under_towers += (unsigned)under;
        if (g_log) fprintf(g_log, "# spent walls: P%u took up %d pieces not finished in an enemy tower's reach (%u so far)\n", idx, under, g_sw[idx].under_towers);
    }
    if (!all) return;
    g_sw[idx].t = now ? now : 1;
    qsort(g_sww.p, (size_t)g_sww.n, sizeof g_sww.p[0], sw_cmp);
    sw_remember(idx);
    for (int i = 0; i < g_sww.n; i++) g_sww.p[i].keep = (uint8_t)sw_planned(pl, idx, g_sww.p[i].x, g_sww.p[i].y);
    static struct { uint32_t serial, first; } marks[SW_MARK];
    int nmarks = 0;
    for (int i = 0; i < g_sww.n; i++) {
        if (g_sww.p[i].keep || g_sww.p[i].done) continue;
        g_sww.nst = 0;   // the stretch: the pieces off every plan touching this one
        g_sww.st[g_sww.nst++] = i;
        g_sww.p[i].done = 1;
        for (int h = 0; h < g_sww.nst; h++) {
            const struct sw_piece *c = &g_sww.p[g_sww.st[h]];
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int j = (dx || dy) ? sw_find(c->x + dx, c->y + dy) : -1;
                    if (j < 0 || g_sww.p[j].keep || g_sww.p[j].done) continue;
                    g_sww.p[j].done = 1;
                    g_sww.st[g_sww.nst++] = j;
                }
        }
        if (g_sww.nst > SW_STRETCH || sw_closes(map, n, idx)) continue;
        uint32_t since = 0;   // the stretch closes nothing since its newest piece's mark
        for (int k = 0; k < g_sww.nst; k++) {
            uint32_t f = sw_first(idx, g_sww.p[g_sww.st[k]].serial, now);
            if (!k || f > since) since = f;
            if (nmarks < SW_MARK) { marks[nmarks].serial = g_sww.p[g_sww.st[k]].serial; marks[nmarks++].first = f; }
        }
        if (now - since < SW_WAIT) continue;
        int fin = 0;
        for (int k = 0; k < g_sww.nst; k++) { const struct sw_piece *p = &g_sww.p[g_sww.st[k]]; fin += p->finished; unit_destroy(p->u, p->finished, 0, 0); }
        g_sw[idx].stretches++; g_sw[idx].pieces += (unsigned)g_sww.nst;
        if (g_log) {
            const struct sw_piece *a = &g_sww.p[g_sww.st[0]];
            fprintf(g_log, "# spent walls: P%u took down a stretch of %d pieces (%d finished) at %d,%d: on no plan, closing nothing for %u s (%u stretches, %u pieces so far)\n",
                    idx, g_sww.nst, fin, a->x, a->y, (now - since) / 1000, g_sw[idx].stretches, g_sw[idx].pieces);
        }
    }
    memcpy(g_sw[idx].mark, marks, sizeof marks[0] * (size_t)nmarks);
    g_sw[idx].nmark = nmarks;
}
internal void spent_walls_new_game(void) { memset(g_sw, 0, sizeof g_sw); memset(g_sw_keep, 0, sizeof g_sw_keep); }   // a save's g_sw_keep read after it
