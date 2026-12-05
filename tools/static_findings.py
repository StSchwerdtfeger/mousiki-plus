#!/usr/bin/env python3
"""Compare static-analysis reports of a pull request with those of its base commit: only findings the change adds count.

    static_findings.py --base base_cppcheck.txt base_tidy.txt --head head_cppcheck.txt head_tidy.txt [--github]

Exit code 1 when the head has findings the base does not have. A finding is matched without its line number (lines move when
code above them changes): file + checker + message. Two equal findings in one file are counted, so a second copy of an old
problem is new too.

The reports are what the static-analysis workflow writes:
  cppcheck  --template='{file}:{line}: [{severity}] {id}: {message}'
  clang-tidy  file:line:col: warning: message [check]
"""
import argparse
import collections
import re
import sys

CPPCHECK = re.compile(r"^(?P<file>[^:\s][^:]*):(?P<line>\d+): \[(?P<sev>\w+)\] (?P<id>[\w-]+): (?P<msg>.*)$")
TIDY = re.compile(r"^(?P<file>[^:\s][^:]*):(?P<line>\d+):(?P<col>\d+): (?:warning|error): (?P<msg>.*?) \[(?P<id>[\w.,-]+)\]$")


def norm_path(p):
    p = p.replace("\\", "/")
    for root in ("src/", "src_radio/", "src_audio_book/", "tools/"):   # (the base is checked out in another folder)
        i = p.find("/" + root)
        if i >= 0:
            return p[i + 1:]
        if p.startswith(root):
            return p
    return p


def findings(path):
    """[(key, shown line)] of one report; unreadable / missing reports count as empty."""
    out = []
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    except OSError:
        return out
    seen_tidy = set()
    for line in lines:
        m = CPPCHECK.match(line)
        if m:
            f = norm_path(m["file"])
            out.append(((f, m["id"], m["msg"]), "%s:%s: [%s] %s: %s" % (f, m["line"], m["sev"], m["id"], m["msg"])))
            continue
        m = TIDY.match(line)
        if m:
            f = norm_path(m["file"])
            shown = "%s:%s:%s: warning: %s [%s]" % (f, m["line"], m["col"], m["msg"], m["id"])
            if shown in seen_tidy:   # (a header's warning comes once per file that includes it)
                continue
            seen_tidy.add(shown)
            out.append(((f, m["id"], m["msg"]), shown))
    return out


def new_findings(base_reports, head_reports):
    base = collections.Counter(k for r in base_reports for k, _ in findings(r))
    new = []
    for r in head_reports:
        for k, shown in findings(r):
            if base[k] > 0:
                base[k] -= 1
            else:
                new.append(shown)
    return new


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--base", nargs="+", required=True, help="the reports of the base commit")
    ap.add_argument("--head", nargs="+", required=True, help="the reports of the pull request")
    ap.add_argument("--github", action="store_true", help="also print ::error annotations")
    a = ap.parse_args()
    new = new_findings(a.base, a.head)
    if not new:
        print("no new static-analysis findings")
        return 0
    print("%d new static-analysis finding(s) (not in the base commit):" % len(new))
    for n in new:
        print("  " + n)
        if a.github:
            m = re.match(r"^([^:]+):(\d+):", n)
            if m:
                print("::error file=%s,line=%s::%s" % (m.group(1), m.group(2), n.split(": ", 1)[-1]))
    print("Fix them, or mark a false positive in the code (cppcheck: // cppcheck-suppress <id>; clang-tidy: // NOLINT(<check>)).")
    return 1


if __name__ == "__main__":
    sys.exit(main())
