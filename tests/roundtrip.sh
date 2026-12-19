#!/usr/bin/env bash
set -euo pipefail

HUFF="./huff"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

check_size() {
    local file="$1"
    local expected="$2"
    local actual
    actual=$(wc -c < "$file")
    if [ "$actual" -ne "$expected" ]; then
        echo "FAIL: $file expected $expected bytes, got $actual bytes" >&2
        exit 1
    fi
}

check_roundtrip() {
    local name="$1"
    local input="$2"
    local expected_byte_size="${3:-}"
    local compressed="$TMP_DIR/${name}.huf"
    local restored="$TMP_DIR/${name}.out"

    "$HUFF" compress "$input" "$compressed" > "$TMP_DIR/${name}.log"
    if [ -n "$expected_byte_size" ]; then
        check_size "$compressed" "$expected_byte_size"
    fi
    "$HUFF" decompress "$compressed" "$restored" > /dev/null
    cmp -s "$input" "$restored"
}

echo "=== Byte Mode Expected Sizes and Round-Trips ==="

: > "$TMP_DIR/empty.bin"
check_roundtrip "empty" "$TMP_DIR/empty.bin" 13
grep -q "Ratio *: n/a" "$TMP_DIR/empty.log"

printf 'a' > "$TMP_DIR/one_a.bin"
check_roundtrip "one_a" "$TMP_DIR/one_a.bin" 14

python3 -c "import sys; sys.stdout.buffer.write(b'a' * 1000)" > "$TMP_DIR/a1000.bin"
check_roundtrip "a1000" "$TMP_DIR/a1000.bin" 140

python3 -c "import sys; sys.stdout.buffer.write(bytes(range(256)))" > "$TMP_DIR/all256.bin"
check_roundtrip "all256" "$TMP_DIR/all256.bin" 269

printf 'abracadabra' > "$TMP_DIR/abra.bin"
check_roundtrip "abra" "$TMP_DIR/abra.bin" 23
abra_hex=$(od -An -tx1 -v "$TMP_DIR/abra.huf" | tr -s ' \n' ' ' | sed 's/^ //;s/ $//')
expected_abra_hex="48 55 46 43 01 0b 00 00 00 00 00 00 00 58 4b 1d 91 62 b9 00 6e 8a dc"
if [ "$abra_hex" != "$expected_abra_hex" ]; then
    echo "FAIL: abracadabra hex mismatch" >&2
    echo "Expected: $expected_abra_hex" >&2
    echo "Actual  : $abra_hex" >&2
    exit 1
fi

python3 -c "import sys; sys.stdout.buffer.write(b'the cat ' * 500)" > "$TMP_DIR/thecat.bin"
check_roundtrip "thecat" "$TMP_DIR/thecat.bin" 1271

python3 -c "import sys; sys.stdout.buffer.write(b'x' * 600 + b' ')" > "$TMP_DIR/x600.bin"
check_roundtrip "x600" "$TMP_DIR/x600.bin" 92

python3 -c "import os, sys, random; r = random.Random(12345); sys.stdout.buffer.write(bytes(r.randrange(256) for _ in range(100000)))" > "$TMP_DIR/random100k.bin"
check_roundtrip "random100k" "$TMP_DIR/random100k.bin"

python3 -c 'import sys; text = ("یہ اردو زبان کا ایک ٹیسٹ جملہ ہے جس میں مختلف الفاظ اور حروف شامل ہیں۔\n" * 20).encode("utf-8"); sys.stdout.buffer.write(text)' > "$TMP_DIR/urdu.txt"
check_roundtrip "urdu" "$TMP_DIR/urdu.txt"

if [ -f /usr/share/common-licenses/GPL-3 ]; then
    check_roundtrip "gpl3" "/usr/share/common-licenses/GPL-3"
fi

echo "Byte round-trips: all passed"

echo "=== Damaged Input and Truncation Checks ==="

expect_fail() {
    local desc="$1"
    shift
    if "$@" > /dev/null 2> "$TMP_DIR/err.log"; then
        echo "FAIL: expected failure for $desc" >&2
        exit 1
    fi
}

# Wrong signature
printf 'BAD!\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00' > "$TMP_DIR/bad_sig.huf"
expect_fail "wrong signature" "$HUFF" decompress "$TMP_DIR/bad_sig.huf" "$TMP_DIR/should_not_exist.out"
if [ -e "$TMP_DIR/should_not_exist.out" ]; then
    echo "FAIL: output file created on failed decompress" >&2
    exit 1
fi

# Unknown mode
printf 'HUFC\x09\x01\x00\x00\x00\x00\x00\x00\x00\x00' > "$TMP_DIR/bad_mode.huf"
expect_fail "unknown mode" "$HUFF" decompress "$TMP_DIR/bad_mode.huf" "$TMP_DIR/should_not_exist2.out"
if [ -e "$TMP_DIR/should_not_exist2.out" ]; then
    echo "FAIL: output file created on unknown mode" >&2
    exit 1
fi

# Huge claimed original size (must fail cleanly without allocating claimed size)
printf 'HUFC\x01\xff\xff\xff\xff\xff\xff\xff\xff\x80' > "$TMP_DIR/huge_size.huf"
expect_fail "huge claimed size" "$HUFF" decompress "$TMP_DIR/huge_size.huf" "$TMP_DIR/should_not_exist3.out"

# Mode 0 with mismatched payload length
printf 'HUFC\x00\x05\x00\x00\x00\x00\x00\x00\x00abc' > "$TMP_DIR/bad_mode0.huf"
expect_fail "mode 0 length mismatch" "$HUFF" decompress "$TMP_DIR/bad_mode0.huf" "$TMP_DIR/should_not_exist4.out"

# Cut at every length from 0 to full size minus 1 for mode 0, mode 1 multi-symbol, and mode 1 single-symbol
for target in "$TMP_DIR/empty.huf" "$TMP_DIR/abra.huf" "$TMP_DIR/a1000.huf" "$TMP_DIR/all256.huf"; do
    full_size=$(wc -c < "$target")
    len=0
    while [ "$len" -lt "$full_size" ]; do
        head -c "$len" "$target" > "$TMP_DIR/cut.huf"
        rm -f "$TMP_DIR/cut.out"
        expect_fail "truncated $target at $len bytes" "$HUFF" decompress "$TMP_DIR/cut.huf" "$TMP_DIR/cut.out"
        if [ -e "$TMP_DIR/cut.out" ]; then
            echo "FAIL: half-written output left after truncated $target ($len bytes)" >&2
            exit 1
        fi
        len=$((len + 1))
    done
done

echo "=== CLI Argument and File Validation Checks ==="
expect_fail "missing input" "$HUFF" compress "$TMP_DIR/no_such_file.txt" "$TMP_DIR/out.huf"
expect_fail "wrong args" "$HUFF" compress "$TMP_DIR/abra.bin"
expect_fail "unwritable dir" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/missing_dir/out.huf"
touch "$TMP_DIR/readonly.huf"
chmod 444 "$TMP_DIR/readonly.huf"
expect_fail "read-only output" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/readonly.huf"
chmod 644 "$TMP_DIR/readonly.huf"
expect_fail "same file" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/abra.bin"
expect_fail "same canonical file" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/./abra.bin"
expect_fail "directory input" "$HUFF" show "$TMP_DIR"
grep -q "Ratio *: 209.09%" "$TMP_DIR/abra.log"

echo "Status          : all roundtrip and error tests passed"
