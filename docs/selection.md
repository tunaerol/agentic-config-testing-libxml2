# Why libxml2, and why these six options

## Why libxml2 as the second system

| Criterion | SQLite (first study) | libxml2 |
|---|---|---|
| Configurable at build time | yes (`-DSQLITE_...`) | yes (about 30 `configure --with/--without` switches) |
| Own test suite, runnable in Docker | yes, 25–40 min per configuration | yes, about 30 s per configuration |
| Line coverage of the default build | about 96% | **65.7%** |
| Can prove an option took effect | `PRAGMA compile_options` | `xmllint --version` ("compiled with: ...") |
| Option-dependent tests | `ifcapable` | `#ifdef LIBXML_*_ENABLED` |

The short test time made a 12-row 3-way array affordable (19 configurations in about 10 minutes), and
the lower coverage leaves room for generated tests to add something measurable.

Version: **2.15.4**, the newest release when the study was set up (tag `v2.15.4`, commit `96498992`,
from the GitHub mirror of GNOME/libxml2).

## Why these six options

Selected from the `configure` switches that (a) change library code, not just tools or docs, (b) have
tests of their own in `make check`, (c) can be verified in `xmllint --version`, and (d) do not force each
other on or off (so the covering arrays need no constraints):

- **XPATH, HTML, SCHEMAS, VALID**: large modules (xpath.c, HTMLparser.c/HTMLtree.c, xmlschemas.c +
  relaxng.c, valid.c), all on by default, each with its own groups in `runtest`.
- **ZLIB**: the only one off by default; reaches the I/O layer (`xmlIO.c`), a different part of the library.
- **THREADS**: changes global state handling (`threads.c`, `globals.c`), and has its own test group.

Left out on purpose: `READER`, `WRITER`, `C14N`, `XPTR`, `RELAXNG`, `SCHEMATRON` (configure forces them
from or onto the chosen options, which would need constraints; a bigger model with constraints is the
next step, as in the SQLite study), `PYTHON`, `DOCS`, `HISTORY`/`READLINE` (tools, not library),
`ICU`/`ICONV` (depend on system libraries), `HTTP` (removed in 2.15, ABI stub only).
