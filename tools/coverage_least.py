#!/usr/bin/env python3
"""The files with the most lines the tests did not reach, from gcovr's text report (--txt): coverage_least.py <summary.txt> [N]."""
import re
import sys


def main():
    path = sys.argv[1]
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 25
    rows = []
    for line in open(path, encoding="utf-8", errors="replace"):
        m = re.match(r"^(\S+)\s+(\d+)\s+(\d+)\s+(\d+)%", line)
        if not m or m.group(1) == "TOTAL":
            continue
        total, hit = int(m.group(2)), int(m.group(3))
        rows.append((total - hit, total, int(m.group(4)), m.group(1)))
    rows.sort(reverse=True)
    print("%8s %8s %6s  %s" % ("missed", "lines", "cover", "file"))
    for missed, total, pct, name in rows[:n]:
        print("%8d %8d %5d%%  %s" % (missed, total, pct, name))
    return 0


if __name__ == "__main__":
    sys.exit(main())
