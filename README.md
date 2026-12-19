# big5gb-converter (C)

[![C11](https://img.shields.io/badge/C-C11-blue.svg)](https://en.wikipedia.org/wiki/C11_(C_standard_revision))

Convert Chinese text files between **Big5** and **GB2312** encodings using the
classic Firebird BBS mapping tables.

A Python implementation with the same CLI and behaviour lives in the sibling
[`big2gb-python`](https://github.com/galileochina/big2gb-python) project.

## Features

- Bidirectional conversion: Big5 → GB2312 and GB2312 → Big5.
- Recursive directory conversion; file and directory inputs both supported.
- Streaming conversion of large files (40 KiB chunks) with correct handling
  of double-byte codes split across a chunk boundary.
- Binary-file detection: binary files are copied byte-for-byte by default
  (`--convert-binary` overrides this).
- Timestamped log file (`convert.log` by default).
- No external dependencies — only POSIX C and the standard library.
- Mapping tables auto-discovered in `./etc`, `$BIG5GB_TABLE_DIR`, or
  `--table-dir`.

## Build

```bash
make                 # produces ./convert
make test            # run integration tests
make install         # optional: install to /usr/local
```

Requires a C11 compiler (`cc`, `gcc`, or `clang`). Override the toolchain with
`CC=clang make`, and the install location with `PREFIX=~/.local make install`.

The `tests/fixtures/` archives are a real Firebird BBS site archived twice,
once in Big5 and once in GB2312. The test suite converts a file from the Big5
archive and asserts it matches the corresponding file in the GB archive byte
for byte.

## Usage

```
convert [OPTIONS] source destination
```

| Option | Meaning |
|---|---|
| `-d`, `--direction` | `big5-to-gb` (default) or `gb-to-big5` |
| `-t`, `--table-dir` | Directory containing `b2g_table` and `g2b_table` |
| `-l`, `--log` | Log file path (default `convert.log`) |
| `--convert-binary` | Convert files detected as binary too |
| `-f`, `--force` | Overwrite destination files |
| `-q`, `--quiet` | Don't echo log lines to the console |
| `-V`, `--version` | Print version and exit |
| `-h`, `--help` | Show help and exit |

Examples:

```bash
# Convert a whole Big5 tree into GB2312
./convert -d big5-to-gb ./big5_site ./gb_site

# Convert a single file back to Big5, with explicit tables
./convert -d gb-to-big5 -t ./etc in.txt out.txt

# Use an environment variable instead of --table-dir
BIG5GB_TABLE_DIR=/usr/local/share/big5gb-converter/etc ./convert src dst
```

## Project layout

```
big2gb-c/
├── Makefile
├── src/
│   ├── convert.h     # shared types and prototypes
│   ├── main.c        # entry point
│   ├── cli.c         # argument parsing
│   ├── tables.c      # table loading and discovery
│   ├── codec.c       # byte-level Big5 <-> GB2312 conversion
│   └── fsops.c       # logging, text detection, streaming, recursion
├── etc/
│   ├── b2g_table     # Big5 -> GB2312 pairs  (27946 bytes)
│   └── g2b_table     # GB2312 -> Big5 pairs  (15228 bytes)
└── tests/
    ├── fixtures/
    │   ├── FB30LiteBIG5.tar.gz   # BBS site snapshot in Big5
    │   └── FB30LiteGB.tar.gz     # same site in GB2312
    └── run_tests.sh
```

## How the conversion works

Both encodings are double-byte. The code keeps the original table-driven
algorithm: for each byte pair, compute an index into a lookup table and write
the two mapped bytes. Bytes that are not a valid pair are copied unchanged.
The tables are not a complete 1:1 mapping — some source codes share a target —
so a round-trip is not guaranteed for every possible byte pair.

## Compatibility with the Python version

Both sub-projects implement the same algorithm, CLI flags, log format, and
table files. `convert -d big5-to-gb in.txt out.txt` produces byte-identical
output to `python3 convert.py -d big5-to-gb in.txt out.txt`.

## License

GPL-2.0-or-later. See [LICENSE](LICENSE) for the full notice and the
attribution to the original Firebird/Pirate/Eagles BBS code.
