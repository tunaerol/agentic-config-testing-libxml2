# tests/existing/

| File | What it is |
|---|---|
| `feature-map.md` | Which option macros guard which lines of libxml2's test sources, per option and per option pair, and the guards of every `runtest` test group |
| `feature-map.json` | The same data, machine-readable |

Made by `scripts/map_features.py` (libxml2's analogue of the SQLite study's `ifcapable` map).
Result: **14 of the 15 option pairs** are never guarded together in any test source; only
XPATH × VALID is (the `xml:id` group in runtest.c and the runxmlconf program). This is the gap list the
generated tests start from. A guard is a proxy: an unguarded test can still exercise a pair.
