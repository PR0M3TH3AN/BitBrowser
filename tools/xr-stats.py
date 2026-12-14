#!/usr/bin/env python3
"""Aggregate only numeric VrApi counters from local threadtime logs."""
import argparse
from collections import defaultdict
import json
import re
from statistics import median
import sys

LINE = re.compile(
    r'^(?:L )?(\d\d-\d\d) (\d\d:\d\d:\d\d\.\d+)\s+(\d+)\s+\d+\s+\w\s+'
    r'VrApi\s*:\s+FPS=(\d+)/(\d+),'
)
COUNTER = re.compile(r'(?:^|,)(GPU%|CPU%|Fov|App|Stale)=(\d+(?:\.\d+)?)(?=ms|,|\(|\s|$)')


def summarize(lines, only_pid=None):
    # Debug collector snapshots overlap. Retain the last sample per
    # process and timestamp, never the surrounding console/navigation log.
    unique = {}
    for line in lines:
        match = LINE.match(line)
        if not match:
            continue
        date, time, pid, fps, hz = match.groups()
        if (only_pid is not None and int(pid) != only_pid) or int(hz) == 0:
            continue
        values = {k: float(v) for k, v in COUNTER.findall(line[match.end():])}
        values['fps'] = int(fps)
        unique[date, time, pid] = (int(hz), values)
    groups = defaultdict(list)
    for hz, values in unique.values():
        groups[hz].append(values)
    result = {}
    for hz, rows in sorted(groups.items()):
        out = {'samples': len(rows),
               'below_target': sum(row['fps'] < hz for row in rows),
               'at_or_below_half': sum(row['fps'] <= hz / 2 for row in rows)}
        for field in ('fps', 'Stale', 'App', 'GPU%', 'CPU%', 'Fov'):
            data = [row[field] for row in rows if field in row]
            if data:
                out[field] = {'n': len(data), 'median': median(data),
                              'min': min(data), 'max': max(data)}
        result[hz] = out
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', nargs='?', type=argparse.FileType('r', errors='replace'),
                        default=sys.stdin)
    parser.add_argument('--pid', type=int)
    args = parser.parse_args()
    stats = summarize(args.log, args.pid)
    if not stats:
        sys.exit('No matching VrApi threadtime samples')
    print(json.dumps(stats, indent=2))
