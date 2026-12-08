#!/usr/bin/env python3
"""Run the LLM-generated tests (tests/generated/gen_*.c) on configurations that
scripts/run_config.py has already built and tested, and measure coverage before/after.

"Before" is the coverage report run_config.py wrote after libxml2's own tests.
"After" is measured on the same counters once the generated tests have also run,
so the difference is what the generated tests add on top of the native suite.
Run each configuration once only: a second run would add to the counters again
(the "after" numbers would stay correct, but "before" would no longer be untouched).

Usage (inside the container, after run_config.py):
  python3 scripts/run_generated.py --configs default 2w-01 2w-02 ...
  python3 scripts/run_generated.py --all
Writes results/generated/<config>/summary.json and prints one line per configuration.
"""
import argparse, glob, json, os, re, shutil, subprocess, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(REPO, "tests", "generated")
RESULT_RE = re.compile(r"^RESULT (\S+) checks=(\d+) failures=(\d+) skipped=(\d+)$", re.M)


def covered_lines(report):
    """{file: set(line numbers with count > 0)} from a gcovr --json report."""
    out = {}
    for f in json.load(open(report))["files"]:
        out[f["file"]] = {l["line_number"] for l in f["lines"] if l["count"] > 0}
    return out


def gcovr(src, build, out_json, out_summary):
    gcda = sorted(glob.glob(os.path.join(build, ".libs", "libxml2_la-*.gcda")))
    subprocess.run(["gcovr", "--root", src, "--object-directory", build,
                    "--filter", re.escape(src.rstrip("/")) + r"/[^/]+\.c$",
                    "--gcov-suspicious-hits-threshold", str(10**11),
                    "--json", out_json, "--json-summary", out_summary, *gcda],
                   cwd=build, check=True, capture_output=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default="/opt/libxml2-2.15.4")
    ap.add_argument("--work", default=os.path.expanduser("~/ens491-work"))
    ap.add_argument("--results", default=os.path.join(REPO, "results", "generated"))
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--configs", nargs="+")
    g.add_argument("--all", action="store_true")
    a = ap.parse_args()
    names = a.configs or sorted(os.path.basename(p) for p in glob.glob(os.path.join(a.work, "builds", "*")))
    tests = sorted(glob.glob(os.path.join(GEN, "gen_*.c")))

    for name in names:
        build = os.path.join(a.work, "builds", name)
        before_json = os.path.join(a.work, "coverage", f"{name}.json")
        res = os.path.join(a.results, name)
        shutil.rmtree(res, ignore_errors=True); os.makedirs(res)
        feats = open(os.path.join(REPO, "results", "runs", name, "features.txt")).read().split()
        log = open(os.path.join(res, "gentests.log"), "w")
        per_test = {}
        bindir = tempfile.mkdtemp(prefix=f"gen-{name}-")
        for t in tests:
            tname = os.path.basename(t)[:-2]
            exe = os.path.join(bindir, tname)
            cc = ["gcc", "-O0", "-g", "-I", os.path.join(build, "include"), "-I", os.path.join(a.src, "include"),
                  "-I", GEN, t, "-o", exe, "-L", os.path.join(build, ".libs"), "-lxml2", "-lpthread", "--coverage"]
            if "Zlib" in feats:
                cc.append("-lz")
            r = subprocess.run(cc, capture_output=True, text=True)
            log.write(f"\n===== {tname}\n$ {' '.join(cc)}\n{r.stdout}{r.stderr}")
            if r.returncode != 0:
                per_test[tname] = {"status": "compile error"}
                continue
            rundir = tempfile.mkdtemp(prefix=f"run-{name}-{tname}-")
            env = dict(os.environ, LD_LIBRARY_PATH=os.path.join(build, ".libs"))
            r = subprocess.run([exe], cwd=rundir, env=env, capture_output=True, text=True, timeout=600)
            log.write(r.stdout + r.stderr + f"(exit {r.returncode})\n")
            m = RESULT_RE.search(r.stdout)
            if not m:
                per_test[tname] = {"status": f"no RESULT line (exit {r.returncode})"}
                continue
            checks, fails, skipped = map(int, m.groups()[1:])
            per_test[tname] = {"checks": checks, "failures": fails, "skipped": skipped,
                               "failed_checks": re.findall(r"^FAIL (\S+)", r.stdout, re.M),
                               "status": "skipped" if checks == 0 else ("failed" if fails else "passed")}
            shutil.rmtree(rundir, ignore_errors=True)
        log.close()
        shutil.rmtree(bindir, ignore_errors=True)

        after_json = os.path.join(a.work, "coverage", f"{name}-after.json")
        after_sum = os.path.join(res, "after-summary.json")
        gcovr(a.src, build, after_json, after_sum)
        before_sum = json.load(open(os.path.join(REPO, "results", "runs", name, "coverage", "summary.json")))
        shutil.copy(os.path.join(REPO, "results", "runs", name, "coverage", "summary.json"),
                    os.path.join(res, "before-summary.json"))
        b, af = covered_lines(before_json), covered_lines(after_json)
        new = {f: sorted(af.get(f, set()) - b.get(f, set())) for f in af}
        new = {f: v for f, v in new.items() if v}
        lost = sum(len(b.get(f, set()) - af.get(f, set())) for f in b)
        s_after = json.load(open(after_sum))
        summary = {
            "configuration": name, "tests": per_test,
            "before": {k: before_sum[k] for k in ("line_covered", "line_total", "function_covered",
                                                  "branch_covered", "branch_total")},
            "after": {k: s_after[k] for k in ("line_covered", "line_total", "function_covered",
                                               "branch_covered", "branch_total")},
            "new_lines_by_file": new, "new_lines": sum(len(v) for v in new.values()),
            "lines_lost_sanity_check": lost,
        }
        json.dump(summary, open(os.path.join(res, "summary.json"), "w"), indent=1)
        st = {k: v["status"] for k, v in per_test.items()}
        print(f"[{name}] new lines={summary['new_lines']} "
              f"passed={sum(x == 'passed' for x in st.values())} failed={[k for k, x in st.items() if x == 'failed']} "
              f"other={[k + ':' + x for k, x in st.items() if x not in ('passed', 'failed', 'skipped')]}", flush=True)


if __name__ == "__main__":
    main()
