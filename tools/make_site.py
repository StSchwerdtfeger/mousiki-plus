#!/usr/bin/env python3
"""Builds the project website (start page, status page, manual) into a folder. The workflow pages.yml runs it and publishes the result.

    python3 tools/make_site.py --offline                   # without GitHub's data, to look at the pages: open _site/index.html
    GH_TOKEN=$(gh auth token) python3 tools/make_site.py   # with the results of the workflows and the releases
    python3 tools/make_site.py --coverage <folder>         # also puts in the HTML report of the Coverage workflow (its "coverage" folder)

Needs:  python3 -m pip install markdown   (everything else is the standard library)
The pages are in site/ ({{name}} is filled in here). What they show is read from the project itself, so nothing has to be kept up to date by
hand: the downloads from README.md, the themes from src/themes.cpp, the numbers from tests/performance_test/results/, the manual from its
Markdown file. (To look at the theme picker locally, serve the folder: python3 -m http.server -d _site)
"""
import argparse
import datetime
import json
import os
import re
import shutil
import sys
import urllib.error
import urllib.request
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "site"
MANUAL_DIR = ROOT / "Mousiki_User_Manual"

# workflow file, name on the page, what it does, title of the issue the workflow opens when it finds something (it stays green itself)
CHECKS = [
    ("tests.yml", "Tests", "Unit and UI tests on Linux, macOS and Windows, and with sanitizers", None),
    ("codeql.yml", "CodeQL", "Search for security problems", None),
    ("static-analysis.yml", "Static analysis", "cppcheck and clang-tidy, a weekly report", None),
    ("fuzz.yml", "Fuzzing", "Random input for the parsers, every week", None),
    ("format.yml", "Code format", "clang-format", None),
    ("pins-watch.yml", "Pinned downloads", "FFmpeg, yt-dlp, Python and fonts still match their checksums", "Pinned downloads: out of date"),
    ("vendored-watch.yml", "Vendored libraries", "New versions of the libraries in third_party", "Vendored libraries: updates available"),
    ("build-installers.yml", "Installers", "Packages for all three systems", None),
]
PERFORMANCE = [("idle-paused", "Paused"), ("viz-sphere", "Playing, sphere"), ("viz-spectro", "Playing, spectrogram"),
               ("video", "720p video"), ("milkdrop-default", "MilkDrop"), ("library-second", "Library of 100,000 tracks, paused")]
WORDS = {"ok": "Passed", "bad": "Failed", "warn": "Needs a look", "none": "No result"}


def fill(name, values):
    """The page part site/<name> with every {{key}} replaced; an unknown key is an error, not a hole in the page."""
    return re.sub(r"\{\{(\w+)\}\}", lambda m: str(values[m.group(1)]), (SITE / name).read_text(encoding="utf-8"))


# ---- GitHub ----

class GitHub:
    def __init__(self, repo, offline):
        self.repo, self.offline = repo, offline
        self.failed = False

    def get(self, path):
        """The answer as JSON, or None when there is none: the site is still built, the page says that the result is missing."""
        if self.offline:
            return None
        req = urllib.request.Request("https://api.github.com/repos/%s%s" % (self.repo, path),
                                     headers={"Accept": "application/vnd.github+json", "User-Agent": "mousiki-site"})
        token = os.environ.get("GH_TOKEN")
        if token:
            req.add_header("Authorization", "Bearer " + token)
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return json.load(r)
        except (urllib.error.URLError, TimeoutError, ValueError) as e:
            print("::warning::GitHub did not answer %s: %s" % (path, e))
            self.failed = True
            return None


def state_of(conclusion):
    if conclusion == "success":
        return "ok"
    return "bad" if conclusion in ("failure", "timed_out", "startup_failure") else "none"


def day(iso):
    return datetime.datetime.fromisoformat(iso.replace("Z", "+00:00")).strftime("%d %b %Y")


def runs_of(gh, workflow):
    """The finished runs on the main branch, newest first. Pull requests do not count (a fork's branch may be called main as well);
    cancelled runs were replaced by a newer one and say nothing."""
    data = gh.get("/actions/workflows/%s/runs?per_page=50&status=completed&branch=main" % workflow) or {}
    return [r for r in data.get("workflow_runs", [])
            if not r["event"].startswith("pull_request") and r["conclusion"] not in ("cancelled", "skipped")]


def checks_table(gh):
    issues = gh.get("/issues?state=open&creator=github-actions%5Bbot%5D&per_page=100") or []
    issue_of = {i["title"]: i["html_url"] for i in issues}
    rows, states, tests = [], {}, None
    for workflow, name, what, issue in CHECKS:
        runs = runs_of(gh, workflow)
        if workflow == "tests.yml" and runs:
            tests = runs[0]
        state = state_of(runs[0]["conclusion"]) if runs else "none"
        word = WORDS[state]
        if issue in issue_of:
            state, word = "warn", '<a class="warn" href="%s">%s</a>' % (escape(issue_of[issue]), WORDS["warn"])
        states[workflow] = state
        last = '<a href="%s">%s</a>' % (escape(runs[0]["html_url"]), day(runs[0]["updated_at"])) if runs else "-"
        strip = "".join('<a class="%s" href="%s" aria-label="%s, %s" title="%s, %s"></a>' % (
            (state_of(r["conclusion"]), escape(r["html_url"])) + (WORDS[state_of(r["conclusion"])], day(r["updated_at"])) * 2)
            for r in reversed(runs[:15]))
        rows.append('<tr><th scope="row">%s<small>%s</small></th><td class="state %s">%s</td><td class="date">%s</td><td><div class="runs">%s</div></td></tr>' % (
            escape(name), escape(what), state, word, last, strip))
    return "\n".join(rows), states, tests


def platforms_list(gh, run):
    jobs = (gh.get("/actions/runs/%d/jobs?per_page=50" % run["id"]) or {}).get("jobs", []) if run else []
    if not jobs:
        return '<p class="none">No test run to show yet.</p>'
    return '<dl class="meta">%s</dl>' % "".join('<dt>%s</dt><dd><a class="state %s" href="%s">%s</a></dd>' % (
        escape(j["name"]), state_of(j["conclusion"]), escape(j["html_url"]), WORDS[state_of(j["conclusion"])]) for j in jobs)


def overall(states):
    names = {w: n for w, n, _, _ in CHECKS}
    bad = [names[w] for w, s in states.items() if s == "bad"]
    warn = [names[w] for w, s in states.items() if s == "warn"]
    if bad:
        return "bad", "Failing: " + ", ".join(bad)
    if warn:
        return "warn", "Needs a look: " + ", ".join(warn)
    if states["tests.yml"] != "ok":
        return "none", "No test result yet"
    return "ok", "All checks with a result passed"


def releases_list(gh):
    releases = [r for r in gh.get("/releases?per_page=6") or [] if not r["draft"]]
    if not releases:
        return '<p><a href="https://github.com/%s/releases">All releases on GitHub</a></p>' % gh.repo
    rows = "".join('<tr><th scope="row"><a href="%s">%s</a></th><td>%s</td><td class="num">%s</td></tr>' % (
        escape(r["html_url"]), escape(r["name"] or r["tag_name"]), day(r["published_at"]),
        format(sum(a["download_count"] for a in r["assets"]), ",")) for r in releases)
    return ('<div class="scroll" tabindex="0" role="region" aria-label="Releases"><table><thead><tr><th scope="col">Release</th><th scope="col">Published</th>'
            '<th scope="col" class="num">Downloads</th></tr></thead><tbody>%s</tbody></table></div>') % rows


# ---- the project's own files ----

def themes():
    """The palettes of src/themes.cpp (numbers of the 256 colour palette) as CSS colours: {name: {css variable: #rrggbb}}."""
    def rgb(n):
        if n >= 232:
            return (8 + (n - 232) * 10,) * 3
        steps = (0, 95, 135, 175, 215, 255)
        n -= 16
        return steps[n // 36], steps[n // 6 % 6], steps[n % 6]

    def luminance(c):
        lin = [v / 255 / 12.92 if v <= 10 else ((v / 255 + .055) / 1.055) ** 2.4 for v in c]
        return .2126 * lin[0] + .7152 * lin[1] + .0722 * lin[2]

    def css(number, text=False):
        c = rgb(int(number))
        while text and (luminance(c) + .05) / .05 < 4.5:   # text on black stays readable (WCAG AA), also in the dark themes
            c = tuple(min(255, v + 12) for v in c)
        return "#%02x%02x%02x" % c

    source = (ROOT / "src" / "themes.cpp").read_text(encoding="utf-8")
    block = re.search(r"kPalettes\[\] = \{(.*?)\n\};", source, re.S).group(1)
    result = {}
    for entry in re.findall(r"\{(\s*\"[^{}]*)\}", block):
        v = re.findall(r'"([^"]*)"', entry)   # the order of struct Palette: name, b1, b2, d1, d2, mk, mv, pp, pn, lf, pf, cb, hd ...
        if not all(re.fullmatch(r"\d+", x) and 16 <= int(x) <= 255 for x in (v[1], v[2], v[3], v[4], v[5], v[9], v[12])):
            print("::warning::theme %s left out: a colour is not a palette number from 16 to 255" % v[0])
            continue
        result[v[0]] = {"b1": css(v[1]), "b2": css(v[2]), "d1": css(v[3]), "d2": css(v[4]),
                        "key": css(v[5], True), "list": css(v[9], True), "head": css(v[12], True)}
    if "Vaporwave" not in result:
        sys.exit("make_site.py: the palettes of src/themes.cpp could not be read")
    return result


def downloads():
    """The installer links of README.md, so the release script has one place less to change."""
    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    found = re.findall(r"\((https://github\.com/[^)\s]+/releases/latest/download/Mousiki-([\d.]+)-([\w-]+?)\.(exe|deb|dmg))\)", readme)
    names = {"windows-x64-setup": ("Windows", "Installer, x64"), "linux-amd64": ("Linux", ".deb package, amd64"),
             "macos-universal": ("macOS", "Intel and Apple silicon"), "macos-arm64": ("macOS", "Apple silicon only, smaller")}
    if not found:
        sys.exit("make_site.py: no installer links in README.md")
    items = "".join('<li><a href="%s"><b>%s</b>%s</a></li>' % ((escape(url),) + names.get(kind, (kind, ext)))
                    for url, _, kind, ext in found)
    return items, found[0][1]


def features(out, repo_url):
    """"Features at a glance" of README.md as one frame per part, with its screenshots, so the site says what the README says."""
    import markdown
    from make_manual_pdf import nested_lists_for_python_markdown
    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    found = re.search(r"^## Features at a glance\n(.*?)^## ", readme, re.S | re.M)
    if not found:
        sys.exit("make_site.py: README.md has no 'Features at a glance'")

    def to_html(text):
        text = re.sub(r"<img\b[^>]*>", lambda m: m.group(0).replace("`", ""), nested_lists_for_python_markdown(text))
        return markdown.markdown(text, extensions=["tables", "fenced_code", "sane_lists"])

    def picture(m):
        source = ROOT / m.group(1)
        if not source.is_file():
            print("::warning::README.md shows %s, which does not exist" % m.group(1))
            return m.group(0)
        shutil.copyfile(source, out / "img" / source.name)
        return 'loading="lazy" src="img/%s"' % source.name

    frames = []
    for part in re.split(r"^### ", found.group(1), flags=re.M)[1:]:   # (what stands before the first part is about the README itself)
        title, _, text = part.partition("\n")
        intro, _, details = text.partition("<details>")
        details = re.sub(r"<summary>.*?</summary>", "", details.partition("</details>")[0], flags=re.S)
        body = to_html(intro.strip())
        if details.strip():
            body += "<details><summary>Details and screenshots</summary>%s</details>" % to_html(details.strip())
        body = re.sub(r'src="(readme_images/[^"]+)"', picture, body)
        # links into the repository lead to GitHub
        body = re.sub(r'href="#([^"]*)"', lambda m: 'href="%s#%s"' % (repo_url, m.group(1)), body)
        body = re.sub(r'href="(?!https?:|mailto:)([^"]+)"', lambda m: 'href="%s/blob/main/%s"' % (repo_url, m.group(1)), body)
        frames.append('<section class="frame features"><h2>%s</h2>%s</section>' % (escape(title.strip()), body))
    return "\n".join(frames)


def performance():
    data = {o: json.loads((ROOT / "tests/performance_test/results" / o / "results.json").read_text(encoding="utf-8-sig"))
            for o in ("linux", "windows")}
    by = {o: {r["Scenario"]: r for r in d["results"]} for o, d in data.items()}
    rows = []
    for key, name in PERFORMANCE:
        cells = ["%.1f %%" % by[o][key]["CpuTotalPct"] if key in by[o] else "-" for o in by]
        cells += ["%.0f MB" % by[o][key]["WorkingSetMB"] if key in by[o] else "-" for o in by]
        star = " *" if key.startswith("milkdrop") else ""
        rows.append('<tr><th scope="row">%s%s</th>%s</tr>' % (escape(name), star, "".join('<td class="num">%s</td>' % c for c in cells)))
    versions = sorted({m.group(0) for d in data.values() for m in [re.search(r"v[\d.]+", d["system"]["Mousiki"])] if m})
    memory = "about %.0f MB paused on Linux" % by["linux"]["idle-paused"]["WorkingSetMB"]
    return "\n".join(rows), "Measured with %s, one run each; later runs on Windows measured about 2 %% when paused." % " and ".join(versions), memory


def coverage(folder, out):
    totals = Path(folder) / "totals.txt" if folder else None
    if not totals or not totals.is_file() or not (Path(folder) / "index.html").is_file():
        return '<p class="none">No coverage report to show. The Coverage workflow makes one every week.</p>'
    shutil.copytree(folder, out / "coverage")
    found = re.findall(r"^(lines|functions|branches): ([\d.]+%)", totals.read_text(encoding="utf-8"), re.M)
    return '<dl class="meta">%s</dl><p><a href="coverage/index.html">Open the full report</a></p>' % "".join(
        "<dt>%s</dt><dd>%s reached by the tests</dd>" % (k.capitalize(), v) for k, v in found)


def manual(out, repo_url):
    """The manual as a page: the same Markdown rules as the PDF (make_manual_pdf.py), its pictures next to it."""
    import markdown
    from make_manual_pdf import github_slugger, nested_lists_for_python_markdown
    text = nested_lists_for_python_markdown((MANUAL_DIR / "Mousiki_User_Guide.md").read_text(encoding="utf-8"))
    # Python-Markdown makes <code> of backticks even inside the alt text of a picture, which breaks the tag: they are dropped there
    text = re.sub(r"<img\b[^>]*>", lambda m: m.group(0).replace("`", ""), text)
    html = markdown.markdown(text, extensions=["tables", "fenced_code", "toc", "sane_lists"],
                             extension_configs={"toc": {"slugify": github_slugger()}})
    converter = markdown.Markdown(extensions=["toc", "sane_lists", "tables", "fenced_code"],
                                  extension_configs={"toc": {"slugify": github_slugger(), "toc_depth": "2-4"}})
    converter.convert(text)
    contents = '<details class="contents"><summary>Contents</summary><nav aria-label="Table of contents">%s</nav></details>' % converter.toc

    def picture(m):
        src = m.group(1)
        if re.match(r"https?:", src):
            return m.group(0)
        if not (MANUAL_DIR / src).is_file():
            print("::warning::the manual shows %s, which does not exist: left out" % src)
            return ""
        (out / "manual" / src).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(MANUAL_DIR / src, out / "manual" / src)
        return m.group(0).replace("<img", '<img loading="lazy"', 1)

    html = re.sub(r'<img\b[^>]*?\bsrc="([^"]+)"[^>]*>', picture, html)
    # links to other files of the project lead to GitHub
    return contents, re.sub(r'href="(?!https?:|#|mailto:)([^"]+)"',
                  lambda m: 'href="%s/blob/main/%s"' % (repo_url, os.path.normpath("Mousiki_User_Manual/" + m.group(1)).replace(os.sep, "/")), html)


def main():
    ap = argparse.ArgumentParser(description="Mousiki website")
    ap.add_argument("--out", default=str(ROOT / "_site"), help="the folder to write (emptied first)")
    ap.add_argument("--repo", default="StSchwerdtfeger/mousiki-plus", help="whose workflows and releases are shown")
    ap.add_argument("--coverage", help="the 'coverage' folder of the Coverage workflow's artifact")
    ap.add_argument("--offline", action="store_true", help="do not ask GitHub")
    a = ap.parse_args()

    out = Path(a.out).resolve()
    if out.exists():
        if not (out / ".mousiki-site").is_file():   # never empty a folder this script did not make
            sys.exit("make_site.py: %s exists and is not an earlier output of this script" % out)
        shutil.rmtree(out)
    (out / "img").mkdir(parents=True)
    (out / "manual").mkdir()
    (out / ".mousiki-site").touch()

    gh, repo_url = GitHub(a.repo, a.offline), "https://github.com/" + a.repo
    all_themes, (items, version), (perf_rows, perf_note, memory) = themes(), downloads(), performance()
    checks, states, tests = checks_table(gh)
    overall_class, overall_text = overall(states)
    if gh.failed and overall_class == "ok":   # a missing answer must not look like a pass
        overall_class, overall_text = "warn", "Some results could not be read"
    now = datetime.datetime.now(datetime.timezone.utc)

    def page(path, title, description, body, current):
        up = "../" * path.count("/")
        nav = "\n  ".join('<a href="%s%s"%s>%s</a>' % (up, href, ' aria-current="page"' if href == current else "", text)
                          for href, text in (("manual/index.html", "Manual"), ("status.html", "Status")))
        (out / path).write_text(fill("page.html", dict(title=title, description=description, root=up, nav=nav, repo_url=repo_url, body=body)),
                                encoding="utf-8")

    page("index.html", "Mousiki Plus", "A music, radio and audio book player for the terminal on Windows, Linux and macOS.", fill("index.html", dict(
        features=features(out, repo_url), version=version, memory=memory, theme_count=len(all_themes), downloads=items, repo_url=repo_url,
        build_state={"ok": "Tests passed", "bad": "Tests failed"}.get(states["tests.yml"], "See the status page"))), "index.html")
    page("status.html", "Status of Mousiki Plus", "Test results, coverage, performance and releases of Mousiki Plus.", fill("status.html", dict(
        overall_class=overall_class, overall=escape(overall_text), built=now.strftime("%d %b %Y, %H:%M UTC"), built_iso=now.isoformat(timespec="seconds"),
        platforms=platforms_list(gh, tests), checks=checks, coverage=coverage(a.coverage, out), performance=perf_rows,
        performance_note=perf_note, releases=releases_list(gh), repo_url=repo_url)), "status.html")
    contents, text = manual(out, repo_url)
    page("manual/index.html", "Mousiki Plus manual", "The user guide of Mousiki Plus.",
         '%s\n<article class="manual">%s</article>' % (contents, text), "manual/index.html")

    (out / "themes.json").write_text(json.dumps(all_themes), encoding="utf-8")
    for name in ("style.css", "site.js", "demo.json"):
        shutil.copyfile(SITE / name, out / name)
    shutil.copyfile(ROOT / "mousiki.ico", out / "mousiki.ico")
    for name in ("intro_main_ui.jpg", "intro_radio_ui.jpg", "audio_book_main_ui.jpg",   # the three players and the preview gifs
                 "mousiki_visualisations.gif", "mousiki_intro.gif", "mousiki_themes.gif", "mousiki_pane_styles.gif", "mousiki_xy_mode_osci.gif"):
        shutil.copyfile(ROOT / "readme_images" / name, out / "img" / name)
    (out / "fonts").mkdir()
    for name in ("MousikiMono-Regular.ttf", "MousikiMono-Bold.ttf", "MousikiMono-OFL.txt"):
        shutil.copyfile(ROOT / "packaging" / "fonts" / name, out / "fonts" / name)
    print("%s: %d files, %.1f MB" % (out, sum(f.is_file() for f in out.rglob("*")),
                                     sum(f.stat().st_size for f in out.rglob("*") if f.is_file()) / 1e6))


if __name__ == "__main__":
    main()
