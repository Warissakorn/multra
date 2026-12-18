# D838: returns within 10 s in NGSIM arterial trajectories (docs/evidence/lc2013-speed-gain.md §7).
# Not in check: development evidence. Input: CSVs from data.transportation.gov dataset 8ect-6jqj, columns
# vehicle_id,global_time,lane_id,section_id,int_id,direction,movement,local_y,v_vel, one per location.
#   python3 -I tools/ngsim_returns.py peachtree.csv lankershim.csv
import csv, collections, sys
THROUGH = {'1','2','3','4'}
def tracks(path):
    rows = collections.defaultdict(list)
    for r in csv.DictReader(open(path)):
        rows[r['vehicle_id']].append((int(r['global_time']), r['lane_id'], r['int_id'], r['section_id'], r['movement']))
    for vid, rs in rows.items():
        rs.sort()
        cur = [rs[0]]
        for a, b in zip(rs, rs[1:]):
            if b[0] - a[0] > 1000:
                yield cur; cur = []
            cur.append(b)
        yield cur
def segments(tr):
    segs = []  # [lane, t0, t1, midblock, movement]
    for t, lane, i, s, m in tr:
        mid = i == '0' and s != '0' and lane in THROUGH
        key = lane if mid else None
        if segs and segs[-1][0] == key:
            segs[-1][2] = t
        else:
            segs.append([key, t, t, mid, m])
    return segs
def analyse(path, hold):
    changes = returns = 0
    thru_changes = thru_returns = 0
    for tr in tracks(path):
        segs = segments(tr)
        # flicker filter: drop mid-block segments shorter than hold (merge into previous)
        clean = []
        for g in segs:
            if g[0] is not None and (g[2] - g[1]) / 1000 < hold and clean and clean[-1][0] is not None:
                continue
            if clean and clean[-1][0] == g[0]:
                clean[-1][2] = g[2]; continue
            clean.append(list(g))
        last = None  # (time, from)
        for a, b in zip(clean, clean[1:]):
            if a[0] is None or b[0] is None:
                last = None; continue
            t = b[1] / 1000
            changes += 1
            through = b[4] == '1'
            thru_changes += through
            if last and t - last[0] < 10 - 1e-9 and b[0] == last[1]:
                returns += 1; thru_returns += through
            last = (t, a[0])
    return changes, returns, thru_changes, thru_returns
for loc in sys.argv[1:]:
    for hold in (0, 1, 2, 3):
        c, r, tc, tr = analyse(loc, hold)
        print(f"{loc} hold {hold}s: changes {c} returns {r} = {100*r/max(c,1):.2f} % | through movement: {tc}, {tr} = {100*tr/max(tc,1):.2f} %")
