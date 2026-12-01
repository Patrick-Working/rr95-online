"""net_accuracy.py trace_a.csv trace_b.csv - how far each copy drew the other's bike from where it really was.

Run two rr95 copies on one PC with RR95_NET_TRACE=1 (enhanced netcode); each writes net_trace-<pid>.csv: its own
riders as it sends them (T) and the others as it draws them (D), stamped with the PC's high-resolution clock, which
both copies share. For every drawn step this lines the drawing up with the real position at the same moment.

Reported while the real bike is moving (over 40 units a step), in the game's own units:
  across  sideways distance between drawn and real
  along   distance along the road, also as milliseconds of the bike's travel (negative: drawn behind)
  height  drawn height minus real height
"""
import bisect
import csv
import statistics
import sys

SECTION = 1 << 20      # a bigger difference is a track-section change, not an error
MOVING = 40 / 16.667   # units per millisecond (40 units a step)


def load(path):
    t, d = {}, {}
    with open(path, newline='') as f:
        for row in csv.DictReader(f):
            if None in row.values():   # (the last line of a copy that was closed mid-write)
                continue
            rec = (int(row['us']) / 1000.0, int(row['across']), int(row['height']), int(row['along']))
            (t if row['kind'] == 'T' else d).setdefault(int(row['rider']), []).append(rec)
    for v in list(t.values()) + list(d.values()):
        v.sort()
    return t, d


def truth_at(recs, times, ms):
    i = bisect.bisect_right(times, ms) - 1
    if i < 0 or i + 1 >= len(recs):
        return None
    a, b = recs[i], recs[i + 1]
    span = b[0] - a[0]
    if span <= 0 or span > 100 or any(abs(b[k] - a[k]) > SECTION for k in (1, 2, 3)):
        return None
    f = (ms - a[0]) / span
    pos = [a[k] + (b[k] - a[k]) * f for k in (1, 2, 3)]
    return pos, (b[3] - a[3]) / span   # (across, height, along), along speed in units per ms


def pct(values, q):
    if not values:
        return float('nan')
    values = sorted(values)
    return values[min(len(values) - 1, int(q * len(values)))]


def report(name, drawn, truth):
    for rider, recs in sorted(drawn.items()):
        if rider not in truth:
            continue
        real = truth[rider]
        times = [r[0] for r in real]
        across, along_ms, height = [], [], []
        for ms, x, h, z in recs:
            got = truth_at(real, times, ms)
            if not got:
                continue
            (tx, th, tz), speed = got
            if speed < MOVING or abs(z - tz) > SECTION:
                continue
            across.append(abs(x - tx))
            along_ms.append((z - tz) / speed)
            height.append(h - th)
        if not across:
            print(f'{name}: rider {rider}: no moving samples')
            continue
        a_abs = [abs(v) for v in along_ms]
        print(f'{name}: rider {rider}: {len(across)} drawn steps while moving')
        print(f'  across   median {pct(across, .5):8.0f}   95% {pct(across, .95):8.0f}   worst 1% {pct(across, .99):8.0f}')
        print(f'  along    median {statistics.median(along_ms):+7.0f} ms (signed)   |median| {pct(a_abs, .5):5.0f} ms   '
              f'95% {pct(a_abs, .95):5.0f} ms   worst 1% {pct(a_abs, .99):5.0f} ms')
        print(f'  height   median {statistics.median(height):+8.0f}   95% above {pct(height, .95):8.0f}   '
              f'highest above {max(height):8.0f}')


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    ta, da = load(sys.argv[1])
    tb, db = load(sys.argv[2])
    report(sys.argv[1], da, tb)
    report(sys.argv[2], db, ta)


if __name__ == '__main__':
    main()
