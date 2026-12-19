#!/bin/sh
# Integration tests for the C converter.
# SPDX-License-Identifier: GPL-2.0-or-later
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN="$ROOT/convert"
TMP="$ROOT/tests/tmp"

rm -rf "$TMP"
mkdir -p "$TMP"

pass=0
fail=0
check() {
    name=$1
    if [ "$2" = "0" ]; then
        printf 'ok   %s\n' "$name"
        pass=$((pass + 1))
    else
        printf 'FAIL %s\n' "$name"
        fail=$((fail + 1))
    fi
}

# Known mapping: Big5 A4A4 <-> GB D6D0 ("中")
printf 'abc\244\244xyz\n' > "$TMP/in_big5.txt"
"$BIN" -d big5-to-gb -t "$ROOT/etc" -l "$TMP/c.log" -q "$TMP/in_big5.txt" "$TMP/out_gb.txt"
printf 'abc\326\320xyz\n' > "$TMP/expected_gb.txt"
if cmp -s "$TMP/out_gb.txt" "$TMP/expected_gb.txt"; then check "big5-to-gb mapping" 0; else check "big5-to-gb mapping" 1; fi

"$BIN" -d gb-to-big5 -t "$ROOT/etc" -l "$TMP/c.log" -q "$TMP/out_gb.txt" "$TMP/back_big5.txt"
if cmp -s "$TMP/back_big5.txt" "$TMP/in_big5.txt"; then check "gb-to-big5 roundtrip" 0; else check "gb-to-big5 roundtrip" 1; fi

# Binary file must be copied unchanged.
printf '\000\001\002\244\244' > "$TMP/blob.bin"
"$BIN" -d big5-to-gb -t "$ROOT/etc" -l "$TMP/c.log" -q "$TMP/blob.bin" "$TMP/blob_out.bin"
if cmp -s "$TMP/blob.bin" "$TMP/blob_out.bin"; then check "binary passthrough" 0; else check "binary passthrough" 1; fi

# Directory recursion.
mkdir -p "$TMP/tree/sub"
printf '\244\244' > "$TMP/tree/a.txt"
printf '\244\345' > "$TMP/tree/sub/b.txt"
"$BIN" -t "$ROOT/etc" -l "$TMP/c.log" -q "$TMP/tree" "$TMP/tree_out"
if [ -f "$TMP/tree_out/a.txt" ] && [ -f "$TMP/tree_out/sub/b.txt" ]; then
    if cmp -s "$TMP/tree_out/a.txt" "$TMP/expected_gb.txt" 2>/dev/null; then :; fi
    a=$(od -An -tx1 "$TMP/tree_out/a.txt" | tr -d ' \n')
    b=$(od -An -tx1 "$TMP/tree_out/sub/b.txt" | tr -d ' \n')
    if [ "$a" = "d6d0" ] && [ "$b" = "cec4" ]; then check "directory recursion" 0; else check "directory recursion" 1; fi
else
    check "directory recursion" 1
fi

# Refuse overwrite without -f, allow with -f.
printf 'old' > "$TMP/existing.txt"
if "$BIN" -t "$ROOT/etc" -l "$TMP/c.log" -q "$TMP/in_big5.txt" "$TMP/existing.txt" >/dev/null 2>&1; then
    check "overwrite guard" 1
else
    check "overwrite guard" 0
fi
if "$BIN" -f -t "$ROOT/etc" -l "$TMP/c.log" -q "$TMP/in_big5.txt" "$TMP/existing.txt" >/dev/null 2>&1; then
    check "force overwrite" 0
else
    check "force overwrite" 1
fi

# CLI metadata.
if "$BIN" --version | grep -q '1.0.0'; then check "--version" 0; else check "--version" 1; fi
if "$BIN" --help | grep -q -- '--table-dir'; then check "--help" 0; else check "--help" 1; fi

# Fixture-based integration test: the two bundled archives are the same BBS
# site in Big5 and GB2312. Converting a file from the Big5 archive must
# reproduce the matching file from the GB archive byte for byte.
FIX="$ROOT/tests/fixtures"
if [ -f "$FIX/FB30LiteBIG5.tar.gz" ] && [ -f "$FIX/FB30LiteGB.tar.gz" ]; then
    SAMPLE="0Announce/bbslist/today"
    tar -xzf "$FIX/FB30LiteBIG5.tar.gz" -C "$TMP" -- "*$SAMPLE" 2>/dev/null || \
        tar -xzf "$FIX/FB30LiteBIG5.tar.gz" -C "$TMP" "./FB30Lite/$SAMPLE"
    tar -xzf "$FIX/FB30LiteGB.tar.gz" -C "$TMP" -- "*$SAMPLE" 2>/dev/null || \
        tar -xzf "$FIX/FB30LiteGB.tar.gz" -C "$TMP" "./FB30LiteGB/$SAMPLE"
    big5_file=$(find "$TMP" -type f -path "*/$SAMPLE" -not -path "*GB*" | head -1)
    gb_file=$(find "$TMP" -type f -path "*/$SAMPLE" -path "*FB30LiteGB*" | head -1)
    if [ -n "$big5_file" ] && [ -n "$gb_file" ]; then
        "$BIN" -d big5-to-gb -t "$ROOT/etc" -l "$TMP/c.log" -q "$big5_file" "$TMP/fixture_gb.txt"
        if cmp -s "$TMP/fixture_gb.txt" "$gb_file"; then
            check "BBS fixture big5->gb" 0
        else
            check "BBS fixture big5->gb" 1
        fi
    else
        check "BBS fixture big5->gb" 1
    fi
else
    printf 'skip BBS fixture test (archives not present)\n'
fi

printf '\n%d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
