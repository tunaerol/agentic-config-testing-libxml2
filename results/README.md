# results/

| Path | What it is |
|---|---|
| `coverage_table.md` | Per-configuration table: build, option check, every test program, coverage |
| `array_comparison.md` | 2-way vs. 3-way: cost, tuples covered, union coverage, which failures each exposes |
| `runs/<config>/` | One run of `scripts/run_config.py`: `summary.json`, `build.log`, `tests.log`, `features.txt`, `coverage/summary.json` |
| `generated/coverage_ab.md` | Generated tests: result per file and configuration, coverage before/after |
| `generated/<config>/` | One run of `scripts/run_generated.py`: `summary.json` (incl. the new lines per file), `gentests.log` |

`<config>` is `default` (configure defaults), `2w-NN` (row NN of `configs/libxml2-2way.csv`) or
`3w-NN` (row NN of `configs/libxml2-3way.csv`). All runs: 8 December 2026, Docker image from the
`Dockerfile` in this repository, Linux x86_64.
