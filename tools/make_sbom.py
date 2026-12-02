#!/usr/bin/env python3
"""Writes the software bill of materials (SBOM) of a Mousiki release: CycloneDX 1.5, JSON.

  python tools/make_sbom.py --out packaging/dist/Mousiki-5.4.0-sbom.cdx.json [--version 5.4.0]

Lists Mousiki itself, the libraries shipped as source (third_party/VENDORED.json) and the bundled tools (packaging/pins.json:
yt-dlp, FFmpeg, Python ... with their exact download address and SHA-256, and SDL2 from packaging/release.py; projectM and the MilkDrop presets from
tools/milkdrop-windows.ps1). Standard library only; no network."""
import argparse
import datetime
import json
import re
import sys
import uuid
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import vendored_versions  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def project_version():
    m = re.search(r"project\(mousiki\s+VERSION\s+([0-9][0-9.]*)", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))
    return m.group(1) if m else "unknown"


def license_entry(expr):
    return [{"expression": expr}] if re.search(r"\b(OR|AND|WITH)\b", expr) else [{"license": {"id": expr}}]


def vendored_components():
    out = []
    for lib in vendored_versions.load():
        ver = lib["version"]
        comp = {
            "type": "library",
            "bom-ref": "vendored/" + lib["name"],
            "name": lib["name"],
            "version": ver,
            "description": lib.get("use", ""),
            "licenses": license_entry(lib.get("license", "NOASSERTION")),
            "externalReferences": [{"type": "vcs", "url": "https://github.com/" + lib["upstream"]}],
            "properties": [{"name": "mousiki:shipped-as", "value": "source in " + lib.get("path", "third_party/")}],
        }
        if ver != "unknown":
            comp["purl"] = "pkg:github/%s@%s" % (lib["upstream"], ver)
        out.append(comp)
    return out


def tool_version(name, url):
    """Best effort: the version number out of the pinned file name or address."""
    for text in (url, name):
        m = re.search(r"(\d{4}\.\d{2}\.\d{2}|\d+\.\d+(?:\.\d+)*)", text.replace("-", " "))
        if m:
            return m.group(1)
    return "unknown"


# The licences of the bundled programs (by the start of the file name). The FFmpeg builds we bundle (gyan.dev "essentials", John Van Sickle's
# static builds) are GPL builds: they are configured with --enable-gpl --enable-version3.
TOOL_LICENSES = (("yt-dlp", "Unlicense"), ("ffmpeg", "GPL-3.0-or-later"), ("python", "PSF-2.0"), ("CascadiaCode", "OFL-1.1"))


def tool_license(name):
    for prefix, lic in TOOL_LICENSES:
        if name.startswith(prefix):
            return license_entry(lic)
    return None


def sdl2_component():
    """SDL2.dll of the Windows packages (the scope / spectrogram windows): version and SHA-256 are constants of packaging/release.py."""
    path = ROOT / "packaging" / "release.py"
    if not path.is_file():
        return []
    text = path.read_text(encoding="utf-8")
    v = re.search(r'^SDL2_VERSION\s*=\s*"([^"]+)"', text, re.M)
    h = re.search(r'^SDL2_WIN64_SHA256\s*=\s*"([0-9a-f]{64})"', text, re.M)
    if not v or not h:
        return []
    ver = v.group(1)
    url = "https://github.com/libsdl-org/SDL/releases/download/release-%s/SDL2-%s-win32-x64.zip" % (ver, ver)
    return [{
        "type": "library",
        "bom-ref": "tool/SDL2",
        "name": "SDL2",
        "version": ver,
        "description": "windows of the oscilloscope, spectrogram and MilkDrop (SDL2.dll, Windows x64 packages)",
        "licenses": license_entry("Zlib"),
        "hashes": [{"alg": "SHA-256", "content": h.group(1)}],
        "externalReferences": [{"type": "distribution", "url": url}],
        "properties": [{"name": "mousiki:shipped-as", "value": "bundled library (packaging/release.py, Windows x64 only)"}],
        "purl": "pkg:github/libsdl-org/SDL@release-" + ver,
    }]


def tool_components():
    path = ROOT / "packaging" / "pins.json"
    if not path.is_file():
        return []
    files = json.loads(path.read_text(encoding="utf-8")).get("files", {})
    out = []
    for name, pin in sorted(files.items()):
        out.append({
            "type": "application",
            "bom-ref": "tool/" + name,
            "name": name,
            "version": pin.get("version") or tool_version(name, pin.get("url", "")),
            "hashes": [{"alg": "SHA-256", "content": pin["sha256"]}],
            "externalReferences": [{"type": "distribution", "url": pin["url"]}],
            "properties": [{"name": "mousiki:shipped-as", "value": "bundled program (packaging/pins.json)"}],
        })
        lic = tool_license(name)
        if lic:
            out[-1]["licenses"] = lic
    return out


MILKDROP_LICENSES = {"projectm": "LGPL-2.1-only", "projectm-eval": "MIT", "presets": None, "textures": None}


def milkdrop_components():
    """projectM and the preset packs the Windows packages bundle (pins in tools/milkdrop-windows.ps1: one commit each; the
    checksum is over the archive's files, see that script)."""
    path = ROOT / "tools" / "milkdrop-windows.ps1"
    if not path.is_file():
        return []
    text = path.read_text(encoding="utf-8")
    out = []
    for name, url, manifest in re.findall(r"Name = '([^']+)'\s+Url\s+= '([^']+)'\s+Manifest = '([0-9a-f]{64})'", text):
        comp = {
            "type": "library" if name.startswith("projectm") else "data",
            "bom-ref": "milkdrop/" + name,
            "name": name,
            "version": url.rsplit("/", 1)[-1].replace(".zip", ""),
            "externalReferences": [{"type": "distribution", "url": url}],
            "properties": [{"name": "mousiki:shipped-as", "value": "Windows packages: built / unpacked by tools/milkdrop-windows.ps1"},
                           {"name": "mousiki:files-sha256-manifest", "value": manifest}],
        }
        if MILKDROP_LICENSES.get(name):
            comp["licenses"] = license_entry(MILKDROP_LICENSES[name])
        out.append(comp)
    return out


def build(version):
    return {
        "bomFormat": "CycloneDX",
        "specVersion": "1.5",
        "serialNumber": "urn:uuid:" + str(uuid.uuid4()),
        "version": 1,
        "metadata": {
            "timestamp": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            "tools": [{"name": "tools/make_sbom.py"}],
            "component": {
                "type": "application",
                "bom-ref": "mousiki-plus",
                "name": "Mousiki Plus",
                "version": version,
                "licenses": [{"license": {"id": "Apache-2.0"}}],
                "purl": "pkg:github/StSchwerdtfeger/mousiki-plus@v" + version,
                "externalReferences": [{"type": "vcs", "url": "https://github.com/StSchwerdtfeger/mousiki-plus"}],
            },
        },
        "components": vendored_components() + tool_components() + sdl2_component() + milkdrop_components(),
    }


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", required=True)
    ap.add_argument("--version", default=None)
    a = ap.parse_args()
    version = (a.version or project_version()).lstrip("v")
    out = Path(a.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    doc = build(version)
    out.write_text(json.dumps(doc, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print("wrote %s (%d components)" % (out, len(doc["components"])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
