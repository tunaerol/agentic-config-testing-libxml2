#!/usr/bin/env python3
"""Map libxml2's own test programs to the options they depend on.

libxml2's tests guard option-dependent code with the preprocessor
(`#ifdef LIBXML_XPATH_ENABLED` ...), the analogue of SQLite's `ifcapable`. This script
tracks the #if/#ifdef/#else/#endif nesting of every test source that `make check` runs and
records, for each code line, which option macros must be ON for it to be compiled.

Output:
  * per test group of runtest.c's testDescriptions[] table: the guarding options
  * per option pair of the model: test-source lines and runtest groups guarded by BOTH

A guard on both options is a proxy: code can exercise a pair without being guarded on it
(e.g. a test that is always compiled but parses HTML when HTML happens to be on).

Usage:
  python3 scripts/map_features.py --src /opt/libxml2-2.15.4 \
      --json tests/existing/feature-map.json --md tests/existing/feature-map.md
"""
import argparse, glob, itertools, json, os, re

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEST_SOURCES = ["runtest.c", "testrecurse.c", "testapi.c", "testcatalog.c", "testchar.c",
                "testdict.c", "testparser.c", "testModule.c", "runxmlconf.c", "runsuite.c",
                "fuzz/*.c"]
MACRO = {"XPATH": "LIBXML_XPATH_ENABLED", "HTML": "LIBXML_HTML_ENABLED",
         "SCHEMAS": "LIBXML_SCHEMAS_ENABLED", "VALID": "LIBXML_VALID_ENABLED",
         "ZLIB": "LIBXML_ZLIB_ENABLED", "THREADS": "LIBXML_THREAD_ENABLED"}
REV = {v: k for k, v in MACRO.items()}
MACRO_RE = re.compile(r"LIBXML_[A-Z0-9_]+_ENABLED")


def positive(cond, directive):
    """Option macros that must be defined for the branch to be taken (conservative:
    only a plain #ifdef X, or #if with 'defined(X)' joined by && and not negated)."""
    if directive == "ifdef":
        return set(MACRO_RE.findall(cond))
    if directive == "ifndef":
        return set()
    if "||" in cond:
        return set()
    return {m for m in MACRO_RE.findall(cond) if not re.search(r"!\s*defined\s*\(?\s*" + m, cond)}


def scan(path):
    stack, out = [], []        # stack of (macros_if_taken, in_else)
    for lineno, line in enumerate(open(path, errors="replace"), 1):
        s = line.strip()
        m = re.match(r"#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", s)
        if m:
            d, cond = m.groups()
            if d in ("ifdef", "ifndef", "if"):
                stack.append([positive(cond, d), False])
            elif d == "elif":
                stack[-1] = [positive(cond, "if"), True]
            elif d == "else":
                stack[-1] = [set(), True]
            elif d == "endif" and stack:
                stack.pop()
            continue
        active = set().union(*(f[0] for f in stack)) if stack else set()
        out.append((lineno, line, active))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default="/opt/libxml2-2.15.4")
    ap.add_argument("--json")
    ap.add_argument("--md")
    a = ap.parse_args()

    files = sorted({f for p in TEST_SOURCES for f in glob.glob(os.path.join(a.src, p))})
    lines_by_file, opt_lines = {}, {o: 0 for o in MACRO}
    pair_lines = {f"{x} × {y}": 0 for x, y in itertools.combinations(MACRO, 2)}
    pair_files = {k: set() for k in pair_lines}
    groups = []
    for f in files:
        rel = os.path.relpath(f, a.src)
        scanned = scan(f)
        lines_by_file[rel] = len(scanned)
        for lineno, line, active in scanned:
            opts = {REV[m] for m in active if m in REV}
            for o in opts:
                opt_lines[o] += 1
            for x, y in itertools.combinations(MACRO, 2):
                if x in opts and y in opts:
                    pair_lines[f"{x} × {y}"] += 1
                    pair_files[f"{x} × {y}"].add(rel)
        if rel == "runtest.c":
            in_table = False
            for lineno, line, active in scanned:
                if "testDescriptions[]" in line:
                    in_table = True
                elif in_table and line.strip().startswith("{ NULL"):
                    break
                elif in_table:
                    m = re.match(r'\s*\{\s*"([^"]+)"', line)
                    if m:
                        groups.append({"group": m.group(1), "line": lineno,
                                       "guards": sorted(active),
                                       "model_options": sorted(REV[x] for x in active if x in REV)})

    pair_groups = {k: [g["group"] for g in groups if set(k.split(" × ")) <= set(g["model_options"])]
                   for k in pair_lines}
    data = {"source": a.src, "files": lines_by_file, "option_lines": opt_lines,
            "pairs": {k: {"lines": pair_lines[k], "files": sorted(pair_files[k]),
                          "runtest_groups": pair_groups[k]} for k in pair_lines},
            "runtest_groups": groups}
    if a.json:
        json.dump(data, open(a.json, "w"), indent=1)
    if a.md:
        with open(a.md, "w") as f:
            f.write("# Which existing libxml2 tests depend on which option\n\n")
            f.write("Generated by `scripts/map_features.py` from the libxml2 2.15.4 test sources that "
                    "`make check` runs. A line counts for an option when it is compiled only if the "
                    "option's `LIBXML_*_ENABLED` macro is defined (`#ifdef` / `#if defined(...)` "
                    "nesting). This is a proxy, like SQLite's `ifcapable` map: an unguarded test can "
                    "still exercise an option.\n\n")
            f.write("## Lines of test code guarded by each option\n\n| Option | Macro | Guarded lines |\n|---|---|--:|\n")
            for o in MACRO:
                f.write(f"| {o} | `{MACRO[o]}` | {opt_lines[o]:,} |\n")
            f.write("\n## Option pairs: test code guarded by both\n\n"
                    "| Pair | Guarded lines | Files | runtest groups |\n|---|--:|---|---|\n")
            for k in pair_lines:
                g = pair_groups[k]
                f.write(f"| {k} | {pair_lines[k]:,} | {', '.join(sorted(pair_files[k])) or '–'} | "
                        f"{len(g)}{' (' + '; '.join(g) + ')' if g else ''} |\n")
            none = [k for k in pair_lines if pair_lines[k] == 0]
            f.write(f"\n**{len(none)} of {len(pair_lines)} pairs** are never guarded together: "
                    f"{', '.join(none) or 'none'}.\n")
            f.write("\n## runtest.c test groups and their guards\n\n| Group | Guards (all macros) | Model options |\n|---|---|---|\n")
            for g in groups:
                f.write(f"| {g['group']} | {', '.join('`'+x+'`' for x in g['guards']) or '–'} | "
                        f"{', '.join(g['model_options']) or '–'} |\n")
    for k, v in pair_lines.items():
        print(f"{k:22s} lines={v:6d} runtest_groups={len(pair_groups[k])}")


if __name__ == "__main__":
    main()
