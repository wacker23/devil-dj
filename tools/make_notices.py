"""THIRD_PARTY_NOTICES.txt for the installer (P8-06).

Every shipped package in docs/LICENSES.md's "Manifest packages" table, with its licence text from the build tree
(FetchContent sources under build/<preset>/_deps, vcpkg ports under build/<preset>/vcpkg_installed/<triplet>/share)
and the codecs bundled inside JUCE. Fails when a shipped package has no licence text, so a new dependency can't
ship without its notice.

Usage: python tools/make_notices.py [--build build/windows-x64] [--out build/installer/THIRD_PARTY_NOTICES.txt]
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Package id (as in LICENSES.md) -> (title, licence files relative to the build dir; the first that exists of each
# group). ONNX Runtime and DirectML also carry their own third-party notices.
SOURCES = {
    "juce": ("JUCE 8 (used under the JUCE 8 End User Licence Agreement, Starter tier)",
             [["_deps/juce-src/LICENSE.md"]]),
    "signalsmith-linear": ("Signalsmith Linear", [["_deps/signalsmith-linear-src/LICENSE.txt"]]),
    "signalsmith-stretch": ("Signalsmith Stretch", [["_deps/signalsmith-stretch-src/LICENSE.txt"]]),
    "quickjs-ng": ("QuickJS-ng", [["_deps/quickjs-ng-src/LICENSE"]]),
    "onnxruntime-directml": ("ONNX Runtime", [["_deps/onnxruntime-directml-src/LICENSE"],
                                              ["_deps/onnxruntime-directml-src/ThirdPartyNotices.txt"]]),
    "directml": ("DirectML (Microsoft.AI.DirectML), redistributed unmodified",
                 [["_deps/directml-src/LICENSE.txt"], ["_deps/directml-src/ThirdPartyNotices.txt"]]),
    "sqlite3": ("SQLite (public domain)", [["vcpkg_installed/x64-windows-static/share/sqlite3/copyright"]]),
    "taglib": ("TagLib (used under the Mozilla Public License 1.1, unmodified)",
               [["vcpkg_installed/x64-windows-static/share/taglib/COPYING.MPL",
                 "vcpkg_installed/x64-windows-static/share/taglib/copyright"]]),
    "zlib": ("zlib", [["vcpkg_installed/x64-windows-static/share/zlib/copyright"]]),
    "utfcpp": ("utfcpp", [["vcpkg_installed/x64-windows-static/share/utfcpp/copyright"]]),
    "xxhash": ("xxHash", [["vcpkg_installed/x64-windows-static/share/xxhash/copyright"]]),
}

# Inside JUCE's juce_audio_formats (not separate packages).
BUNDLED = [
    ("libFLAC (inside JUCE)", "_deps/juce-src/modules/juce_audio_formats/codecs/flac/Flac Licence.txt"),
    ("libogg / libvorbis (inside JUCE)", "_deps/juce-src/modules/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt"),
]


def shipped_packages():
    text = (ROOT / "docs" / "LICENSES.md").read_text(encoding="utf-8")
    section = text.split("### Manifest packages", 1)[1]
    out = []
    for line in section.splitlines():
        m = re.match(r"\|\s*([a-z0-9][a-z0-9-]*)\s*\|[^|]*\|\s*([^|]+?)\s*\|\s*(yes|no)", line)
        if m and m.group(3) == "yes":
            out.append((m.group(1), m.group(2)))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", default=str(ROOT / "build" / "windows-x64"))
    ap.add_argument("--out", default=str(ROOT / "build" / "installer" / "THIRD_PARTY_NOTICES.txt"))
    args = ap.parse_args()
    build = pathlib.Path(args.build)

    parts = ["Devil-DJ - third-party software notices",
             "=======================================",
             "",
             "Devil-DJ includes the software below. Each part is used under the licence shown with it.",
             ""]
    missing = []
    for package, licence in shipped_packages():
        if package not in SOURCES:
            missing.append(f"{package}: no licence source listed in tools/make_notices.py")
            continue
        title, groups = SOURCES[package]
        texts = []
        for group in groups:
            found = next((build / p for p in group if (build / p).is_file()), None)
            if found is None:
                missing.append(f"{package}: none of {group} under {build}")
                continue
            texts.append(found.read_text(encoding="utf-8", errors="replace").strip())
        parts += ["-" * 78, f"{title}  [{licence}]", "-" * 78, ""] + ["\n\n".join(texts), ""]
    for title, path in BUNDLED:
        f = build / path
        if not f.is_file():
            missing.append(f"{title}: {f} not found")
            continue
        parts += ["-" * 78, title, "-" * 78, "", f.read_text(encoding="utf-8", errors="replace").strip(), ""]
    if missing:
        print("make_notices: missing licence texts:\n  " + "\n  ".join(missing), file=sys.stderr)
        return 1
    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(parts) + "\n", encoding="utf-8", newline="\r\n")
    print(f"make_notices: {out} ({out.stat().st_size // 1024} KB, {len(shipped_packages())} packages + {len(BUNDLED)} bundled)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
