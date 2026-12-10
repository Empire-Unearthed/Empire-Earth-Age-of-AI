// PACKED PLACES: the rules a building packed against others keeps, over a view of the ground - the AI's (ai/packing.c:
// the live map, the reach map's walkable tiles, the player's buildings on them) and the town start's (engine/mapgen.c:
// the generator's grid while the map is made, the town's buildings laid so far) - one set of rules for both (the player
// 2026-12-07: "maybe reuse the ai packing code for building placment?"). What each rule is for: ai/packing.c's header.
// A spot may not cut a way (pack_ring_ok: the walkable tiles round the footprint one unbroken arc, no lane a tile wide,
// room for the builders and the new units to come out), no row of buildings longer than PK_BLOCK (pack_row_ok), the
// buildings beside it keep their way out and its own free tiles lead out (pack_neighbours_ok, pack_leads_out).
#define PK_MAX_SIZE 8     // the biggest footprint looked at
#define PK_TOUCH 8        // a touching tile is worth this many tiles of distance from the base
#define PK_BLOCK 14       // a row of buildings, at most
#define PK_CLEAR_DROP 6   // tiles a packed building leaves to a drop site (a Town Center, a granary)
#define PK_CLEAR_MINE 4   // to a mine or forage
#define PK_CLEAR_TREE 2   // to a tree
#define PK_CLEAR_GATE 2
#define PK_REACH 24       // a building's free tiles lead out: a walk from them gets so many tiles away
#define PK_NEAR 16        // the player's buildings beside a spot looked at, at most (more: a crowd, no spot)
struct pack_view {
    int size;   // the map's tiles a side
    // may a citizen stand on tile x, y (0: no, or off the map)
    int (*walk)(const struct pack_view *v, int x, int y);
    // one of the player's buildings to pack against stands on tile x, y
    int (*kin)(const struct pack_view *v, int x, int y);
    // the k-th of the player's buildings on tile x, y that no citizen walks through (NULL: no more) and the tiles that
    // hold it, *lo to *hi
    const void *(*own)(const struct pack_view *v, int x, int y, int k, ivec2 *lo, ivec2 *hi);
    // the land tile x, y is of (0: none)
    unsigned (*land)(const struct pack_view *v, int x, int y);
    const void *ctx;   // the view's own
};
// a building of type t one packs against: the production buildings (no Dock, no Airport), Houses, Hospitals, Temples,
// Universities
internal int pack_kin(int t) {
    return UT_IN(t, UT_B_BARRACKS, UT_B_ARCHERY_RANGE, UT_B_STABLE, UT_B_SIEGE_FACTORY, UT_B_TANK_FACTORY, UT_B_CYBER_FACTORY,
                 UT_B_HOUSE, UT_B_HOSPITAL, UT_B_TEMPLE, UT_B_UNIVERSITY);
}
// the ring round the footprint (x, y, s): its walkable tiles one unbroken arc; widths: and no lane a tile wide beside
// the footprint, s + 2 walkable tiles at least (the builders' and the new units' way out), *touch (if given) the ring's
// tiles held by the player's buildings to pack against
internal int pack_ring_ok(const struct pack_view *v, int x, int y, int s, int widths, int *touch) {
    static const int8_t dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };   // outward, side by side
    uint8_t f[4 * (PK_MAX_SIZE + 1)];
    int n = 0, walkable = 0;
    if (touch) *touch = 0;
    if (s < 1 || s > PK_MAX_SIZE) return 0;
    for (int side = 0; side < 4; side++) {
        // each side's first tile is its corner: side 0 from (x-1, y-1) along +x, 1 from (x+s, y-1) along +y ...
        int rx = side == 0 || side == 3 ? x - 1 : x + s, ry = side < 2 ? y - 1 : y + s;
        int sx = -dy[side], sy = dx[side];
        for (int i = 0; i <= s; i++) {
            int tx = rx + sx * i, ty = ry + sy * i, ok = v->walk(v, tx, ty) != 0;
            f[n++] = (uint8_t)ok;
            walkable += ok;
            if (!widths) continue;
            if (!ok && touch && v->kin(v, tx, ty)) ++*touch;
            if (ok && i && !v->walk(v, tx + dx[side], ty + dy[side])) return 0;   // beside the footprint, not its corner: a lane
        }
    }
    if (!walkable) return 0;
    if (walkable < n) {
        int arcs = 0;
        for (int i = 0; i < n; i++) arcs += f[i] && !f[(i + 1) % n];
        if (arcs != 1) return 0;
    }
    return !widths || walkable >= s + 2;
}
// the row and the column through the footprint's middle: PK_BLOCK tiles of buildings at most
internal int pack_row_ok(const struct pack_view *v, int x, int y, int s) {
    int mx = x + s / 2, my = y + s / 2, a = 0, b = 0;
    while (a <= PK_BLOCK && !v->walk(v, x - 1 - a, my)) a++;
    while (b <= PK_BLOCK && !v->walk(v, x + s + b, my)) b++;
    if (a + b + s > PK_BLOCK) return 0;
    a = b = 0;
    while (a <= PK_BLOCK && !v->walk(v, mx, y - 1 - a)) a++;
    while (b <= PK_BLOCK && !v->walk(v, mx, y + s + b)) b++;
    return a + b + s <= PK_BLOCK;
}
// walkable with a building planned at (bx, by, bs)
internal int pack_free(const struct pack_view *v, int x, int y, int bx, int by, int bs) {
    return !(x >= bx && y >= by && x < bx + bs && y < by + bs) && v->walk(v, x, y);
}
// the free tiles round the footprint x0..x1, y0..y1 lead out: a walk from them (four ways, the planned building at (bx,
// by, bs) shut) gets PK_REACH tiles away
internal int pack_leads_out(const struct pack_view *v, int x0, int y0, int x1, int y1, int bx, int by, int bs) {
    enum { W = PK_MAX_SIZE + 2 * PK_REACH };
    static uint8_t mark[W * W];
    static int16_t queue[W * W][2];
    int size = v->size, ox = x0 - PK_REACH, oy = y0 - PK_REACH, wx = x1 - x0 + 1 + 2 * PK_REACH, wy = y1 - y0 + 1 + 2 * PK_REACH, head = 0, tail = 0;
    if (wx > W || wy > W) return 1;   // bigger than any this places: not looked at
    memset(mark, 0, sizeof mark);
    for (int ty = y0 - 1; ty <= y1 + 1; ty++)
        for (int tx = x0 - 1; tx <= x1 + 1; tx++) {
            if ((tx >= x0 && ty >= y0 && tx <= x1 && ty <= y1) || !pack_free(v, tx, ty, bx, by, bs)) continue;
            mark[(ty - oy) * W + tx - ox] = 1;
            queue[tail][0] = (int16_t)tx; queue[tail][1] = (int16_t)ty; tail++;
        }
    static const int8_t sx[4] = { 1, -1, 0, 0 }, sy[4] = { 0, 0, 1, -1 };
    while (head < tail) {
        int cx = queue[head][0], cy = queue[head][1];
        head++;
        for (int d = 0; d < 4; d++) {
            int nx = cx + sx[d], ny = cy + sy[d];
            if (nx < ox || ny < oy || nx >= ox + wx || ny >= oy + wy) return 1;   // out of the window: out
            uint8_t *m = &mark[(ny - oy) * W + nx - ox];
            if (*m || !pack_free(v, nx, ny, bx, by, bs)) continue;
            *m = 1;
            queue[tail][0] = (int16_t)nx; queue[tail][1] = (int16_t)ny; tail++;
        }
    }
    // A SMALL LAND WHOLE (Art of Conquest's Small Planets 2026-11-23: a planet some 25 tiles across has no tile 24 from
    // a spot on it - every spot of P3's was a pocket, 1101 looks without a spot in 30 minutes, 2763 wood and 3000 iron
    // banked and nothing laid but its granary; an islet the same): the walk ended inside the window, so its tiles are
    // closed in - a pocket only if they are a small part of their land's free tiles there; half of them or more are
    // the land itself (a yard of old buildings on it is a few tiles of many)
    unsigned land = tail ? v->land(v, queue[0][0], queue[0][1]) : 0;
    if (!land) return 0;
    int all = 0;
    for (int ty = oy; ty < oy + wy; ty++)
        for (int tx = ox; tx < ox + wx; tx++)
            all += tx >= 0 && ty >= 0 && tx < size && ty < size && pack_free(v, tx, ty, bx, by, bs) && v->land(v, tx, ty) == land;
    return 2 * tail >= all;
}
// The arc keeps every way through the footprint, but not a neighbour's way out: a building whose free tiles lie where
// the new one stands is shut in (the player's screenshot 2026-11-13: factories four deep, the inner ones walled in by
// those placed after them). Each of the player's buildings on the ring keeps the free tiles round it it had, up to its
// side plus two (its builders' and its new units' way out), and the new building's own free tiles reach PK_REACH tiles
// out (a pocket among old buildings is no way out either).
internal int pack_neighbours_ok(const struct pack_view *v, int x, int y, int s) {
    const void *seen[PK_NEAR];
    int n = 0, size = v->size;
    for (int ty = y - 1; ty <= y + s; ty++)
        for (int tx = x - 1; tx <= x + s; tx++) {
            if ((tx >= x && ty >= y && tx < x + s && ty < y + s) || tx < 0 || ty < 0 || tx >= size || ty >= size) continue;
            ivec2 lo, hi;
            const void *o;
            for (int k = 0; (o = v->own(v, tx, ty, k, &lo, &hi)) != NULL; k++) {
                int j = 0;
                while (j < n && seen[j] != o) j++;
                if (j < n) continue;
                if (n == PK_NEAR) return 0;   // a crowd of them: no spot to pack into
                seen[n++] = o;
                int x0 = lo.x, y0 = lo.y, x1 = hi.x, y1 = hi.y;
                int before = 0, after = 0;
                for (int ry = y0 - 1; ry <= y1 + 1; ry++)
                    for (int rx = x0 - 1; rx <= x1 + 1; rx++) {
                        if (rx >= x0 && rx <= x1 && ry >= y0 && ry <= y1) continue;
                        if (!v->walk(v, rx, ry)) continue;
                        before++;
                        after += !(rx >= x && ry >= y && rx < x + s && ry < y + s);
                    }
                int want = (x1 - x0 + y1 - y0 + 2) / 2 + 2;
                if (after < (before < want ? before : want)) return 0;
                if (after < before && !pack_leads_out(v, x0, y0, x1, y1, x, y, s)) return 0;
            }
        }
    return pack_leads_out(v, x, y, x + s - 1, y + s - 1, x, y, s);   // a pocket among old buildings is no way out either
}
