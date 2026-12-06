# How a fleet at rest gets going on an order, from a run's `# fmwatch` lines (tests/probes/fleet_start.eeai): an order
# is a jump in the watch's goal pointer of most ships; per ship and order the time until it first sails at half its
# fastest speed of that order ("going"), how far it moved before that, and how much of that sideways to its bow
# ("slid": the displacement across the heading, summed per line). The mean and the worst over the ships.
# usage: python scripts/results/fleet_start.py <log.csv.gz> ...
import math, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logs


def one(path):
    track = {}
    for line in logs.open_log(path):
        if line.startswith('# fmwatch '):
            p = line.split()
            gi = p.index('goal')
            track.setdefault(p[3], []).append((int(p[2]), float(p[4]), float(p[5]), float(p[6]), float(p[7]), p[gi + 1]))
    # the orders: the times a ship's goal changes, grouped (within 1 s) over the fleet
    starts = []
    for pts in track.values():
        for a, b in zip(pts, pts[1:]):
            if a[5] != b[5]:
                starts.append(b[0])
    starts.sort()
    orders = []
    for t in starts:
        if not orders or t - orders[-1] > 5000:
            orders.append(t)
    first = min(p[0][0] for p in track.values())
    orders = [first] + [o for o in orders if o - first > 5000]
    print(path)
    for k, t0 in enumerate(orders):
        t1 = orders[k + 1] if k + 1 < len(orders) else 1 << 40
        going, moved, slid, crawl = [], [], [], []
        for pts in track.values():
            seg = [q for q in pts if t0 <= q[0] < t1]
            if len(seg) < 3:
                continue
            top = max(q[4] for q in seg)
            if top <= 0.05:
                continue
            s = 0.0
            g = None
            for a, b in zip(seg, seg[1:]):
                if b[4] >= 0.5 * top:
                    g = b
                    break
                dx, dy, h = b[1] - a[1], b[2] - a[2], math.radians(a[3])
                s += abs(dx * math.cos(h) - dy * math.sin(h))   # across the bow (fmwatch's heading: atan2(f.x, f.y))
            if g is None:
                continue
            going.append((g[0] - seg[0][0]) / 1000.0)
            moved.append(math.hypot(g[1] - seg[0][1], g[2] - seg[0][2]))
            slid.append(s)
        if going:
            n = len(going)
            print('  order %d at %.1f s: %d ships  going after %.1f s (worst %.1f)  moved %.2f tiles before  slid %.2f (worst %.2f)'
                  % (k, (t0 - first) / 1000.0 + 72, n, sum(going) / n, max(going), sum(moved) / n, sum(slid) / n, max(slid)))


for p in logs.log_paths(sys.argv[1:]):
    one(p)
