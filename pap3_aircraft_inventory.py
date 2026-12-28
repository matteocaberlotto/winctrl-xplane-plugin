#!/usr/bin/env python3
"""PAP3 / X-Plane aircraft static DataRef and command inventory.
Python 3.9+, standard library only. Does not execute aircraft code.
"""
import argparse
import bisect
import collections
import json
import os
from pathlib import Path
import re
import sys
import tempfile

VERSION = "1.0.0"

# Recognize slash-separated identifiers with optional literal array indices.
IDENT = r"[A-Za-z_][A-Za-z0-9_.-]*(?:/[A-Za-z0-9_][A-Za-z0-9_.-]*(?:\[\d+\])?)+"
PATH_RE = re.compile(r"(?<![\w./:@\\-])(" + IDENT + r")(?![\w./\\-])")
QUOTED_IDENT = r"""["']\s*(?P<id>""" + IDENT + r""")\s*["']"""
DATA_FUN = (
    "find_dataref|create_dataref|deferred_dataref|define_shared_dataref|wrap_dref_any|"
    "get_dataref|getDataRef|findDataRef|createDataRef|registerDataRef|"
    "XPLMFindDataRef|XPLMRegisterDataAccessor|globalProperty(?:[ifds]|[ifd]a)?|"
    "createGlobalProperty(?:[ifds]|[ifd]a)?|defineProperty|DataRef|dataref_table"
)
CMD_FUN = (
    "find_command|create_command|deferred_command|replace_command|wrap_command|"
    "command_once|command_begin|command_end|commandOnce|commandBegin|commandEnd|"
    "findCommand|createCommand|getCommand|replaceCommand|XPLMFindCommand|XPLMCreateCommand"
)
CALLS = [
    ("dataref", re.compile(r"\b(?:" + DATA_FUN + r")\s*\(\s*" + QUOTED_IDENT, re.I)),
    ("command", re.compile(r"\b(?:" + CMD_FUN + r")\s*\(\s*" + QUOTED_IDENT, re.I)),
    # FlyWithLua dataref(alias, path, mode), plus create_command with path first above.
    ("dataref", re.compile(r"""\bdataref\s*\(\s*["'][^"'\r\n]*["']\s*,\s*""" + QUOTED_IDENT, re.I)),
    ("dataref", re.compile(r"""\bdataref\s*\(\s*""" + QUOTED_IDENT, re.I)),
]
FIELDS = [
    ("dataref", re.compile(r"""\b(?:datarefs?|data_ref|dref)\b["']?\s*[:=]\s*""" + QUOTED_IDENT, re.I)),
    ("command", re.compile(r"""\b(?:commands?|command_ref|cmd)\b["']?\s*[:=]\s*""" + QUOTED_IDENT, re.I)),
    ("dataref", re.compile(r"<(?:dataref|data_ref|dref)\s*>\s*(?P<id>" + IDENT + r")\s*</", re.I)),
    ("command", re.compile(r"<(?:command|cmd)\s*>\s*(?P<id>" + IDENT + r")\s*</", re.I)),
]
# Paths used by scenery, textures, models, generic resources, etc.
ASSET_ROOTS = {
    "objects", "object", "textures", "texture", "sounds", "sound", "fonts",
    "images", "image", "icons", "liveries", "plugins", "resources", "scripts",
    "modules", "airfoils", "cockpit", "cockpit_3d", "fmod", "documentation",
    "docs", "output", "lib", "assets", "include", "src", "acf",
}
ASSET_EXT = {
    ".png", ".dds", ".jpg", ".jpeg", ".bmp", ".tga", ".gif", ".webp", ".svg",
    ".obj", ".acf", ".afl", ".wav", ".ogg", ".mp3", ".flac", ".bank", ".snd",
    ".txt", ".pdf", ".md", ".html", ".htm", ".css", ".js", ".json", ".xml",
    ".ini", ".cfg", ".csv", ".lua", ".py", ".h", ".hpp", ".c", ".cpp",
    ".dll", ".so", ".dylib", ".xpl", ".exe", ".zip", ".ttf", ".otf", ".fnt",
    ".dat", ".bin", ".log", ".prf", ".ini", ".sit", ".fms",
}
BINARY_EXT = {
    ".png", ".dds", ".jpg", ".jpeg", ".bmp", ".tga", ".gif", ".webp", ".ico",
    ".wav", ".ogg", ".mp3", ".flac", ".bank", ".pdf", ".zip", ".7z", ".rar",
    ".gz", ".dll", ".so", ".dylib", ".xpl", ".exe", ".pdb", ".ttf", ".otf",
    ".woff", ".woff2", ".pyc", ".luac", ".class", ".bin", ".blend", ".psd",
}
SKIP_DIRS = {".git", ".svn", ".hg", "__pycache__", "node_modules"}
CATEGORIES = {
    "Autopilot": r"auto\s*pilot|\bap\d*\b|\bmcp\b|\bfcu\b|\b(?:afds|afcs)\b|\b(?:lnav|vnav|flch|lchg|cmd|cws)\b|heading\s*(?:sel|hold|sync|bug|mode|select)|alt(?:itude)?\s*(?:sel|hold|capture|mode|select|acq|intv)|vertical\s*speed|\b(?:vs|vvi|pitch)\s*(?:mode|hold|sel|select|dial|wheel|knob)|speed\s*intervention|approach\s*mode|flight\s*level\s*change",
    "Autothrottle": r"auto\s*(?:throttle|thrust)|\b(?:athr|at|a thr|a t)\b|thrust\s*(?:mode|hold|arm)|speed\s*(?:mode|hold|sel|select)|\b(?:n1|toga|to ga|mach)\s*(?:mode|hold|sel|select|arm)",
    "Flight Director": r"flight\s*director|\bfd\d*\b|\bfdir\b",
    "Navigation": r"\b(?:nav\d*|vor\d*|ils\d*|dme\d*|adf\d*|gps\d*|fms\d*|fmc\d*|mcdu\d*|hsi\d*|efis|nd|cdi|crs\d*|obs\d*|loc|g/s|glideslope|rnav|lnav|vnav|radios?|waypoint|course|frequency|bearing)\b|locali[sz]er|glide\s*slope|flight\s*plan|nav\s*display",
    "Electrical": r"\belectr\w*\b|\b(?:battery|batt|generator|gen|alternator|bus|buses|avionics|voltage|amperage|inverter|rectifier|tr|tru|gpu)\d*\b|ground\s*power|external\s*power|power\s*(?:supply|source|bus)|apu\s*gen",
    "Lighting": r"\b(?:light\w*|lt|lts|lamp\w*|backlight\w*|back\s*light\w*|illum\w*|brightness|dimmer\w*|dimming|rheostat|strobe|beacon|flood|spotlight|annunciator\w*|led\d*)\b",
}
RULES = {name: re.compile(rule, re.I) for name, rule in CATEGORIES.items()}


def classify(identifier):
    # Split camelCase, underscores, dash and namespace separators; keep acronym tokens.
    value = re.sub(r"([a-z0-9])([A-Z])", r"\1 \2", identifier)
    value = re.sub(r"([A-Z])([A-Z][a-z])", r"\1 \2", value)
    value = re.sub(r"[^A-Za-z0-9]+", " ", value).lower()
    return [name for name, rule in RULES.items() if rule.search(value)]


def plausible(identifier):
    """Filter generic candidates only; explicit API/format evidence wins."""
    parts = identifier.split("/")
    return (parts[0].lower() not in ASSET_ROOTS
            and not any(p.lower().endswith(tuple(ASSET_EXT)) for p in parts)
            and not any(p in {".", ".."} for p in parts)
            and not re.search(r"\.(?:com|org|net|io|edu|gov)$", parts[0], re.I))


def decode_text(data):
    if data.startswith((b"\xff\xfe\x00\x00", b"\x00\x00\xfe\xff")):
        encoding = "utf-32"
    elif data.startswith((b"\xff\xfe", b"\xfe\xff")):
        encoding = "utf-16"
    else:
        if b"\x00" in data:
            return None
        encoding = "utf-8-sig"
    try:
        value = data.decode(encoding)
    except UnicodeError:
        if encoding != "utf-8-sig":
            return None
        try:
            value = data.decode("cp1252")
        except UnicodeError:
            return None
    if value and sum(ord(c) < 32 and c not in "\r\n\t\f" for c in value) / len(value) > .005:
        return None
    return value


def line_candidates(line, suffix, manifest_kind=None):
    """Yield (identifier, kind, evidence, position), once per occurrence."""
    explicit = {}
    for kind, pattern in CALLS + FIELDS:
        for match in pattern.finditer(line):
            pos = match.start("id")
            explicit.setdefault(pos, set()).add((match.group("id"), kind, "explicit_reference"))
    # Plain DataRefs.txt / Commands.txt-style lists: identifier is the first field.
    if manifest_kind:
        match = PATH_RE.match(line.lstrip())
        if match and (match.end() == len(line.lstrip()) or line.lstrip()[match.end()].isspace()):
            pos = len(line) - len(line.lstrip()) + match.start(1)
            explicit.setdefault(pos, set()).add((match.group(1), manifest_kind, "named_manifest"))
    # X-Plane OBJ8 animation and manipulator syntax.
    words = line.lstrip().split(None, 1)
    directive = words[0].upper() if words else ""
    if suffix == ".obj":
        candidates = list(PATH_RE.finditer(line))
        if directive.startswith("ANIM_") or directive == "ATTR_light_level".upper():
            for match in candidates:
                explicit.setdefault(match.start(1), set()).add((match.group(1), "dataref", "obj_animation"))
        elif directive.startswith("ATTR_MANIP_COMMAND"):
            count = 2 if any(s in directive for s in ("AXIS", "KNOB", "UP_DOWN", "LEFT_RIGHT")) else 1
            for match in candidates[:count]:
                explicit.setdefault(match.start(1), set()).add((match.group(1), "command", "obj_manipulator"))
        elif directive.startswith("ATTR_MANIP_") and any(s in directive for s in
                ("DRAG", "PUSH", "TOGGLE", "RADIO", "DELTA", "WRAP", "AXIS_KNOB")):
            for match in candidates:
                if plausible(match.group(1)):
                    explicit.setdefault(match.start(1), set()).add((match.group(1), "dataref", "obj_manipulator"))
    # Explicit matches may be embedded in strings; generic matches are candidates.
    for pos, items in sorted(explicit.items()):
        for identifier, kind, evidence in sorted(items):
            yield identifier, kind, evidence, pos
    for match in PATH_RE.finditer(line):
        identifier = match.group(1)
        if match.start(1) not in explicit and plausible(identifier):
            yield identifier, "unknown", "path_candidate", match.start(1)


def scan(root, max_bytes, include_locations, excluded):
    inventory = {}
    stats = collections.Counter()
    def walk_error(_error):
        stats["unreadable_directories"] += 1
    for directory, dirs, filenames in os.walk(root, followlinks=False, onerror=walk_error):
        dirs[:] = sorted(d for d in dirs if d not in SKIP_DIRS and not (Path(directory) / d).is_symlink())
        for filename in sorted(filenames):
            path = Path(directory) / filename
            stats["files_seen"] += 1
            try:
                if path.is_symlink() or not path.is_file() or path.resolve() in excluded:
                    stats["skipped_special_or_output"] += 1
                    continue
                suffix = path.suffix.lower()
                if suffix in BINARY_EXT:
                    stats["skipped_binary"] += 1
                    continue
                if max_bytes and path.stat().st_size > max_bytes:
                    stats["skipped_size"] += 1
                    continue
                raw = path.read_bytes()
                if max_bytes and len(raw) > max_bytes:
                    stats["skipped_size"] += 1
                    continue
                content = decode_text(raw)
            except OSError:
                stats["unreadable_files"] += 1
                continue
            if content is None:
                stats["skipped_binary"] += 1
                continue
            stats["text_files_scanned"] += 1
            relative = path.relative_to(root).as_posix()
            basename = path.stem.lower().replace("_", "").replace("-", "")
            manifest_kind = None
            if suffix in {".txt", ".lst", ".list", ""}:
                if basename in {"datarefs", "dataref", "customdatarefs"}:
                    manifest_kind = "dataref"
                elif basename in {"commands", "command", "customcommands"}:
                    manifest_kind = "command"
            line_starts = [0] + [m.end() for m in re.finditer(r"\n", content)]
            multiline = collections.defaultdict(list)
            for kind, pattern in CALLS + FIELDS:
                for match in pattern.finditer(content):
                    if "\n" not in match.group(0):
                        continue
                    absolute = match.start("id")
                    number = bisect.bisect_right(line_starts, absolute)
                    multiline[number].append((match.group("id"), kind,
                                               "explicit_reference", absolute - line_starts[number - 1]))
            for number, line in enumerate(content.split("\n"), 1):
                # Multiple explicit patterns can identify the same occurrence.
                seen = set()
                for identifier, kind, evidence, pos in (*line_candidates(line, suffix, manifest_kind), *multiline.get(number, ())):
                    record = inventory.setdefault(identifier, {
                        "identifier": identifier, "categories": classify(identifier),
                        "kinds": set(), "evidence": set(), "occurrences": 0,
                        "files": set(), "locations": [],
                    })
                    if kind != "unknown":
                        record["kinds"].add(kind)
                    record["evidence"].add(evidence)
                    key = (identifier, pos)
                    if key not in seen:
                        seen.add(key)
                        record["occurrences"] += 1
                        record["files"].add(relative)
                        if include_locations and len(record["locations"]) < 20:
                            record["locations"].append({"file": relative, "line": number})
    results = []
    for identifier, record in sorted(inventory.items(), key=lambda item: (item[0].lower(), item[0])):
        kinds = sorted(record["kinds"])
        categories = record["categories"] or ["Unclassified"]
        result = {
            "identifier": identifier,
            "kind": kinds[0] if len(kinds) == 1 else ("ambiguous" if kinds else "unknown"),
            "categories": categories,
            "evidence": sorted(record["evidence"]),
            "occurrences": record["occurrences"],
            "file_count": len(record["files"]),
        }
        if include_locations:
            result["locations"] = record["locations"]
        results.append(result)
    return results, stats


def make_report(entries, stats, max_bytes, locations):
    counts = collections.Counter(r["kind"] for r in entries)
    by_category = collections.Counter(c for r in entries for c in r["categories"])
    return {
        "schema_version": 1,
        "tool_version": VERSION,
        "notes": [
            "Static text-only inventory; no source text or absolute paths included.",
            "Unknown = lexical path candidate, not a confirmed DataRef or command.",
            "Explicit evidence indicates a reference, not runtime availability or writability.",
            "Categories are heuristic, non-exclusive, and based on identifier names.",
            "Compiled plugins, constructed strings and encrypted files may be missed.",
            "Generic candidates can include unrelated paths; review before sharing.",
        ],
        "scan": {"max_file_bytes": max_bytes or None, "locations_included": locations,
                 **{k: stats[k] for k in (
                     "files_seen", "text_files_scanned", "skipped_binary", "skipped_size",
                     "skipped_special_or_output", "unreadable_files", "unreadable_directories")}},
        "summary": {
            "unique_identifiers": len(entries),
            "by_kind": {k: counts[k] for k in ("dataref", "command", "unknown", "ambiguous")},
            "by_category": {k: by_category[k] for k in (*CATEGORIES, "Unclassified")},
        },
        "entries": entries,
    }


def write_json(path, report):
    # Atomic output; refuse overwrites at CLI level unless user explicitly requests it.
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", newline="\n",
                                    dir=path.parent, delete=False) as handle:
        temporary = Path(handle.name)
        try:
            json.dump(report, handle, indent=2, ensure_ascii=False)
            handle.write("\n")
        except BaseException:
            handle.close()
            temporary.unlink(missing_ok=True)
            raise
    try:
        os.replace(temporary, path)
    finally:
        temporary.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("aircraft", type=Path, help="X-Plane aircraft directory")
    parser.add_argument("-o", "--output", type=Path, default=Path("pap3_inventory.json"),
                        help="JSON report path (default: pap3_inventory.json in current directory)")
    parser.add_argument("--max-mib", type=int, default=32,
                        help="maximum file size in MiB (default 32, 0 = unlimited)")
    parser.add_argument("--locations", action="store_true",
                        help="include up to 20 relative file/line locations per identifier (off by default)")
    parser.add_argument("--force", action="store_true", help="allow replacing an existing output report")
    parser.add_argument("--version", action="version", version=VERSION)
    args = parser.parse_args()
    root = args.aircraft.expanduser().resolve()
    output = args.output.expanduser().resolve()
    if not root.is_dir():
        parser.error("aircraft must be an existing directory")
    if args.max_mib < 0:
        parser.error("--max-mib must be zero or positive")
    if output.suffix.lower() != ".json":
        parser.error("output must end in .json")
    if not output.parent.is_dir():
        parser.error("output directory must exist")
    if output.is_relative_to(root):
        parser.error("output must be outside the aircraft directory")
    if output.exists() and not args.force:
        parser.error("output already exists (choose a new path or use --force)")
    entries, stats = scan(root, args.max_mib * 1024 * 1024, args.locations, {output})
    report = make_report(entries, stats, args.max_mib * 1024 * 1024, args.locations)
    try:
        write_json(output, report)
    except OSError as error:
        parser.exit(1, f"Could not write report: {error}\n")
    print(f"Text files scanned: {stats['text_files_scanned']}")
    print(f"Unique identifiers: {len(entries)}")
    for kind, count in report["summary"]["by_kind"].items():
        print(f"  {kind:10s} {count:6d}")
    for category, count in report["summary"]["by_category"].items():
        print(f"  {category:17s} {count:6d}")
    if stats["unreadable_files"] or stats["unreadable_directories"] or stats["skipped_size"]:
        print("Some files/directories were skipped; see scan counters in JSON.", file=sys.stderr)
    print(f"Report: {output}")


if __name__ == "__main__":
    main()
