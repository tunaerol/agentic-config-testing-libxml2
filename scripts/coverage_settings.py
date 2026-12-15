#!/usr/bin/env python3
"""Coverage of libxml2 under the four test settings asked for by the advisor.

  1) existing (native) test suite, default configuration
  2) existing suite + generated tests, default configuration
  3) existing suite on every configuration of the 2-way / 3-way covering array
  4) existing suite + generated tests on every configuration of the 2-way / 3-way array

For settings 3 and 4 the coverage of an array is the union over its rows: a line
(branch, function) counts as covered if any configuration of the array executed it,
and the total is every line (branch, function) compiled into at least one of them.

Reads the full gcovr reports kept in the work directory:
  <work>/coverage/<config>.json        native suite only  (run_config.py)
  <work>/coverage/<config>-after.json  native + generated (run_generated.py)

Usage: python3 scripts/coverage_settings.py [--work DIR]
Writes results/coverage_settings.md and results/coverage_settings.json.
"""
import argparse, glob, json, os, statistics

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap = argparse.ArgumentParser()
ap.add_argument("--work", default=os.path.expanduser("~/ens491-work"))
a = ap.parse_args()
COV = os.path.join(a.work, "coverage")


def load(name):
    """Return {kind: {key: hit_count}} for lines, branches and functions."""
    rep = json.load(open(os.path.join(COV, name + ".json")))
    out = {"line": {}, "branch": {}, "function": {}}
    for f in rep["files"]:
        fn = f["file"]
        for l in f["lines"]:
            k = (fn, l["line_number"])
            out["line"][k] = max(out["line"].get(k, 0), l["count"])
            for i, b in enumerate(l["branches"]):
                kb = k + (i,)
                out["branch"][kb] = max(out["branch"].get(kb, 0), b["count"])
        for x in f["functions"]:
            k = (fn, x["demangled_name"])
            out["function"][k] = max(out["function"].get(k, 0), x["execution_count"])
    return out


def union(names):
    u = {"line": {}, "branch": {}, "function": {}}
    for n in names:
        r = load(n)
        for kind in u:
            for k, v in r[kind].items():
                u[kind][k] = max(u[kind].get(k, 0), v)
    return u


def stats(r):
    return {kind: {"covered": sum(1 for v in d.values() if v > 0), "total": len(d)} for kind, d in r.items()}


def pct(s):
    return 100.0 * s["covered"] / s["total"] if s["total"] else 0.0


rows2 = sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(COV, "2w-[0-9][0-9].json")))
rows3 = sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(COV, "3w-[0-9][0-9].json")))
assert len(rows2) == 6 and len(rows3) == 12, (rows2, rows3)

settings = [
    ("1", "Existing tests", "default (1 config)", ["default"]),
    ("2", "Existing + generated tests", "default (1 config)", ["default-after"]),
    ("3a", "Existing tests", "2-way array (6 configs)", rows2),
    ("3b", "Existing tests", "3-way array (12 configs)", rows3),
    ("4a", "Existing + generated tests", "2-way array (6 configs)", [r + "-after" for r in rows2]),
    ("4b", "Existing + generated tests", "3-way array (12 configs)", [r + "-after" for r in rows3]),
]

result, unions = [], {}
for sid, tests, configs, names in settings:
    u = union(names)
    unions[sid] = u
    per = [stats(load(n)) for n in names] if len(names) > 1 else None
    result.append(dict(setting=sid, tests=tests, configurations=configs, reports=names,
                       union=stats(u),
                       per_config=None if per is None else {
                           kind: {"min": min(pct(p[kind]) for p in per),
                                  "mean": statistics.mean(pct(p[kind]) for p in per),
                                  "max": max(pct(p[kind]) for p in per)} for kind in ("line", "branch", "function")}))

# Common denominator: everything compiled into any of the 19 builds, so all six rows
# can be compared on the same scale.
common = {kind: set() for kind in ("line", "branch", "function")}
for u in unions.values():
    for kind in common:
        common[kind] |= set(u[kind])
for r in result:
    u = unions[r["setting"]]
    r["common"] = {kind: {"covered": sum(1 for k, v in u[kind].items() if v > 0), "total": len(common[kind])}
                   for kind in common}

json.dump(result, open(os.path.join(REPO, "results", "coverage_settings.json"), "w"), indent=2)

K = ("line", "branch", "function")
o = []
o.append("# Coverage under the four test settings\n")
o.append("libxml2 2.15.4, library sources (`*.c` at the top level), gcovr 8.3. "
         "\"Existing tests\" are the 14 `make check` steps; \"generated tests\" are the AI-written "
         "programs in `tests/generated/` (all rounds). For an array, a line, branch or function is covered if "
         "**any** of its configurations executed it, and the total is everything compiled into at least one of them. "
         "Produced by `scripts/coverage_settings.py`.\n")
o.append("## Main table\n")
o.append("| # | Tests | Configurations | Line coverage | Branch coverage | Function coverage |")
o.append("|---|---|---|---|---|---|")
for r in result:
    cells = [f"**{pct(r['union'][k]):.1f}%** ({r['union'][k]['covered']:,} / {r['union'][k]['total']:,})" for k in K]
    o.append(f"| {r['setting']} | {r['tests']} | {r['configurations']} | " + " | ".join(cells) + " |")
o.append("")
o.append("## Same numbers on one common denominator\n")
o.append(f"The totals above differ a little because each setting compiles a different set of code. "
         f"Here every row is divided by everything compiled into any of the 19 builds "
         f"({len(common['line']):,} lines, {len(common['branch']):,} branches, {len(common['function']):,} functions), "
         f"so the rows can be compared directly.\n")
o.append("| # | Tests | Configurations | Line | Branch | Function |")
o.append("|---|---|---|---|---|---|")
for r in result:
    o.append(f"| {r['setting']} | {r['tests']} | {r['configurations']} | " +
             " | ".join(f"{pct(r['common'][k]):.1f}%" for k in K) + " |")
o.append("")
o.append("## Single configurations inside each array\n")
o.append("Coverage of one configuration at a time (min / mean / max over the rows of the array). "
         "Turning options off removes code, so a single configuration reaches less than the default build.\n")
o.append("| # | Tests | Configurations | Line min / mean / max | Branch min / mean / max | Function min / mean / max |")
o.append("|---|---|---|---|---|---|")
for r in result:
    if r["per_config"]:
        o.append(f"| {r['setting']} | {r['tests']} | {r['configurations']} | " +
                 " | ".join("{min:.1f} / {mean:.1f} / {max:.1f}".format(**r["per_config"][k]) for k in K) + " |")
o.append("")


def gain(x, y, k):
    return result_by[y]["common"][k]["covered"] - result_by[x]["common"][k]["covered"]


result_by = {r["setting"]: r for r in result}
o.append("## What each step adds (covered items)\n")
o.append("| Step | Lines | Branches | Functions |")
o.append("|---|---|---|---|")
for lbl, x, y in [("Generated tests, default build (1 → 2)", "1", "2"),
                  ("2-way array instead of default, existing tests (1 → 3a)", "1", "3a"),
                  ("3-way array instead of default, existing tests (1 → 3b)", "1", "3b"),
                  ("3-way instead of 2-way, existing tests (3a → 3b)", "3a", "3b"),
                  ("Generated tests on the 2-way array (3a → 4a)", "3a", "4a"),
                  ("Generated tests on the 3-way array (3b → 4b)", "3b", "4b"),
                  ("3-way instead of 2-way, all tests (4a → 4b)", "4a", "4b"),
                  ("Everything vs. setting 1 (1 → 4b)", "1", "4b")]:
    o.append(f"| {lbl} | " + " | ".join(f"{gain(x, y, k):+,}" for k in K) + " |")
o.append("")
# Effect of each later round, if the reports from before it were kept
# (<config>-r12.json before round 3, <config>-r123.json before round 4)
rounds = [("r12", "r123", "3 (option-interaction tests)", "1–2", "1–3"),
          ("r123", None, "4 (coverage-directed, second pass)", "1–3", "1–4")]
for before, after, title, lb, la in rounds:
    if not os.path.exists(os.path.join(COV, f"default-{before}.json")):
        continue
    if after and not os.path.exists(os.path.join(COV, f"default-{after}.json")):
        continue
    o.append(f"## What round {title} adds\n")
    o.append(f"Same union, with the generated tests of rounds {lb} and of rounds {la} "
             f"(reports kept between the runs).\n")
    o.append(f"| # | Configurations | Lines, {lb} → {la} | Branches, {lb} → {la} | Functions, {lb} → {la} |")
    o.append("|---|---|---|---|---|")
    for sid, configs, names in [("2", "default (1 config)", ["default"]),
                                ("4a", "2-way array (6 configs)", rows2),
                                ("4b", "3-way array (12 configs)", rows3)]:
        old = stats(union([n + "-" + before for n in names]))
        new = stats(union([n + "-" + after for n in names])) if after else result_by[sid]["union"]
        o.append(f"| {sid} | {configs} | " + " | ".join(
            f"{pct(old[k]):.1f}% → **{pct(new[k]):.1f}%** ({new[k]['covered'] - old[k]['covered']:+,})" for k in K) + " |")
    o.append("")
o.append("## Notes\n")
o.append("- Branch keys are (file, line, branch index on that line). Function keys are (file, function name).\n"
         "- The native-suite numbers come from the second native run of each configuration (the one the "
         "generated tests were added to); run-to-run variation is at most 5 lines per configuration "
         "(see `docs/method.md`).\n"
         "- Configurations with an option turned off compile less code, so the union over an array has a "
         "slightly larger total than the default build alone.\n"
         "- The few lines the arrays reach beyond the default build are mostly in `xmlIO.c` and the parser "
         "input code (compressed input, ZLIB is off by default) and in `threads.c` / `globals.c` (the "
         "THREADS-off code paths). The 2-way vs. 3-way difference (+5 lines, +2 with all tests) is within the "
         "run-to-run variation, so on coverage the two arrays are equal; the 3-way array's advantage is the "
         "extra failure it exposes (README section 4, finding 3).\n")
open(os.path.join(REPO, "results", "coverage_settings.md"), "w").write("\n".join(o))
print("\n".join(o))
