#!/usr/bin/env python3
"""Build libxml2 for one covering-array row, verify the effective options,
run libxml2's own test programs, and collect coverage of the library sources.

Usage (inside the container):
  python3 scripts/run_config.py --csv configs/libxml2-2way.csv --row 1
  python3 scripts/run_config.py --csv configs/libxml2-3way.csv --all
  python3 scripts/run_config.py --default          # configure defaults, no --with/--without flags

Paths (override with flags):
  --csv      configs/libxml2-2way.csv      covering array (comment lines start with '#')
  --model    models/libxml2-options.json   option value -> configure flag, feature name
  --src      /opt/libxml2-2.15.4           pinned libxml2 source (inside the Docker image)
  --work     ~/ens491-work                 builds and test runs (container filesystem, not the bind mount)
  --results  results/runs                  one folder per configuration, copied into the repo

The test programs are exactly the ones libxml2's own `make check` runs (Makefile.am,
check-local, and fuzz/check-local), but each one is run and recorded separately so that a
failure in one does not hide the others. Every stage has its own status in summary.json.
"""
import argparse, csv, datetime, glob, json, os, platform, re, shutil, subprocess, sys, time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFLAGS = "-O0 -g --coverage -fprofile-update=atomic"
SUSPICIOUS_HITS_THRESHOLD = 10**11

# (name, command, condition on 'compiled with' features or None). Same order as check-local.
STEPS = [
    ("runtest",      ["./runtest"], None),
    ("testrecurse",  ["./testrecurse"], None),
    ("testapi",      ["./testapi"], None),
    ("testcatalog",  ["./testcatalog"], None),
    ("testchar",     ["./testchar"], None),
    ("testdict",     ["./testdict"], None),
    ("testparser",   ["./testparser"], None),
    ("testModule",   ["./testModule"], None),
    ("runxmlconf",   ["./runxmlconf", "-d", "{src}/xmlconf"], None),
    ("runsuite",     ["./runsuite"], None),
    ("scripts",      ["sh", "test/scripts/test.sh", "./xmllint"], {"Output", "Debug"}),
    ("catalogs",     ["sh", "test/catalogs/test.sh", "./xmlcatalog"], {"Output", "Catalog"}),
    ("catalogs-sgml", ["sh", "test/catalogs/test_sgml.sh", "./xmlcatalog"], {"Output", "Catalog"}),
    ("fuzz",         ["make", "-C", "fuzz", "check"], None),
]
COUNT_RE = re.compile(r"^Total (\d+) tests, (no|\d+) errors?", re.M)


def sh(cmd, cwd, log, timeout=None):
    with open(log, "a") as f:
        f.write(f"\n$ {' '.join(cmd)}\n")
        f.flush()
        try:
            return subprocess.run(cmd, cwd=cwd, stdout=f, stderr=subprocess.STDOUT, timeout=timeout).returncode
        except subprocess.TimeoutExpired:
            f.write("TIMEOUT\n")
            return 124


def read_csv(path):
    lines = [l for l in open(path) if l.strip() and not l.lstrip().startswith("#")]
    rows = list(csv.reader(lines))
    return rows[0], rows[1:]


def prefix_for(csv_path):
    m = re.search(r"(\d)way", os.path.basename(csv_path))
    return f"{m.group(1)}w" if m else "row"


def features(build):
    out = subprocess.run(["./xmllint", "--version"], cwd=build, capture_output=True, text=True)
    m = re.search(r"compiled with:(.*)", out.stdout + out.stderr)
    return m.group(1).split() if m else []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", default=os.path.join(REPO, "configs/libxml2-2way.csv"))
    ap.add_argument("--model", default=os.path.join(REPO, "models/libxml2-options.json"))
    ap.add_argument("--src", default="/opt/libxml2-2.15.4")
    ap.add_argument("--work", default=os.path.expanduser("~/ens491-work"))
    ap.add_argument("--results", default=os.path.join(REPO, "results/runs"))
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    ap.add_argument("--keep-going", action="store_true", default=True)
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--row", type=int, help="1-based row number of --csv")
    g.add_argument("--all", action="store_true")
    g.add_argument("--default", action="store_true", help="baseline: configure defaults, no option flags")
    a = ap.parse_args()

    model = json.load(open(a.model))["options"]
    if a.default:
        run_one(a, model, None, None, "default")
        return
    header, rows = read_csv(a.csv)
    unknown = [h for h in header if h not in model]
    if unknown:
        sys.exit(f"error: no model entry for {unknown}")
    pre = prefix_for(a.csv)
    todo = range(1, len(rows) + 1) if a.all else [a.row]
    for n in todo:
        run_one(a, model, header, rows[n - 1], f"{pre}-{n:02d}", n)


def run_one(a, model, header, row, name, n=0):
    if header is None:   # default build: report what configure chose
        cfg = {k: v["default"] for k, v in model.items()}
        flags = []
    else:
        cfg = dict(zip(header, row))
        flags = [f for opt in header for f in model[opt][cfg[opt]]]
    res = os.path.join(a.results, name)
    shutil.rmtree(res, ignore_errors=True); os.makedirs(res)
    build = os.path.join(a.work, "builds", name)
    shutil.rmtree(build, ignore_errors=True); os.makedirs(build)
    log_build = os.path.join(res, "build.log")
    summary = {
        "configuration": name, "array": None if header is None else os.path.relpath(a.csv, REPO),
        "row": n, "values": cfg, "configure_flags": flags, "libxml2_source": a.src,
        "started": datetime.datetime.now().isoformat(timespec="seconds"),
        "machine": f"{platform.system()} {platform.machine()}",
        "build": {}, "effective_options": {}, "tests": {}, "coverage": {},
    }
    print(f"[{name}] {cfg}", flush=True)

    # 1. build library, xmllint and every check program
    t = time.time()
    rc = sh([os.path.join(a.src, "configure"), "--without-python", *flags,
             f"CFLAGS={CFLAGS}", "LDFLAGS=--coverage"], build, log_build)
    if rc == 0:
        rc = sh(["make", f"-j{a.jobs}"], build, log_build)
    if rc == 0:
        progs = [s[1][0][2:] for s in STEPS if s[1][0].startswith("./")]
        rc = sh(["make", f"-j{a.jobs}", *progs, "testdso.la"], build, log_build)
    summary["build"] = {"cflags": CFLAGS, "exit_code": rc, "seconds": round(time.time() - t),
                        "status": "ok" if rc == 0 else "failed"}
    if rc != 0:
        return finish(summary, res, "build failed")

    # 2. effective options: the feature list printed by the xmllint that was just built
    feats = features(build)
    open(os.path.join(res, "features.txt"), "w").write("\n".join(feats) + "\n")
    summary["effective_options"]["compiled_with"] = feats
    mism = []
    for opt, want in cfg.items():
        have = model[opt]["feature"] in feats
        summary["effective_options"][opt] = {"requested": want, "present": have}
        if (want == "on") != have:
            mism.append(opt)
    summary["effective_options"]["status"] = "ok" if not mism else "mismatch: " + ", ".join(mism)
    for f in glob.glob(os.path.join(build, "**", "*.gcda"), recursive=True):
        os.remove(f)   # the probe wrote counters; start the tests from zero
    if mism:
        return finish(summary, res, "effective options differ from the requested row")

    # 3. libxml2's own tests. test/ and result/ are copied (not linked) into the build
    #    directory: test/scripts/test.sh writes a new result file when one is missing.
    for d in ("test", "result"):
        shutil.copytree(os.path.join(a.src, d), os.path.join(build, d), symlinks=True)
    test_log = os.path.join(res, "tests.log")
    open(test_log, "w").close()
    steps, t0 = {}, time.time()
    for sname, cmd, need in STEPS:
        if need and not need <= set(feats):
            steps[sname] = {"status": "not built (needs " + ", ".join(sorted(need)) + ")"}
            continue
        cmd = [c.format(src=a.src) for c in cmd]
        with open(test_log, "a") as f:
            f.write(f"\n===== {sname}: {' '.join(cmd)}\n")
        before = os.path.getsize(test_log)
        t = time.time()
        rc = sh(cmd, build, test_log, timeout=1800)
        text = open(test_log, errors="replace").read()[before:]
        m = COUNT_RE.findall(text)
        steps[sname] = {"exit_code": rc, "seconds": round(time.time() - t),
                        "status": "passed" if rc == 0 else "failed"}
        if m:
            steps[sname]["tests"] = sum(int(x[0]) for x in m)
            steps[sname]["errors"] = sum(0 if x[1] == "no" else int(x[1]) for x in m)
    ran = [s for s in steps.values() if "exit_code" in s]
    summary["tests"] = {
        "seconds": round(time.time() - t0), "steps": steps,
        "programs_run": len(ran), "programs_failed": sum(s["status"] == "failed" for s in ran),
        "programs_not_built": len(steps) - len(ran),
        "counted_tests": sum(s.get("tests", 0) for s in ran),
        "counted_errors": sum(s.get("errors", 0) for s in ran),
        "failed_programs": [k for k, s in steps.items() if s.get("status") == "failed"],
        "note": "counted_tests sums the 'Total N tests' lines of runtest, testrecurse, runxmlconf and runsuite; "
                "the other programs report only an exit code",
    }

    # 4. coverage of the library's own .c files (top level of the source tree), counters of
    #    the shared-library objects. Same boundary for every configuration.
    cov = os.path.join(res, "coverage"); os.makedirs(cov)
    gcda = sorted(glob.glob(os.path.join(build, ".libs", "libxml2_la-*.gcda")))
    full = os.path.join(a.work, "coverage", f"{name}.json")
    os.makedirs(os.path.dirname(full), exist_ok=True)
    r = subprocess.run(["gcovr", "--root", a.src, "--object-directory", build,
                        "--filter", re.escape(a.src.rstrip("/")) + r"/[^/]+\.c$",
                        "--gcov-suspicious-hits-threshold", str(SUSPICIOUS_HITS_THRESHOLD),
                        "--json-summary", os.path.join(cov, "summary.json"), "--json", full,
                        "--print-summary", *gcda], capture_output=True, text=True, cwd=build)
    open(os.path.join(cov, "gcovr.log"), "w").write(r.stdout + r.stderr)
    if r.returncode == 0 and os.path.exists(os.path.join(cov, "summary.json")):
        s = json.load(open(os.path.join(cov, "summary.json")))
        summary["coverage"] = {"status": "ok", "tool": "gcovr 8.3", "files": "libxml2 library sources (*.c at top level)",
                               "full_report": full,
                               **{k: s.get(k) for k in ("line_percent", "line_covered", "line_total",
                                                        "function_percent", "function_covered", "function_total",
                                                        "branch_percent", "branch_covered", "branch_total")}}
    else:
        summary["coverage"] = {"status": "failed", "error": (r.stderr or r.stdout)[-800:]}
    return finish(summary, res, "done")


def finish(summary, res, msg):
    summary["finished"] = datetime.datetime.now().isoformat(timespec="seconds")
    summary["result"] = msg
    json.dump(summary, open(os.path.join(res, "summary.json"), "w"), indent=2)
    t, c = summary["tests"], summary["coverage"]
    print(f"  -> {msg}: build={summary['build'].get('status')} options={summary['effective_options'].get('status')} "
          f"programs failed={t.get('programs_failed')} tests={t.get('counted_errors')}/{t.get('counted_tests')} "
          f"lines={c.get('line_percent')}%", flush=True)


if __name__ == "__main__":
    main()
