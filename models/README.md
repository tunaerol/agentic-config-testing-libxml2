# models/

| File | What it is |
|---|---|
| `libxml2-options.json` | The configuration model: 6 options, their `configure` flags for `on`/`off`, the feature name that proves the option was applied, and the configure default |
| `libxml2-acts.txt` | The same model in NIST ACTS input format |

## Model

| Option | `on` | `off` | Proof in `xmllint --version` | Default |
|---|---|---|---|---|
| `XPATH` | `--with-xpath` | `--without-xpath` | `XPath` | on |
| `HTML` | `--with-html` | `--without-html` | `HTML` | on |
| `SCHEMAS` | `--with-schemas` | `--without-schemas` | `Schemas` | on |
| `VALID` | `--with-valid` | `--without-valid` | `DTDValid` | on |
| `ZLIB` | `--with-zlib` | `--without-zlib` | `Zlib` | **off** |
| `THREADS` | `--with-threads` | `--without-threads` | `Threads` | on |

Every flag is given explicitly in both directions, so a row never depends on configure defaults.
`scripts/run_config.py` checks the `compiled with:` list of the freshly built `xmllint` after every
build. In all 19 runs every option was confirmed (`Options check = ok`).

## Constraints and hidden dependencies

No two options of this model exclude each other, so the arrays need no constraints. `configure.ac`
does tie them to options **outside** the model, silently (only a warning, or nothing):

| Setting | What configure does | Effect in this study |
|---|---|---|
| `--without-xpath` | also turns off **c14n, schematron and xptr** (XPointer) | XInclude stays on but loses XPointer, see finding F2 |
| `--without-schemas` | also turns off **relaxng** | Relax NG exists only in SCHEMAS rows |
| `--with-schemas` | forces **regexps** and **pattern** on | – (both are on by default) |

These are recorded per run in `results/runs/<config>/features.txt` (the full feature list).

## Why the arrays were not made with ACTS

The SQLite study used NIST ACTS. The NIST download site cannot be reached from the environment this
repository was built in, so `scripts/covering_array.py` generates the arrays (greedy with random restarts,
fixed seed, reproducible) and an independent check enumerates every pair and triple:

```
configs/libxml2-2way.csv: 6 rows, strength 2, 60/60 tuples covered
configs/libxml2-3way.csv: 12 rows, strength 3, 160/160 tuples covered
```

Both sizes are the known minimum for 6 binary options (6 rows for strength 2, 12 for strength 3), so ACTS
cannot produce smaller arrays. To regenerate with ACTS: `ACTS_JAR=... bash scripts/generate_acts.sh`, then
`--verify` the result. ACTS may pick different rows; the results in this repository belong to the arrays
in `configs/`.
